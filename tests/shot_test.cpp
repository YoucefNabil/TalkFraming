// Tests for the picture, without the game. The first one is a conversation with Shadowheart measured in game
// (2026-12-25, field of view 80): a free camera placed by hand gave the wanted picture there.

#include "Shot.h"

#include <cmath>
#include <cstdio>
#include <initializer_list>

namespace
{
	using namespace Shot;

	constexpr float kRad = 3.14159265f / 180.0f;
	int             g_failed = 0;

	void Check(bool a_ok, const char* a_what)
	{
		std::printf("%s  %s\n", a_ok ? "ok  " : "FAIL", a_what);
		g_failed += a_ok ? 0 : 1;
	}

	bool Near(float a_a, float a_b, float a_tolerance) { return std::abs(a_a - a_b) <= a_tolerance; }
	bool Near(const Vec3& a_a, const Vec3& a_b, float a_tolerance) { return (a_a - a_b).Length() <= a_tolerance; }

	// Where a point lands in the picture, 0 to 1 from the left and from the top.
	void Project(const View& a_view, const Lens& a_lens, const Vec3& a_point, float& a_left, float& a_top)
	{
		const Vec3  to = a_point - a_view.position;
		const float depth = to.Dot(a_view.forward);
		a_left = 0.5f + 0.5f * to.Dot(a_view.forward.Cross(a_view.up)) / depth / a_lens.halfWidth;
		a_top = 0.5f - 0.5f * to.Dot(a_view.up) / depth / a_lens.halfHeight;
	}

	Vec3 Eyes(const Subject& a_subject) { return a_subject.head + Vec3{ 0.0f, 0.0f, 1.7f * a_subject.scale }; }
}

int main()
{
	const Subject shadowheart{ { -774.295f, -205.02f, -97.556f }, 155.2f * kRad, 1.0f };
	const Config  config;
	const Lens    lens;

	const auto measured = Compose(shadowheart, lens, config, Side::kStraight);
	Check(Near(measured.position, { -744.93f, -268.56f, -95.9f }, 0.3f), "the measured conversation: camera position");
	Check(Near(std::asin(-measured.forward.z) / kRad, 12.3f, 0.3f), "the measured conversation: tilt");
	Check(Near(std::atan2(measured.forward.x, measured.forward.y) / kRad, 336.2f - 360.0f, 0.6f), "the measured conversation: direction");

	bool placed = true;
	bool sameSize = true;
	bool square = true;
	for (const float heading : { 0.0f, 1.0f, 3.1f, -2.0f }) {
		for (const float scale : { 0.9f, 1.0f, 1.1f }) {
			for (const Lens& l : { Lens{}, Lens{ 0.7673f, 0.4316f }, Lens{ 1.0f, 0.5625f }, Lens{ 1.12f, 0.472f } }) {
				for (const auto side : { Side::kLeft, Side::kRight, Side::kStraight }) {
					const Subject subject{ { 10.0f, 20.0f, 30.0f }, heading, scale };
					const auto    view = Compose(subject, l, config, side);
					float         left, top, chinLeft, chinTop;
					Project(view, l, Eyes(subject), left, top);
					Project(view, l, Eyes(subject) - Vec3{ 0.0f, 0.0f, 9.0f * scale }, chinLeft, chinTop);
					placed &= Near(left, config.eyesFromLeft, 1e-4f) && Near(top, config.eyesFromTop, 1e-4f);
					sameSize &= Near(chinTop - top, 0.135f, 0.008f);
					square &= Near(view.forward.Dot(view.up), 0.0f, 1e-4f) && Near(view.up.Length(), 1.0f, 1e-4f);
				}
			}
		}
	}
	Check(placed, "the eyes are at the exact target for every heading, size, lens and side");
	Check(sameSize, "the face has the same size for every heading, size and lens");
	Check(square, "the camera axes stay square");

	// Off-center horizontal framing + varied camera heights remain exact (no missing cos(down) drift).
	bool offCenterExact = true;
	for (const float eyesLeft : { 0.30f, 0.485f, 0.68f }) {
		for (const float camHeight : { -10.0f, -5.0f, 0.0f, 8.0f }) {
			Config custom = config;
			custom.eyesFromLeft = eyesLeft;
			custom.cameraHeight = camHeight;
			const Subject subject{ { 5.0f, -12.0f, 120.0f }, 0.7f, 1.03f };
			const auto    view = Compose(subject, lens, custom, Side::kLeft);
			float         left, top;
			Project(view, lens, Eyes(subject), left, top);
			offCenterExact &= Near(left, eyesLeft, 1e-4f) && Near(top, custom.eyesFromTop, 1e-4f);
		}
	}
	Check(offCenterExact, "off-center framing and optional camera height offset are exact");

	// Turned to the left of the picture: a point in front of the chest lands left of the head.
	float         left, top, headLeft;
	const Subject north{ {}, 0.0f, 1.0f };
	const Vec3    chest{ 0.0f, 15.0f, -20.0f };
	Project(Compose(north, lens, config, Side::kLeft), lens, Eyes(north), headLeft, top);
	Project(Compose(north, lens, config, Side::kLeft), lens, chest, left, top);
	Check(left < headLeft - 0.02f, "side left turns the body to the left of the picture");
	Project(Compose(north, lens, config, Side::kRight), lens, chest, left, top);
	Check(left > headLeft + 0.02f, "side right turns it to the right");

	const View from{ { 100.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };
	Check(Near(Glide(from, measured, shadowheart.head, 0.0f).position, from.position, 1e-3f) &&
			  Near(Glide(from, measured, shadowheart.head, 1.0f).position, measured.position, 1e-3f) &&
			  Near(Glide(from, measured, shadowheart.head, 1.0f).forward, measured.forward, 1e-3f),
		"a glide starts and ends exactly at its views");
	const auto half = Glide(from, measured, shadowheart.head, 0.5f);
	Check(Near(half.forward.Dot(half.up), 0.0f, 1e-4f) && Near(half.forward.Length(), 1.0f, 1e-4f), "the camera axes stay square on the way");

	// Talking to someone seated from behind: the camera goes around them without snapping across the 180-degree seam.
	const Subject seated{ { 0.0f, 0.0f, 100.0f }, 0.0f, 1.0f };
	const auto    front = Compose(seated, lens, config, Side::kStraight);
	const View    behindLeft{ { -2.0f, -90.0f, 125.0f }, Vec3{ 0.02f, 0.95f, -0.3f }.Unit(), Vec3{ 0.0f, 0.3162f, 0.9487f } };
	const View    behindRight{ { 2.0f, -90.0f, 125.0f }, Vec3{ -0.02f, 0.95f, -0.3f }.Unit(), Vec3{ 0.0f, 0.3162f, 0.9487f } };
	const float   orbitSign = SignedTravelAngle(behindLeft, front, seated.head) >= 0.0f ? 1.0f : -1.0f;
	float         nearest = 1000.0f;
	bool          watching = true;
	for (int i = 0; i <= 100; ++i) {
		const auto view = Glide(behindLeft, front, seated.head, static_cast<float>(i) / 100.0f, orbitSign);
		const auto toHead = seated.head - view.position;
		nearest = std::fmin(nearest, std::hypot(toHead.x, toHead.y));
		watching &= toHead.Unit().Dot(view.forward) > 0.9f;
	}
	const auto midA = Glide(behindLeft, front, seated.head, 0.5f, orbitSign);
	const auto midB = Glide(behindRight, front, seated.head, 0.5f, orbitSign);
	Check(nearest > 65.0f, "from behind, the camera goes around the head");
	Check(watching, "and keeps looking at it");
	Check(Near(midA.position, midB.position, 5.0f), "locked orbit sign prevents 180-degree snap on jitter");
	Check(TravelAngle(behindLeft, front, seated.head) > 150.0f * kRad, "the way around is measured");

	// Camera directly above focus (zero horizontal radius) still produces a valid orthonormal view.
	const View overhead{ { 0.0f, 0.0f, 140.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };
	const auto midOverhead = Glide(overhead, front, seated.head, 0.5f);
	Check(Near(midOverhead.forward.Dot(midOverhead.up), 0.0f, 1e-4f) && Near(midOverhead.forward.Length(), 1.0f, 1e-4f),
		"zero-radius start stays square");

	Check(Near(AngleBetween(359.0f * kRad, 1.0f * kRad), 2.0f * kRad, 1e-4f), "headings wrap around");

	Rest rest;
	rest.Reset(0.0f);
	bool early = false;
	for (int i = 1; i <= 60; ++i) {
		early |= rest.Update(1.5f * static_cast<float>(i) / 60.0f, 1.0f / 60.0f);
	}
	bool rested = false;
	for (int i = 0; i < 30; ++i) {
		rested = rest.Update(1.5f, 1.0f / 60.0f);
	}
	Check(!early, "a turning body is not at rest");
	Check(rested, "it is once it stopped");

	Anchor anchor;
	anchor.Reset(north);
	float drift = 0.0f;
	for (int i = 0; i < 600; ++i) {
		const float sway = std::sin(static_cast<float>(i) * 0.03f);
		drift = std::fmax(drift, anchor.Follow({ { 3.5f * sway, 2.0f * sway, 1.0f * sway }, 0.15f * sway, 1.0f }, 1.0f / 60.0f).head.Length());
	}
	Check(drift < 1e-3f, "head nods and idle sway do not move the camera");

	const Subject moved{ { 20.0f, 0.0f, 0.0f }, 0.5f, 1.0f };
	Subject       held;
	for (int i = 0; i < 180; ++i) {
		held = anchor.Follow(moved, 1.0f / 60.0f);
	}
	Check(Near(held.head, moved.head, 0.6f) && Near(held.heading, moved.heading, 0.03f), "a real step and turn is followed");

	std::printf("%s\n", g_failed ? "FAILED" : "all good");
	return g_failed;
}
