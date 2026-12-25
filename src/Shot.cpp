#include "Shot.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace
{
	constexpr float kPi = std::numbers::pi_v<float>;
	constexpr float kEyesAboveHeadBone = 1.7f;  // measured in game
	constexpr float kReferenceHalfHeight = Shot::Lens{}.halfHeight;

	constexpr float kFollowTime = 0.25f;  // seconds, the time constant of the smoothing
	constexpr float kStartMove = 6.0f;    // units: ignores breathing, head nods and idle sway; follows real steps
	constexpr float kStartTurn = 0.25f;   // radians (~14 deg): only follows an intentional body turn
	constexpr float kStopMove = 0.5f;
	constexpr float kStopTurn = 0.02f;

	constexpr float kRestTurn = 0.05f;    // radians: a body turning less than this in kRestTime seconds has stopped
	constexpr float kRestTime = 0.35f;
	constexpr float kOrbitSeam = 2.2f;    // radians (~126 deg): honor locked orbit direction near 180 degrees

	// A camera direction: heading, tilt down and roll.
	Shot::Vec3 LevelRight(float a_yaw) { return { std::cos(a_yaw), -std::sin(a_yaw), 0.0f }; }
	Shot::Vec3 Forward(float a_yaw, float a_down) { return { std::sin(a_yaw) * std::cos(a_down), std::cos(a_yaw) * std::cos(a_down), -std::sin(a_down) }; }
	Shot::Vec3 LevelUp(float a_yaw, float a_down) { return { std::sin(a_yaw) * std::sin(a_down), std::cos(a_yaw) * std::sin(a_down), std::cos(a_down) }; }

	// A view as seen from the head it films.
	struct Orbit
	{
		float bearing;  // from the head to the camera
		float radius;
		float height;
		float aim;  // heading, relative to looking straight at the head
		float down;
		float roll;
	};

	Orbit ToOrbit(const Shot::View& a_view, const Shot::Vec3& a_head)
	{
		const auto  from = a_view.position - a_head;
		const float radius = std::hypot(from.x, from.y);
		const float yaw = std::atan2(a_view.forward.x, a_view.forward.y);
		const float bearing = radius > 1.0f ? std::atan2(from.x, from.y) : yaw + kPi;
		const float down = std::asin(std::clamp(-a_view.forward.z, -1.0f, 1.0f));
		return { bearing, radius, from.z, Shot::AngleBetween(bearing + kPi, yaw), down,
			std::atan2(a_view.up.Dot(LevelRight(yaw)), a_view.up.Dot(LevelUp(yaw, down))) };
	}

	Shot::View ToView(const Orbit& a_orbit, const Shot::Vec3& a_head)
	{
		const float yaw = a_orbit.bearing + kPi + a_orbit.aim;
		Shot::View  view;
		view.position = a_head + Shot::Vec3{ std::sin(a_orbit.bearing) * a_orbit.radius, std::cos(a_orbit.bearing) * a_orbit.radius, a_orbit.height };
		view.forward = Forward(yaw, a_orbit.down);
		view.up = LevelUp(yaw, a_orbit.down) * std::cos(a_orbit.roll) + LevelRight(yaw) * std::sin(a_orbit.roll);
		return view;
	}
}

namespace Shot
{
	float Vec3::Length() const { return std::sqrt(Dot(*this)); }

	Vec3 Vec3::Unit() const
	{
		const float length = Length();
		return length > 1e-6f ? *this * (1.0f / length) : Vec3{ 0.0f, 1.0f, 0.0f };
	}

	float AngleBetween(float a_from, float a_to) { return std::remainder(a_to - a_from, 2.0f * kPi); }

	View Compose(const Subject& a_subject, const Lens& a_lens, const Config& a_config, Side a_side)
	{
		const float turn = a_side == Side::kLeft ? -1.0f : a_side == Side::kRight ? 1.0f : 0.0f;
		const float bearing = a_subject.heading + turn * a_config.bodyAngle * kPi / 180.0f;
		const float distance = a_config.distance * a_subject.scale * kReferenceHalfHeight / a_lens.halfHeight;
		const float eyeZ = kEyesAboveHeadBone * a_subject.scale;
		const float height = a_config.cameraHeight * a_subject.scale;

		View view;
		view.position = a_subject.head + Vec3{ std::sin(bearing) * distance, std::cos(bearing) * distance, eyeZ + height };

		// Exact closed-form aim placing the eyes at (eyesFromLeft, eyesFromTop) for any camera height and lens.
		const float rx = (2.0f * a_config.eyesFromLeft - 1.0f) * a_lens.halfWidth;
		const float ry = (1.0f - 2.0f * a_config.eyesFromTop) * a_lens.halfHeight;
		const float drop = -height;
		const float sinDy = std::clamp(
			-rx * std::sqrt(1.0f + (drop * drop) / (distance * distance)) / std::sqrt(1.0f + rx * rx + ry * ry),
			-0.99f, 0.99f);
		const float dy = std::asin(sinDy);
		const float yaw = bearing + kPi + dy;
		const float down = std::atan(ry) - std::atan2(drop, distance * std::cos(dy));

		view.forward = Forward(yaw, down);
		view.up = LevelUp(yaw, down);
		return view;
	}

	View Glide(const View& a_from, const View& a_to, const Vec3& a_head, float a_progress, float a_orbitSign)
	{
		const float t = std::clamp(a_progress, 0.0f, 1.0f);
		const float eased = t * t * (3.0f - 2.0f * t);
		const auto  mix = [eased](float a_a, float a_b) { return std::lerp(a_a, a_b, eased); };
		const auto  turn = [eased](float a_a, float a_b) { return a_a + AngleBetween(a_a, a_b) * eased; };

		const auto from = ToOrbit(a_from, a_head);
		const auto to = ToOrbit(a_to, a_head);
		float      deltaBearing = AngleBetween(from.bearing, to.bearing);
		if (a_orbitSign != 0.0f && std::abs(deltaBearing) > kOrbitSeam && deltaBearing * a_orbitSign < 0.0f) {
			deltaBearing += std::copysign(2.0f * kPi, a_orbitSign);
		}
		return ToView({ from.bearing + deltaBearing * eased, mix(from.radius, to.radius), mix(from.height, to.height),
						  turn(from.aim, to.aim), mix(from.down, to.down), turn(from.roll, to.roll) },
			a_head);
	}

	float SignedTravelAngle(const View& a_from, const View& a_to, const Vec3& a_head)
	{
		return AngleBetween(ToOrbit(a_from, a_head).bearing, ToOrbit(a_to, a_head).bearing);
	}

	float TravelAngle(const View& a_from, const View& a_to, const Vec3& a_head)
	{
		return std::abs(SignedTravelAngle(a_from, a_to, a_head));
	}

	void Rest::Reset(float a_heading)
	{
		_heading = a_heading;
		_time = 0.0f;
	}

	bool Rest::Update(float a_heading, float a_delta)
	{
		if (std::abs(AngleBetween(_heading, a_heading)) > kRestTurn) {
			Reset(a_heading);
		} else {
			_time += a_delta;
		}
		return _time >= kRestTime;
	}

	void Anchor::Reset(const Subject& a_subject)
	{
		_held = a_subject;
		_following = false;
	}

	const Subject& Anchor::Follow(const Subject& a_subject, float a_delta)
	{
		const Vec3  move = a_subject.head - _held.head;
		const float turn = AngleBetween(_held.heading, a_subject.heading);
		_held.scale = a_subject.scale;

		if (_following) {
			_following = move.Length() > kStopMove || std::abs(turn) > kStopTurn;
		} else {
			_following = move.Length() > kStartMove || std::abs(turn) > kStartTurn;
		}
		if (_following) {
			const float step = 1.0f - std::exp(-a_delta / kFollowTime);
			_held.head = _held.head + move * step;
			_held.heading += turn * step;
		}
		return _held;
	}
}
