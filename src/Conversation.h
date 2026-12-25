#pragma once

#include "Shot.h"

// Reads the game: who the player is talking to, and whether that person can be filmed.
namespace Conversation
{
	// The person in the dialogue menu, or null when the menu is closed (or covered by barter/container menus).
	RE::NiPointer<RE::Actor> Partner();

	// Why this person gets the game's own camera, or null when they can be filmed.
	const char* Refusal(RE::Actor& a_actor, bool a_everyone);

	std::optional<Shot::Subject> Read(RE::Actor& a_actor);

	// The turn that would point a_heading at the player.
	float AngleToPlayer(const RE::Actor& a_actor, float a_heading);

	enum class Pose
	{
		kStanding,
		kSeated,   // any use of furniture, leaning too: it decides where the body points, only the head turns
		kChanging  // sitting down or getting up
	};

	Pose ReadPose(const RE::Actor& a_actor);
}
