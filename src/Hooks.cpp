#include "Hooks.h"

#include "Director.h"

// Two hooks, SE (1.5.97) + AE (1.6.x) via Address Library:
//   - PlayerCamera::Update (SE 49852 / AE 50784) calls TESCamera::Update (SE 32289 / AE 33025) at +0x1A6 on both SE
//     and AE. That call runs the camera state, which places the camera node. SmoothCam, TDM and others hook the same
//     call, so the shot goes on top of what they leave. The rest of PlayerCamera::Update then sees the final camera.
//   - PlayerCharacter::GetLookingAtLocation (vtable[0] slot 0x5B on both SE and AE) is the point others look at when
//     they look at the player. In first person it is the camera, so eyes follow the shot by themselves; in third
//     person it is the head bone, so the shot has to answer.
namespace
{
	constexpr REL::RelocationID kPlayerCameraUpdate{ 49852, 50784 };
	constexpr std::ptrdiff_t    kStateCall = 0x1A6;
	constexpr REL::RelocationID kCameraUpdate{ 32289, 33025 };
	constexpr std::ptrdiff_t    kScanLimit = 0x300;

	std::uintptr_t FindStateCall(std::uintptr_t a_updateStart, std::uintptr_t a_cameraUpdate)
	{
		const auto known = a_updateStart + kStateCall;
		if (*reinterpret_cast<const std::uint8_t*>(known) == 0xE8) {
			return known;
		}
		// Fallback if a future patch shifts the call offset: locate the direct E8 call to TESCamera::Update.
		for (std::ptrdiff_t off = 0; off < kScanLimit; ++off) {
			const auto p = a_updateStart + off;
			if (*reinterpret_cast<const std::uint8_t*>(p) == 0xE8 &&
				p + 5 + *reinterpret_cast<const std::int32_t*>(p + 1) == a_cameraUpdate) {
				logger::info("found camera state call at +{:#x} (shifted from +{:#x})", off, kStateCall);
				return p;
			}
		}
		return 0;
	}

	struct CameraUpdate
	{
		static void thunk(RE::TESCamera* a_camera)
		{
			func(a_camera);
			Director::Get().OnCameraUpdated(*a_camera);
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};

	struct LookingAtLocation
	{
		static constexpr std::size_t index = 0x5B;

		// A member function returning a struct: this first, then where the result goes.
		static RE::NiPoint3* thunk(const RE::PlayerCharacter* a_this, RE::NiPoint3* a_result)
		{
			auto* result = func(a_this, a_result);
			if (const auto eyes = Director::Get().Eyes()) {
				*result = *eyes;
			}
			return result;
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};
}

bool Hooks::Install()
{
	const auto updateStart = kPlayerCameraUpdate.address();
	const auto cameraUpdate = kCameraUpdate.address();
	const auto site = FindStateCall(updateStart, cameraUpdate);
	if (!site) {
		logger::critical("PlayerCamera::Update +{:#x} is not a call (runtime {})", kStateCall,
			REL::Module::get().version().string());
		return false;
	}
	if (site + 5 + *reinterpret_cast<const std::int32_t*>(site + 1) != cameraUpdate) {
		logger::info("the camera update is already hooked by another plugin, chaining to it");
	}
	CameraUpdate::func = SKSE::GetTrampoline().write_call<5>(site, CameraUpdate::thunk);

	REL::Relocation<std::uintptr_t> player{ RE::VTABLE_PlayerCharacter[0] };
	LookingAtLocation::func = player.write_vfunc(LookingAtLocation::index, LookingAtLocation::thunk);
	return true;
}
