#pragma once

#include "PlayerBody.h"
#include "Settings.h"
#include "Shot.h"

// Runs the shot: decides when a conversation gets it, glides the camera in, holds it and glides back.
class Director
{
public:
	static Director& Get();

	// After the game (and the other camera mods) placed the camera. Main thread.
	void OnCameraUpdated(RE::TESCamera& a_camera);

	// Where the player's eyes are for others while the shot is on. Any thread.
	std::optional<RE::NiPoint3> Eyes() const;

	void Reset();

private:
	enum class Phase
	{
		kIdle,      // no conversation, or the camera is on its way back
		kWaiting,   // the person is still turning, sitting down or getting up
		kFilming,
		kDeclined   // this conversation keeps the game's camera
	};

	// Where the camera stands around the person.
	struct Angle
	{
		Shot::Side side{ Shot::Side::kLeft };
		float      turn{ 0.0f };  // from where the torso points: 0 = in front of the torso
	};

	void                 Watch(const Shot::Lens& a_lens, const Shot::View& a_live, bool a_inFirstPerson, float a_delta);
	void                 Begin(RE::Actor& a_actor);
	void                 End(const Shot::View& a_live);
	void                 LockGlide(const Shot::View& a_live);
	void                 Decline(const RE::Actor& a_actor, const char* a_why);
	bool                 HasSettled(const RE::Actor& a_actor, const Shot::Subject& a_subject, float a_delta);
	std::optional<Angle> FindAngle(RE::Actor& a_actor, const Shot::Subject& a_subject, const Shot::Lens& a_lens) const;
	Shot::View           Compose(Shot::Subject a_subject, const Shot::Lens& a_lens, const Angle& a_angle) const;
	void                 Publish(const std::optional<Shot::Vec3>& a_eyes);

	Settings            _settings;
	PlayerBody          _playerBody;
	Phase               _phase{ Phase::kIdle };
	RE::ObjectRefHandle _partner;
	float               _waited{ 0.0f };
	float               _progress{ 0.0f };    // 0 = the game's camera, 1 = the shot
	float               _glideTime{ 0.5f };   // locked when starting a glide so mouse motion doesn't warp speed
	float               _orbitSign{ 0.0f };   // locked +1/-1 when starting a glide so 180-deg jitter can't flip sides
	Shot::Anchor        _anchor;
	Shot::Rest          _rest;
	Angle               _angle;
	Shot::View          _view;
	bool                _eyesPublished{ false };

	mutable std::mutex          _eyesLock;
	std::optional<RE::NiPoint3> _eyes;
};
