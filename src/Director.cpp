#include "Director.h"

#include "Conversation.h"
#include "Sight.h"

namespace
{
	constexpr float kPatience = 3.0f;          // seconds to wait for the person to stop turning or get up, then film anyway
	constexpr float kFacing = 0.6f;            // radians (~34 deg): already facing the player
	constexpr float kQuickRest = 0.05f;        // seconds still before starting early when already facing the player
	constexpr float kMaxFallbackAngle = 1.3f;  // radians (~75 deg): never fall back to filming from behind the NPC
	constexpr float kQuarterTurn = 1.57f;      // going around the head takes one more glide time per quarter turn
	constexpr float kBodyRoom = 18.0f;         // the player's body needs this much room behind the camera
	constexpr float kWeaponRoom = 55.0f;       // extra clearance when weapons or spells are drawn
	constexpr float kPassingRoom = 40.0f;      // hide player when gliding close past them (works with Improved Camera too)
	constexpr float kSideRoom = 45.0f;         // lateral half-width around the shot where the player could photobomb

	bool IsSupported(const RE::TESCamera& a_camera)
	{
		const auto* state = a_camera.currentState.get();
		return state && (state->id == RE::CameraState::kFirstPerson || state->id == RE::CameraState::kThirdPerson);
	}

	RE::NiCamera* FindLens(RE::NiNode& a_root)
	{
		for (const auto& child : a_root.GetChildren()) {
			if (auto* camera = child ? netimmerse_cast<RE::NiCamera*>(child.get()) : nullptr) {
				return camera;
			}
		}
		return nullptr;
	}

	Shot::Lens ReadLens(RE::NiNode& a_root)
	{
		if (const auto* camera = FindLens(a_root)) {
			const auto& frustum = camera->GetRuntimeData2().viewFrustum;
			if (frustum.fTop > 0.05f && frustum.fTop < 3.0f && frustum.fRight > 0.05f && frustum.fRight < 5.0f) {
				return { frustum.fRight, frustum.fTop };
			}
		}
		return {};
	}

	// The camera node's axes are right, forward, up.
	Shot::View ReadView(const RE::NiNode& a_root)
	{
		const auto& m = a_root.local.rotate.entry;
		const auto& t = a_root.local.translate;
		return { { t.x, t.y, t.z }, { m[0][1], m[1][1], m[2][1] }, { m[0][2], m[1][2], m[2][2] } };
	}

	void WriteView(RE::NiNode& a_root, const Shot::View& a_view)
	{
		const auto       right = a_view.forward.Cross(a_view.up).Unit();
		auto&            m = a_root.local.rotate.entry;
		const Shot::Vec3 axes[3]{ right, a_view.forward, a_view.up };
		for (int i = 0; i < 3; ++i) {
			m[0][i] = axes[i].x;
			m[1][i] = axes[i].y;
			m[2][i] = axes[i].z;
		}
		a_root.local.translate = { a_view.position.x, a_view.position.y, a_view.position.z };
		RE::NiUpdateData update{};
		a_root.Update(update);
	}

	bool IsPlayerInPicture(const Shot::View& a_shot, const Shot::View& a_now, const Shot::Vec3& a_focus)
	{
		const auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return false;
		}
		const bool  drawn = player->AsActorState()->IsWeaponDrawn();
		const float bodyRoom = drawn ? kWeaponRoom : kBodyRoom;
		const float passRoom = drawn ? kWeaponRoom : kPassingRoom;
		const auto  at = player->GetPosition();
		const auto  flat = [&at](const Shot::Vec3& a_from) { return Shot::Vec3{ at.x - a_from.x, at.y - a_from.y, 0.0f }; };
		if (flat(a_now.position).Length() < passRoom) {
			return true;
		}
		const auto  ahead = Shot::Vec3{ a_shot.forward.x, a_shot.forward.y, 0.0f }.Unit();
		const auto  toPlayer = flat(a_shot.position);
		const float along = toPlayer.Dot(ahead);
		const float side = std::abs(toPlayer.Cross(ahead).z);
		const float shotDepth = std::hypot(a_focus.x - a_shot.position.x, a_focus.y - a_shot.position.y);
		return along > -bodyRoom && along < shotDepth + 25.0f && side < kSideRoom;
	}
}

Director& Director::Get()
{
	static Director director;
	return director;
}

void Director::OnCameraUpdated(RE::TESCamera& a_camera)
{
	auto* root = a_camera.cameraRoot.get();
	if (!root || !IsSupported(a_camera)) {
		Reset();
		return;
	}

	// Fast path outside conversations: zero frustum/view math and no mutex traffic.
	if (_phase == Phase::kIdle && _progress <= 0.0f && !Conversation::Partner()) {
		if (_eyesPublished) {
			_playerBody.Restore();
			Publish(std::nullopt);
		}
		return;
	}

	auto*      ui = RE::UI::GetSingleton();
	const bool  paused = ui && ui->GameIsPaused();
	const auto  live = ReadView(*root);
	if (!paused) {
		const float delta = std::clamp(RE::GetSecondsSinceLastFrame(), 0.0f, 0.1f);
		const auto  lens = ReadLens(*root);
		Watch(lens, live, delta);

		const float step = _glideTime > 0.0f ? delta / _glideTime : 1.0f;
		_progress = std::clamp(_progress + (_phase == Phase::kFilming ? step : -step), 0.0f, 1.0f);
	}

	if (_progress <= 0.0f) {
		_playerBody.Restore();
		Publish(std::nullopt);
		return;
	}
	const auto& focus = _anchor.Held().head;
	const auto  now = Shot::Glide(live, _view, focus, _progress, _orbitSign);
	WriteView(*root, now);
	// Always hide 1st-person arms while the camera is detached from the player's eyes (and the 3rd-person body in 1st
	// person for Improved Camera, or whenever the player/drawn weapons could enter the shot in 3rd person).
	const bool inFirstPerson = a_camera.currentState->id == RE::CameraState::kFirstPerson;
	_playerBody.SetHidden(inFirstPerson || IsPlayerInPicture(_view, now, focus), true);
	Publish(now.position);
}

void Director::Watch(const Shot::Lens& a_lens, const Shot::View& a_live, float a_delta)
{
	const auto partner = Conversation::Partner();
	if (!partner || partner->GetHandle() != _partner) {
		End(a_live);
		// Someone else spoke up: let the camera go back first.
		if (partner && _progress <= 0.0f) {
			Begin(*partner);
		}
		return;
	}
	if (_phase == Phase::kDeclined) {
		return;
	}
	if (const char* why = Conversation::Refusal(*partner, _settings.everyone)) {
		Decline(*partner, why);
		return;
	}
	const auto subject = Conversation::Read(*partner);
	if (!subject) {
		Decline(*partner, "no head bone");
		return;
	}

	if (_phase == Phase::kWaiting) {
		if (!HasSettled(*partner, *subject, a_delta)) {
			return;
		}
		const auto angle = FindAngle(*partner, *subject, a_lens);
		if (!angle) {
			Decline(*partner, "something is in the way");
			return;
		}
		_angle = *angle;
		_anchor.Reset(*subject);
		_view = Compose(*subject, a_lens, _angle);
		LockGlide(a_live);
		_phase = Phase::kFilming;
		if (_settings.log) {
			logger::info("filming {} from {}: side {}, scale {:.3f}, lens {:.4f} x {:.4f}, {:.0f} degrees off the player, waited {:.1f} s",
				partner->GetName(), _angle.turn == 0.0f ? "the front" : "the player's side",
				_angle.side == Shot::Side::kLeft ? "left" : _angle.side == Shot::Side::kRight ? "right" : "straight", subject->scale, a_lens.halfWidth,
				a_lens.halfHeight, RE::rad_to_deg(std::abs(Conversation::AngleToPlayer(*partner, subject->heading))), _waited);
		}
		return;
	}
	_view = Compose(_anchor.Follow(*subject, a_delta), a_lens, _angle);
}

void Director::Begin(RE::Actor& a_actor)
{
	_settings = Settings::Load();  // so the ini can be tuned while playing
	_partner = a_actor.GetHandle();
	_waited = 0.0f;
	const auto subject = Conversation::Read(a_actor);
	_rest.Reset(subject ? subject->heading : a_actor.GetAngleZ());
	_phase = Phase::kWaiting;
}

void Director::End(const Shot::View& a_live)
{
	if (_phase == Phase::kFilming) {
		LockGlide(a_live);
		if (_settings.log) {
			logger::info("done");
		}
	} else if (_settings.log && _phase == Phase::kWaiting) {
		logger::info("the conversation ended after {:.1f} s, before the camera moved", _waited);
	}
	_phase = Phase::kIdle;
	_partner = {};
}

void Director::LockGlide(const Shot::View& a_live)
{
	const float signedTurn = Shot::SignedTravelAngle(a_live, _view, _anchor.Held().head);
	_orbitSign = signedTurn >= 0.0f ? 1.0f : -1.0f;
	_glideTime = _settings.glideTime * (1.0f + std::abs(signedTurn) / kQuarterTurn);
}

bool Director::HasSettled(const RE::Actor& a_actor, const Shot::Subject& a_subject, float a_delta)
{
	const bool resting = _rest.Update(a_subject.heading, a_delta);
	_waited += a_delta;
	if (_waited > kPatience) {
		return true;
	}
	switch (Conversation::ReadPose(a_actor)) {
	case Conversation::Pose::kSeated:
		return true;
	case Conversation::Pose::kStanding:
		// Wait until a turning torso finishes turning; if already facing the player and steady, start right away.
		return resting || (std::abs(Conversation::AngleToPlayer(a_actor, a_subject.heading)) <= kFacing && _rest.StillFor() >= kQuickRest);
	default:
		return false;
	}
}

void Director::Decline(const RE::Actor& a_actor, const char* a_why)
{
	if (_settings.log) {
		logger::info("{} keeps the game's camera: {}", a_actor.GetName(), a_why);
	}
	_phase = Phase::kDeclined;
}

std::optional<Director::Angle> Director::FindAngle(RE::Actor& a_actor, const Shot::Subject& a_subject, const Shot::Lens& a_lens) const
{
	const auto trySide = [&](float a_turn, Shot::Side a_side) -> std::optional<Angle> {
		const Angle angle{ a_side, a_turn };
		if (Sight::IsClear(a_actor, a_subject, Compose(a_subject, a_lens, angle))) {
			return angle;
		}
		return std::nullopt;
	};

	// In front of the torso first: preferred side, then straight-on (mirror only if explicitly allowed).
	if (auto angle = trySide(0.0f, Shot::Side::kLeft)) {
		return angle;
	}
	if (auto angle = trySide(0.0f, Shot::Side::kStraight)) {
		return angle;
	}
	if (_settings.allowMirror) {
		if (auto angle = trySide(0.0f, Shot::Side::kRight)) {
			return angle;
		}
	}

	// Front blocked: fall back to the player's side only when the player is still in front of the NPC.
	const float toPlayer = Conversation::AngleToPlayer(a_actor, a_subject.heading);
	if (std::abs(toPlayer) < kMaxFallbackAngle) {
		if (auto angle = trySide(toPlayer, Shot::Side::kStraight)) {
			return angle;
		}
		if (auto angle = trySide(toPlayer, Shot::Side::kLeft)) {
			return angle;
		}
		if (_settings.allowMirror) {
			if (auto angle = trySide(toPlayer, Shot::Side::kRight)) {
				return angle;
			}
		}
	}
	return std::nullopt;
}

Shot::View Director::Compose(Shot::Subject a_subject, const Shot::Lens& a_lens, const Angle& a_angle) const
{
	a_subject.heading += a_angle.turn;
	return Shot::Compose(a_subject, a_lens, _settings.shot, a_angle.side);
}

void Director::Publish(const std::optional<Shot::Vec3>& a_eyes)
{
	if (!a_eyes && !_eyesPublished) {
		return;
	}
	std::scoped_lock lock(_eyesLock);
	_eyes = a_eyes ? std::optional(RE::NiPoint3{ a_eyes->x, a_eyes->y, a_eyes->z }) : std::nullopt;
	_eyesPublished = a_eyes.has_value();
}

std::optional<RE::NiPoint3> Director::Eyes() const
{
	std::scoped_lock lock(_eyesLock);
	return _eyes;
}

void Director::Reset()
{
	_phase = Phase::kIdle;
	_partner = {};
	_progress = 0.0f;
	_orbitSign = 0.0f;
	_playerBody.Restore();
	Publish(std::nullopt);
}
