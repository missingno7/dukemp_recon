// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/monst_gatoroidB_e.h"
#include "p3/p3_system.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_gatoroidB = "monst_gatoroidB";

monst_gatoroidB_e::monst_gatoroidB_e()
{
	flags.boss = true;
	flags.dormant = true;
	activate.assign(PA_input);
	activate.set_type(PT_logical);
	regp(&activate, "activate");
}

void monst_gatoroidB_e::init()
{
	monst_gatoroid3_e::init();
	drop_health = div_acc(health, spawnscript_count);
}

void monst_gatoroidB_e::s_handler()
{
	if (flags.dormant) {
		if (activate.changed && activate.value)
			net_send_u8(0x83, true);
		next_attack_time = (float)server->loc_time + 3.0f;
	} else {
		vf_167();
		class_12b838::s_handler();
		if (!flags.dormant)
			sub_2ea30(20.0f, true);
	}
}

void monst_gatoroidB_e::vf_191(int a1, float a2, const vec3_t &a3, int a4, entity_t *a5)
{
	class_1284e8::vf_191(a1, a2, a3, a4, a5);
	while ((health > 0.0f ? health : 0.0f) < spawnscript_count * drop_health)
		vf_189();
}

void monst_gatoroidB_e::vf_189()
{
	if ((server->flags & 8) && spawnscript_count) {
		spawnscript_count--;
		if (!spawnscript[spawnscript_count])
			return;
		actor_mover_e *object = (actor_mover_e *)srv_spawn_script_ex(server, spawnscript[spawnscript_count], "monst_drop", NET_authority, NET_simulated);
		if (!object)
			return;
		if (object->type_user & 4) {
			object->mass.r_position = mass.r_position;
			object->apply_acceleration(vec3_t(0.0f, 150.0f, 0.0f));
			object->gravity_disabled = false;
			object->mass.steady = false;
			if (object->type_user & 0x10)
				((class_137378 *)object)->field_b38 = mass.r_position;
		}
		v_snprintf(object->name, 63, "drop-%s", object->get_classname());
		srv_replicate(server, object);
	}
	set_value_size("spawnscript", spawnscript_count);
}

monst_gatoroidB_e::~monst_gatoroidB_e()
{
}

void monst_gatoroidB_e::destroy()
{
	class_1284e8::destroy();
}

void monst_gatoroidB_e::vf_194(bool a1)
{
}
