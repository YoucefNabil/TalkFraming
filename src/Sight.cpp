#include "Sight.h"

namespace
{
	constexpr float kSkipHead = 14.0f;    // start outside the head and its hair
	constexpr float kBehind = 8.0f;       // room behind the camera
	constexpr float kSideways = 9.0f;     // room left and right of it
	constexpr float kPersonRoom = 22.0f;  // from the line of sight to the middle of someone else

	bool Hits(const RE::bhkWorld& a_world, const Shot::Vec3& a_from, const Shot::Vec3& a_to)
	{
		const float     scale = RE::bhkWorld::GetWorldScale();
		RE::bhkPickData pick;
		pick.rayInput.from = RE::NiPoint3(a_from.x, a_from.y, a_from.z) * scale;
		pick.rayInput.to = RE::NiPoint3(a_to.x, a_to.y, a_to.z) * scale;
		pick.rayInput.filterInfo.SetCollisionLayer(RE::COL_LAYER::kLOS);
		const_cast<RE::bhkWorld&>(a_world).PickObject(pick);
		if (!pick.rayOutput.HasHit()) {
			return false;
		}
		// People are looked for separately, and the player is hidden when they are in the picture.
		const auto* ref = pick.rayOutput.rootCollidable ? RE::TESHavokUtilities::FindCollidableRef(*pick.rayOutput.rootCollidable) : nullptr;
		return !ref || !ref->Is(RE::FormType::ActorCharacter);
	}

	// Someone across the table, for example.
	bool IsSomeoneBetween(const RE::Actor& a_filmed, const Shot::Vec3& a_from, const Shot::Vec3& a_to)
	{
		const auto along = a_to - a_from;
		const float lenSq = along.Dot(along);
		if (lenSq < 1e-4f) {
			return false;
		}
		for (const auto& handle : RE::ProcessLists::GetSingleton()->highActorHandles) {
			const auto other = handle.get();
			if (!other || other.get() == &a_filmed || other->IsPlayerRef() || other->IsDead() || other->IsDisabled()) {
				continue;
			}
			const auto* root = other->Get3D(false);
			const auto* head = root ? const_cast<RE::NiAVObject*>(root)->GetObjectByName("NPC Head [Head]") : nullptr;
			if (!head) {
				continue;
			}
			const Shot::Vec3 at{ head->world.translate.x, head->world.translate.y, head->world.translate.z };
			const float      nearest = std::clamp((at - a_from).Dot(along) / lenSq, 0.0f, 1.0f);
			auto             gap = at - (a_from + along * nearest);
			gap.z = std::max(-gap.z, 0.0f);  // a head above the line still has a body on it
			if (gap.Length() < kPersonRoom) {
				return true;
			}
		}
		return false;
	}
}

namespace Sight
{
	bool IsClear(RE::Actor& a_actor, const Shot::Subject& a_subject, const Shot::View& a_view)
	{
		const auto* cell = a_actor.GetParentCell();
		const auto* world = cell ? cell->GetbhkWorld() : nullptr;
		if (!world) {
			return false;
		}
		const auto away = (a_view.position - a_subject.head).Unit();
		const auto from = a_subject.head + away * kSkipHead;
		const auto to = a_view.position + away * kBehind;
		const auto right = a_view.forward.Cross(a_view.up).Unit() * kSideways;

		if (IsSomeoneBetween(a_actor, from, to)) {
			return false;
		}
		RE::BSReadLockGuard lock(world->worldLock);
		return !Hits(*world, from, to) && !Hits(*world, from, to + right) && !Hits(*world, from, to - right);
	}
}
