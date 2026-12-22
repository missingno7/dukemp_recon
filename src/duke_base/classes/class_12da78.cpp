// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_12da78.h"
#include "game/gen/game_module_t.h"

class_12da78 *class_12da78::sub_398a0()
{
	if (!field_b30) {
		return this;
	} else {
		return (class_12da78 *)field_b30;
	}
}

class_12da78::class_12da78()
{
}

class_12da78::~class_12da78()
{
}

void class_12da78::init()
{
	field_bd0 = 0;
	class_12d858::init();
}
