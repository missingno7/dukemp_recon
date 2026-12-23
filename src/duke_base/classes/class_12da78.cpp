// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/class_12da78.h"
#include "game/gen/class_12a088.h"
#include "game/game_material.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_collide.h"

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

void class_12da78::sub_39ba0(class_12a088 *ratoid)
{
	if (field_bd0)
		sub_39bd0(field_bd0);
	ratoid->refs++;
	refs++;
	field_bd0 = ratoid;
	ratoid->grenade = this;
}

void class_12da78::sub_39bd0(class_12a088 *ratoid)
{
	if (ratoid == field_bd0) {
		field_bd0->refs--;
		refs--;
		field_bd0->avoid = false;
		field_bd0->grenade = 0;
		field_bd0 = 0;
	}
}

void class_12da78::destroy()
{
	if (field_bd0)
		sub_39bd0(field_bd0);
	class_12d858::destroy();
}

void class_12da78::c_handler()
{
	class_12d858::c_handler();
	if (field_bd0 && !field_bd0->avoid && !field_bd0->avoided) {
		if (vf_100().length_squared() < 25.0f)
			field_bd0->avoid = true;
	}
}

void class_12da78::touch(colldesc_t *desc)
{
	class_12d858::touch(desc);
	if (vf_100().length_squared() > 0.001f) {
		if (desc->entity && (desc->entity->type & 0x200000) && (desc->entity->type_user & 0x400)) {
			material_t *data = material_get_data(desc->material_idx);
			if (data) {
				game_material_t *material = (game_material_t *)data;
				if (material) {
					object_e *dust = (object_e *)game_module->sub_e90e0(server, material->dust_script.get_text(), 0);
					if (dust) {
						dust->mass.r_position = get_world_pos();
						dust->mass.c_rotation = vec3_t(90.0f, 0.0f, 0.0f);
					}
				}
			}
		}
	}
}
