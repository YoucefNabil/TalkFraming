#include "PlayerBody.h"

void PlayerBody::SetHidden(bool a_hidden)
{
	if (!a_hidden && !_hidden) {
		return;
	}
	const auto* player = RE::PlayerCharacter::GetSingleton();
	if (!player) {
		_hidden = false;
		return;
	}
	constexpr bool kModes[2]{ false, true };
	if (a_hidden) {
		// Re-applied every frame while hidden because Improved Camera shows and hides the body too.
		for (int i = 0; i < 2; ++i) {
			if (auto* body = player->Get3D(kModes[i])) {
				if (!_hidden) {
					_wasCulled[i] = body->GetAppCulled();
				}
				body->SetAppCulled(true);
			} else if (!_hidden) {
				_wasCulled[i] = true;
			}
		}
		_hidden = true;
		return;
	}

	// Only un-cull skeletons that were visible before the shot; never un-cull 1st-person arms while in 3rd person.
	const auto* camera = RE::PlayerCamera::GetSingleton();
	const bool  inFirstPerson = camera && camera->IsInFirstPerson();
	for (int i = 0; i < 2; ++i) {
		if (auto* body = player->Get3D(kModes[i])) {
			if (!_wasCulled[i] && (!kModes[i] || inFirstPerson)) {
				body->SetAppCulled(false);
			}
		}
	}
	_hidden = false;
}
