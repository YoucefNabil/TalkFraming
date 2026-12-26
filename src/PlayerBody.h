#pragma once

// Hides the player's third-person body and/or first-person arms while the dialogue camera is active,
// restoring each skeleton to the visibility state it had before the shot.
class PlayerBody
{
public:
	void SetHidden(bool a_hideBody, bool a_hideFirstPerson);
	void Restore() { SetHidden(false, false); }

private:
	bool _hidden[2]{ false, false };
	bool _wasCulled[2]{ false, false };
};
