// Talk Framing: consistent, rock-steady dialogue framing for Skyrim SE and AE.
// Copyright (C) 2026 Zork
//
// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General
// Public License as published by the Free Software Foundation, either version 3 of the License, or (at your
// option) any later version, with the additional permissions in EXCEPTIONS.md.
//
// This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License
// for more details. You should have received a copy of the GNU General Public License along with this program
// (LICENSE.txt). If not, see <https://www.gnu.org/licenses/>.
//
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Talking to someone always gives the same picture: the camera glides to a fixed place in front of them, whatever
// the distance, height or angle the player started from. Nobody is moved, only the camera.
//   Shot          the picture (no game code, see tests/shot_test.cpp)
//   Conversation  who the player talks to and whether they can be filmed
//   Sight         whether the camera has a clear view
//   PlayerBody    keeps the player's body out of the picture
//   Director      when to start, hold and go back
//   Hooks         where the game places the camera, and where others look at the player

#include "Director.h"
#include "Hooks.h"

namespace
{
	void OnMessage(SKSE::MessagingInterface::Message* a_message)
	{
		switch (a_message->type) {
		case SKSE::MessagingInterface::kDataLoaded:
			// Late, so that the shot is applied after the other camera mods.
			if (Hooks::Install()) {
				logger::info("hooks installed");
			} else {
				logger::critical("the game's code doesn't match, the plugin does nothing");
			}
			break;
		case SKSE::MessagingInterface::kPreLoadGame:
		case SKSE::MessagingInterface::kNewGame:
			Director::Get().Reset();
			break;
		default:
			break;
		}
	}
}

SKSEPluginInfo(
	.Version = REL::Version{ 1, 0, 2, 0 },
	.Name = "TalkFraming"sv,
	.Author = "Zorka"sv,
	.StructCompatibility = SKSE::StructCompatibility::Independent,
	.RuntimeCompatibility = SKSE::VersionIndependence::AddressLibrary)

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse);
	logger::info("TalkFraming {}", TALKFRAMING_VERSION);
	SKSE::AllocTrampoline(14);
	SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
	return true;
}
