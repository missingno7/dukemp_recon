// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_129970.h"
#include "game/gen/game_module_t.h"

class_129970::~class_129970()
{
}

void class_129970::destroy()
{
	if (field_ef4) {
		snd_delete(field_ef4);
		field_ef4 = 0;
	}
	if (field_ef8) {
		snd_delete(field_ef8);
		field_ef8 = 0;
	}
	if (field_efc) {
		snd_delete(field_efc);
		field_efc = 0;
	}
	if (field_f0c) {
		srv_kill(server, field_f0c);
		field_f0c = 0;
	}
	if (field_f48) {
		srv_kill(server, field_f48);
		field_f48 = 0;
	}
	if (field_f40) {
		srv_kill(server, field_f40);
		field_f40 = 0;
	}
	class_12b838::destroy();
}

void class_129970::vf_154()
{
	class_12b838::vf_154();
}

void class_129970::vf_152()
{
	class_12b838::vf_152();
}

void class_129970::vf_192(int a1, int a2, int a3, int a4)
{
	class_12b838::vf_192(a1, a2, a3, a4);
	if (field_af0) {
		if (field_f48) {
			srv_kill(server, field_f48);
			field_f48 = 0;
		}
		if (a4 != 10 || a3 != -1) {
			field_b7c |= 0x100;
			field_af0 = false;
			field_b01 = false;
			sub_226d0(0);
			field_b80 = 1;
		}
		if (field_ef4) {
			if (snd_playing(field_ef4)) {
				snd_stop(field_ef4);
			}
		}
		if (field_ef8) {
			if (snd_playing(field_ef8)) {
				snd_stop(field_ef8);
			}
		}
	}
}
