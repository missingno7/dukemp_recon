// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/boss_porkchopper_e.h"
#include "game/gen/boss_porkchopper_child_e.h"
#include "game/gen/game_module_t.h"

const char *classname_boss_porkchopper = "boss_porkchopper";

void boss_porkchopper_e::touch(colldesc_t *a1)
{
	actor_mover_e::touch(a1);
}

void boss_porkchopper_e::play_damage_anim(float)
{
	if (anims[CHOPPER_ANIM_DAMAGE].active)
		skmod_remove_anim(anims[CHOPPER_ANIM_DAMAGE].model, anims[CHOPPER_ANIM_DAMAGE].anim);
	start_anim(CHOPPER_ANIM_DAMAGE);
}

void boss_porkchopper_e::vf_102(int, float, const vec3_t &, object_e *, entity_t *)
{
	if (vulcan_state == 2 && unk_14b8[0] && vulnerable) {
		vulcan_freeze_end = (float)server->loc_time + vulcan_freeze_time;
		// the bolt starts at a bone of the child, so the child stands in for the helicopter for a moment
		boss_porkchopper_child_e *vulcan = (boss_porkchopper_child_e *)field_15b8[0];
		vulcan->parent = (boss_porkchopper_e *)vulcan;
		((boss_porkchopper_child_e *)field_15b8[0])->spawn_bolt(((boss_porkchopper_child_e *)field_15b8[0])->center_bone, 35.0f, vulcan_freeze_time);
		((boss_porkchopper_child_e *)field_15b8[0])->parent = this;
	}
}

void boss_porkchopper_e::s_handler()
{
	entity_t::s_handler();
	if (drops.get_count() > 0) {
		for (vptrlist_t::node_t *node = drops.get_first(); node; node = drops.get_next(node)) {
			boss_drop_t *drop = (boss_drop_t *)drops.get_ptr(node);
			if (drop->picked_up->value || (drop->end_time != 0.0f && (float)server->loc_time > drop->end_time)) {
				drops.remove_pos(node);
				if (!drop->picked_up->value)
					srv_kill(server, drop->object);
				unregp(drop->picked_up);
				delete drop->picked_up;
				delete drop;
			}
		}
	}
}
