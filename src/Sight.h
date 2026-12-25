#pragma once

#include "Shot.h"

namespace Sight
{
	// True when no wall, furniture or other person is between the head and a camera there, or right around that camera.
	bool IsClear(RE::Actor& a_actor, const Shot::Subject& a_subject, const Shot::View& a_view);
}
