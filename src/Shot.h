#pragma once

// The picture of a conversation: where the camera goes for a given head, body heading and lens. No game code here,
// see tests/shot_test.cpp. Units and axes are the game's: Z up, headings in radians clockwise from +Y.
namespace Shot
{
	struct Vec3
	{
		float x{}, y{}, z{};

		Vec3  operator+(const Vec3& a_o) const { return { x + a_o.x, y + a_o.y, z + a_o.z }; }
		Vec3  operator-(const Vec3& a_o) const { return { x - a_o.x, y - a_o.y, z - a_o.z }; }
		Vec3  operator*(float a_s) const { return { x * a_s, y * a_s, z * a_s }; }
		float Dot(const Vec3& a_o) const { return x * a_o.x + y * a_o.y + z * a_o.z; }
		Vec3  Cross(const Vec3& a_o) const { return { y * a_o.z - z * a_o.y, z * a_o.x - x * a_o.z, x * a_o.y - y * a_o.x }; }
		float Length() const;
		Vec3  Unit() const;
	};

	// Who is filmed: the head bone (pivot), where the body points, and overall scale (1 = normal).
	struct Subject
	{
		Vec3  head;
		float heading{ 0.0f };
		float scale{ 1.0f };
	};

	// Half the width and height of the picture at distance 1.
	struct Lens
	{
		float halfWidth{ 0.8391f };
		float halfHeight{ 0.4720f };
	};

	struct Config
	{
		float distance{ 70.0f };     // head to camera at the reference lens (80 degrees, 16:9); other lenses keep the size
		float cameraHeight{ 0.0f };  // camera Z relative to eye level at scale 1 (0 = level with eyes)
		float bodyAngle{ 16.0f };    // degrees the body is turned away from the camera
		float eyesFromTop{ 0.27f };  // where the eyes are in the picture, 0 to 1
		float eyesFromLeft{ 0.485f };
	};

	// Which way the body is turned in the picture.
	enum class Side
	{
		kLeft,
		kRight,
		kStraight
	};

	struct View
	{
		Vec3 position;
		Vec3 forward{ 0.0f, 1.0f, 0.0f };
		Vec3 up{ 0.0f, 0.0f, 1.0f };
	};

	View Compose(const Subject& a_subject, const Lens& a_lens, const Config& a_config, Side a_side);

	// 0 = a_from, 1 = a_to, eased at both ends. The camera goes around the head, never through it.
	// a_orbitSign (+1 / -1) locks the orbit direction near 180 degrees so jitter cannot flip sides mid-glide; 0 = shortest.
	View Glide(const View& a_from, const View& a_to, const Vec3& a_head, float a_progress, float a_orbitSign = 0.0f);

	// Signed radians the camera travels around the head between two views.
	float SignedTravelAngle(const View& a_from, const View& a_to, const Vec3& a_head);

	// Unsigned radians the camera travels around the head between two views.
	float TravelAngle(const View& a_from, const View& a_to, const Vec3& a_head);

	// The smallest signed turn between two headings.
	float AngleBetween(float a_from, float a_to);

	// Notices when a body has stopped turning.
	class Rest
	{
	public:
		void  Reset(float a_heading);
		bool  Update(float a_heading, float a_delta);  // true once it kept its heading for a moment
		float StillFor() const { return _time; }

	private:
		float _heading{ 0.0f };
		float _time{ 0.0f };
	};

	// Holds the subject still for the camera: head turns, breathing and idle sway are ignored; only a real step or turn is followed.
	class Anchor
	{
	public:
		void           Reset(const Subject& a_subject);
		const Subject& Follow(const Subject& a_subject, float a_delta);
		const Subject& Held() const { return _held; }

	private:
		Subject _held;
		bool    _following{ false };
	};
}
