#include "Settings.h"

namespace
{
	constexpr auto kPath = "Data/SKSE/Plugins/TalkFraming.ini";
}

Settings Settings::Load()
{
	Settings    settings;
	CSimpleIniA ini;
	ini.SetUnicode();
	if (ini.LoadFile(kPath) < 0) {
		logger::warn("{} not found, using the defaults", kPath);
		return settings;
	}
	const auto read = [&ini](const char* a_section, const char* a_key, float& a_value, float a_min, float a_max) {
		a_value = std::clamp(static_cast<float>(ini.GetDoubleValue(a_section, a_key, a_value)), a_min, a_max);
	};
	read("Shot", "fDistance", settings.shot.distance, 30.0f, 200.0f);
	read("Shot", "fCameraHeight", settings.shot.cameraHeight, -30.0f, 30.0f);
	read("Shot", "fBodyAngle", settings.shot.bodyAngle, -60.0f, 60.0f);
	read("Shot", "fEyesFromTop", settings.shot.eyesFromTop, 0.05f, 0.95f);
	read("Shot", "fEyesFromLeft", settings.shot.eyesFromLeft, 0.05f, 0.95f);
	read("Shot", "fGlideTime", settings.glideTime, 0.0f, 5.0f);
	settings.allowMirror = ini.GetBoolValue("Shot", "bAllowMirror", settings.allowMirror);
	settings.firstPersonOnly = ini.GetBoolValue("Shot", "bFirstPersonOnly", settings.firstPersonOnly);
	settings.everyone = ini.GetBoolValue("Who", "bEveryone", settings.everyone);
	settings.log = ini.GetBoolValue("Debug", "bLog", settings.log);
	return settings;
}
