#include "PlayerBody.h"

void PlayerBody::SetHidden(bool a_hideBody, bool a_hideFirstPerson)
{
	const bool want[2]{ a_hideBody, a_hideFirstPerson };
	if (!want[0] && !want[1] && !_hidden[0] && !_hidden[1]) {
		return;
	}
	const auto* player = RE::PlayerCharacter::GetSingleton();
	if (!player) {
		_hidden[0] = _hidden[1] = false;
		return;
	}
	const auto*    camera = RE::PlayerCamera::GetSingleton();
	const bool     inFirstPerson = camera && camera->IsInFirstPerson();
	constexpr bool kModes[2]{ false, true };

	for (int i = 0; i < 2; ++i) {
		auto* body = player->Get3D(kModes[i]);
		if (want[i]) {
			// Re-applied every frame while hidden because Improved Camera toggles visibility too.
			if (!_hidden[i]) {
				_wasCulled[i] = body ? body->GetAppCulled() : true;
			}
			if (body) {
				body->SetAppCulled(true);
			}
			_hidden[i] = true;
		} else if (_hidden[i]) {
			// Restore prior visibility, also handling POV switches that happened mid-conversation:
			//   - 3rd-person body: always un-cull if we ended in 3rd person, else only if it was visible before (Improved Camera).
			//   - 1st-person arms: only un-cull if we ended in 1st person and they were visible before.
			const bool shouldShow = kModes[i] ? (!_wasCulled[i] && inFirstPerson) : (!_wasCulled[i] || !inFirstPerson);
			if (body && shouldShow) {
				body->SetAppCulled(false);
			}
			_hidden[i] = false;
		}
	}
}
