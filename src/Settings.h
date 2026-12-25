#pragma once

#include "Shot.h"

struct Settings
{
	Shot::Config shot;
	float        glideTime{ 0.5f };     // seconds
	bool         allowMirror{ false };  // false = never flip body angle to the opposite side when blocked
	bool         everyone{ true };      // false = followers only
	bool         log{ true };

	static Settings Load();
};
