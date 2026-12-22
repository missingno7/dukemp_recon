// 0xc7630: member function of a class that is not known yet; called by 0x3c2e0, 0x3d300, 0x650f0, 0x6b320, 0xcb630 and 0xcbcc0.
#include "game/game.h"

class class_c7630 {	// name ours
public:
	char unk_0[644];
	int field_284;	// 0x284
	char unk_288[36];
	int field_2ac;	// 0x2ac
	bool sub_c7630();
};

bool class_c7630::sub_c7630()
{
	if (field_2ac > 0 || field_284 > 0)
		return true;
	return false;
}
