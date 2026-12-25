# Talk Framing

Consistent, rock-steady dialogue framing for **Skyrim Special Edition & Anniversary Edition (SE 1.5.97 and AE 1.6.x)** via a single universal SKSE plugin.

## What it does

Every conversation glides the camera cleanly to a consistent portrait frame in front of the NPC's face — regardless of the distance, height, or angle you started from — without ever touching your FOV, your camera settings, or moving the NPC or player.

- **No FOV shifts or dizzying camera tweaks:** Unlike dialogue camera mods that zoom/warp your FOV or shake with every tiny head movement, Talk Framing keeps your exact FOV (scaling camera distance automatically so the NPC fills the same share of the screen at any FOV) and locks onto the head pivot with steady anchor thresholds so speech, nods, and breathing never spin the camera.
- **Face-to-face seated conversations:** When you talk to someone seated at a bench, chair, or tavern table — even from beside or behind them — the camera orbits smoothly around to frame them from across the table, while redirecting their gaze cleanly to the lens.
- **Quest- and cloth-safe:** Neither the NPC nor the player is teleported or forced into animations, so quests, furniture, and HDT-SMP/FSMP cloth physics are never disturbed.
- **Works alongside camera mods:** Hooks late on `PlayerCamera::Update` so it chains cleanly over SmoothCam, Improved Camera, and True Directional Movement, and restores each player skeleton's exact cull state on exit.
- **Live INI tuning:** `Data/SKSE/Plugins/TalkFraming.ini` is reloaded at the start of every conversation.

## Requirements

- **Skyrim Special Edition (1.5.97)** or **Anniversary Edition (1.6.x)**
- **SKSE64** matching your game version
- **Address Library for SKSE Plugins** (SE or AE edition matching your game)

## Building from source

Requires Visual Studio 2022 (C++ desktop workload), CMake 3.24+, Ninja, and vcpkg (bundled with Visual Studio).

```cmd
git clone --recursive https://github.com/YoucefNabil/TalkFraming.git
cd TalkFraming
build.cmd Release
```

Run the standalone framing math unit tests (no Skyrim required):

```cmd
build\Release\shot_test.exe
```

## License

Copyright (C) 2026 Zork.

Licensed under the **GNU General Public License v3.0 or later** (`LICENSE.txt`) with the additional permissions in `EXCEPTIONS.md` (inherited from [CommonLibSSE-NG](https://github.com/alandtse/CommonLibSSE-NG)). Third-party notices are listed in `THIRD-PARTY-NOTICES.txt`.
