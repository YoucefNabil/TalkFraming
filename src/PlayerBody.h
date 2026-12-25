#pragma once

// Hides the player's own body (and first-person arms) while it would be in the picture,
// restoring each skeleton to the visibility state it had before the shot.
class PlayerBody
{
public:
	void SetHidden(bool a_hidden);

private:
	bool _hidden{ false };
	bool _wasCulled[2]{ false, false };
};
