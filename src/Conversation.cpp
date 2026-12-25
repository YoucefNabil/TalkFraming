#include "Conversation.h"

namespace
{
	constexpr RE::FormID kPotentialFollowerFaction = 0x5C84D;
	constexpr RE::FormID kCurrentFollowerFaction = 0x5C84E;
	constexpr RE::FormID kActorTypeNPC = 0x13794;

	bool IsInFaction(const RE::Actor& a_actor, RE::FormID a_faction)
	{
		const auto* faction = RE::TESForm::LookupByID<RE::TESFaction>(a_faction);
		return faction && a_actor.IsInFaction(faction);
	}

	// Followers count before they are recruited too.
	bool IsFollower(const RE::Actor& a_actor)
	{
		return a_actor.IsPlayerTeammate() || IsInFaction(a_actor, kCurrentFollowerFaction) ||
		       IsInFaction(a_actor, kPotentialFollowerFaction);
	}
}

namespace Conversation
{
	RE::NiPointer<RE::Actor> Partner()
	{
		if (auto* ui = RE::UI::GetSingleton()) {
			if (ui->IsMenuOpen(RE::BarterMenu::MENU_NAME) || ui->IsMenuOpen(RE::GiftMenu::MENU_NAME) ||
				ui->IsMenuOpen(RE::ContainerMenu::MENU_NAME)) {
				return nullptr;
			}
		}
		const auto* topics = RE::MenuTopicManager::GetSingleton();
		if (!topics || !topics->menuOpen) {
			return nullptr;
		}
		const auto speaker = topics->speaker.get();
		return RE::NiPointer<RE::Actor>(speaker ? speaker->As<RE::Actor>() : nullptr);
	}

	const char* Refusal(RE::Actor& a_actor, bool a_everyone)
	{
		const auto* race = a_actor.GetRace();
		const auto* state = a_actor.AsActorState();
		if (!a_everyone && !IsFollower(a_actor)) {
			return "not a follower";
		}
		if (!race || !race->HasKeywordID(kActorTypeNPC)) {
			return "not a person";
		}
		if (a_actor.IsDead() || a_actor.IsInCombat() || state->IsBleedingOut()) {
			return "fighting or down";
		}
		if (a_actor.IsOnMount()) {
			return "riding";
		}
		const auto sitSleep = state->GetSitSleepState();
		if (sitSleep == RE::SIT_SLEEP_STATE::kIsSleeping || sitSleep == RE::SIT_SLEEP_STATE::kWantToSleep ||
			sitSleep == RE::SIT_SLEEP_STATE::kWantToWake) {
			return "sleeping";
		}
		return nullptr;
	}

	std::optional<Shot::Subject> Read(RE::Actor& a_actor)
	{
		auto* root = a_actor.Get3D(false);
		auto* head = root ? root->GetObjectByName("NPC Head [Head]") : nullptr;
		if (!head) {
			return std::nullopt;
		}
		// Read the head pivot (doesn't swing when the head turns/nods) and root heading (doesn't sway with breathing).
		const auto& at = head->world.translate;
		const float actorScale = a_actor.GetScale();
		const float scale = std::clamp(actorScale > 0.0f ? actorScale : head->world.scale, 0.7f, 1.4f);
		return Shot::Subject{ { at.x, at.y, at.z }, a_actor.GetAngleZ(), scale };
	}

	float AngleToPlayer(const RE::Actor& a_actor, float a_heading)
	{
		const auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return 0.0f;
		}
		const auto toPlayer = player->GetPosition() - a_actor.GetPosition();
		return Shot::AngleBetween(a_heading, std::atan2(toPlayer.x, toPlayer.y));
	}

	Pose ReadPose(const RE::Actor& a_actor)
	{
		switch (a_actor.AsActorState()->GetSitSleepState()) {
		case RE::SIT_SLEEP_STATE::kNormal:
			return Pose::kStanding;
		case RE::SIT_SLEEP_STATE::kIsSitting:
			return Pose::kSeated;
		default:
			return Pose::kChanging;
		}
	}
}
