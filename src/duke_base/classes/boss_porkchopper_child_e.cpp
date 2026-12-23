// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/particles_class.h"
#include "game/state_dirs.h"
#include "game/gen/particles_e.h"
#include "game/gen/boss_porkchopper_child_e.h"
#include "p3/p3_defs.h"
#include "p3/p3_collide.h"
#include "game/gen/boss_porkchopper_e.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_explo_e.h"
#include "game/gen/actor_proj_fm_bolt_e.h"
#include "game/gen/game_module_t.h"
#include <string.h>

boss_porkchopper_child_e::boss_porkchopper_child_e()
{
	type_user |= 0x200000;
	storeable_state = false;
	have_pre_draw = true;
	parent = 0;
	gravity_disabled = true;
}

boss_porkchopper_child_e::~boss_porkchopper_child_e()
{
}

void boss_porkchopper_child_e::init()
{
	actor_model_e::init();
	hit = 0.0f;
	hit_damage = 0.0f;
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.stop_matcher.deny_superset(2, 0x100, false);
	mass.stop_matcher.deny_superset(2, 32, false);
	mass.stop_matcher.deny_superset(2, 0x2000, false);
}

void boss_porkchopper_child_e::destroy()
{
	actor_model_e::destroy();
}

void boss_porkchopper_child_e::vf_102(int type, float damage, const vec3_t &, object_e *object, entity_t *)
{
	if (damage <= 0.0f)
		return;
	if (type == 9 && strcmp(object->name, "bdo_ex") == 0)
		return;
	hit = 1.0f;
	hit_damage += damage;
}

void boss_porkchopper_child_e::pre_draw()
{
	entity_t::pre_draw();
	float damage = hit_damage;
	hit_damage = 0.0f;
	if (hit == 0.0f)
		return;
	hit = 0.0f;
	parent->update_transforms();
	switch (name[12]) {
	case 'w':	// porkchopper_wing
		if (parent->vulnerable && parent->health > parent->wing_lost_health) {
			spawn_bolt(parent->bone_wing_spawn, 50.0f, 2.0f);
			parent->health -= damage;
			game_module->sub_e7f30((int)(parent->health - parent->wing_lost_health));
			if (!parent->wing_bp1_broken && parent->health < parent->wing_bp1_health) {
				parent->wing_bp1_broken = true;
				skmod_set_part_visible_by_name(model_inst, parent->def->get_value("part_name", parent->def->get_int("wing_bp1", -1)), false);
				parent->parts[PART_WING].debris->mass.position_velocity = parent->vf_100();
				parent->parts[PART_WING].debris->activate.send(sid, uid, 1);
				parent->parts[PART_WING].smoke->rate_max = 17.0f;
				parent->parts[PART_WING].smoke->rate_min = 15.0f;
				parent->play_damage_anim(0.2f);
				snd_distances(parent->lose_part_sound, parent->sound_near, parent->sound_far);
				snd_position(parent->lose_part_sound, parent->get_world_pos());
				snd_play(parent->lose_part_sound);
			}
			if (!parent->wing_bp2_broken && parent->health < parent->wing_bp2_health) {
				parent->wing_bp2_broken = true;
				skmod_set_part_visible_by_name(model_inst, parent->def->get_value("part_name", parent->def->get_int("wing_bp2", -1)), false);
				parent->parts[PART_WING].debris->mass.position_velocity = parent->vf_100();
				parent->parts[PART_WING].debris->activate.send(sid, uid, 1);
				parent->parts[PART_WING].smoke->rate_max = 25.0f;
				parent->parts[PART_WING].smoke->rate_min = 20.0f;
				parent->play_damage_anim(0.3f);
				snd_distances(parent->lose_part_sound, parent->sound_near * 1.2f, parent->sound_far);
				snd_position(parent->lose_part_sound, parent->get_world_pos());
				snd_play(parent->lose_part_sound);
			}
			if (!parent->wing_bp3_broken && parent->health < parent->wing_bp3_health) {
				parent->wing_bp3_broken = true;
				skmod_set_part_visible_by_name(model_inst, parent->def->get_value("part_name", parent->def->get_int("wing_bp3", -1)), false);
				parent->parts[PART_WING].debris->mass.position_velocity = parent->vf_100();
				parent->parts[PART_WING].debris->activate.send(sid, uid, 1);
				parent->parts[PART_WING].smoke->rate_max = 30.0f;
				parent->parts[PART_WING].smoke->rate_min = 25.0f;
				parent->play_damage_anim(0.5f);
				snd_distances(parent->lose_part_sound, parent->sound_near * 1.4f, parent->sound_far);
				snd_position(parent->lose_part_sound, parent->get_world_pos());
				snd_play(parent->lose_part_sound);
			}
			if (!parent->wing_bp4_broken && parent->health < parent->wing_bp4_health) {
				parent->wing_bp4_broken = true;
				skmod_set_part_visible_by_name(model_inst, parent->def->get_value("part_name", parent->def->get_int("wing_bp4", -1)), false);
				parent->parts[PART_WING].debris->mass.position_velocity = parent->vf_100();
				parent->parts[PART_WING].debris->activate.send(sid, uid, 1);
				parent->parts[PART_WING].smoke->rate_max = 40.0f;
				parent->parts[PART_WING].smoke->rate_min = 35.0f;
				parent->play_damage_anim(0.7f);
				snd_distances(parent->lose_part_sound, parent->sound_near * 2.0f, parent->sound_far);
				snd_position(parent->lose_part_sound, parent->get_world_pos());
				snd_play(parent->lose_part_sound);
			}
			if (parent->health <= parent->wing_lost_health) {
				parent->parts[PART_WING].debris->sub_65780("amount_min", 15.0f);
				parent->parts[PART_WING].debris->sub_65780("amount_max", 25.0f);
				parent->parts[PART_WING].debris->sub_65780("scale_min", 1.0f);
				parent->parts[PART_WING].debris->sub_65780("scale_max", 1.5f);
				parent->parts[PART_WING].debris->mass.position_velocity = parent->vf_100();
				parent->parts[PART_WING].debris->activate.send(sid, uid, 1);
				parent->parts[PART_WING].smoke->rate_max = 0.0f;
				parent->parts[PART_WING].smoke->rate_min = 0.0f;
				explode(parent->bone_wing_spawn);
				parent->play_damage_anim(1.0f);
				snd_position(parent->lose_wing_sound, parent->get_world_pos());
				snd_play(parent->lose_wing_sound);
			}
		}
		break;
	case 'v':	// porkchopper_vulcan
		if (parent->vulcan_vulnerable && parent->vulnerable && parent->vulcan_health > 0.0f) {
			spawn_bolt(parent->bone_vulcan_spawn, 35.0f, 2.0f);
			parent->vulcan_freeze_end = (float)server->loc_time + parent->vulcan_freeze_time;
			if (parent->vulcan_state == 3) {
				parent->vulcan_health -= damage;
				if (!parent->gun_bp1_broken && parent->vulcan_max_health * 0.66f > parent->vulcan_health) {
					parent->gun_bp1_broken = true;
					skmod_set_part_visible_by_name(model_inst, parent->def->get_value("part_name", parent->def->get_int("gun_bp1", -1)), false);
					parent->parts[PART_GUN].debris->mass.position_velocity = parent->vf_100();
					parent->parts[PART_GUN].debris->activate.send(sid, uid, 1);
					parent->parts[PART_GUN].smoke->rate_max = 27.0f;
					parent->parts[PART_GUN].smoke->rate_min = 25.0f;
					parent->play_damage_anim(0.2f);
					snd_position(parent->lose_part_sound, parent->get_world_pos());
					snd_play(parent->lose_part_sound);
				}
				if (!parent->gun_bp2_broken && parent->vulcan_max_health * 0.33f > parent->vulcan_health) {
					parent->gun_bp2_broken = true;
					skmod_set_part_visible_by_name(model_inst, parent->def->get_value("part_name", parent->def->get_int("gun_bp2", -1)), false);
					parent->parts[PART_GUN].debris->mass.position_velocity = parent->vf_100();
					parent->parts[PART_GUN].debris->activate.send(sid, uid, 1);
					parent->parts[PART_GUN].smoke->rate_max = 35.0f;
					parent->parts[PART_GUN].smoke->rate_min = 30.0f;
					skmod_set_part_visible_by_name(parent->model_inst, parent->def->get_value("part_name", parent->def->get_int("pigdrop_bp1", -1)), false);
					parent->parts[PART_PIGDROP].debris->mass.position_velocity = parent->vf_100();
					parent->parts[PART_PIGDROP].debris->activate.send(sid, uid, 1);
					parent->parts[PART_PIGDROP].smoke->rate_max = 35.0f;
					parent->parts[PART_PIGDROP].smoke->rate_min = 30.0f;
					explode(parent->bone_fuselage_front_spawn);
					parent->play_damage_anim(0.5f);
					snd_position(parent->lose_part_sound, parent->get_world_pos());
					snd_play(parent->lose_part_sound);
				}
				if (parent->vulcan_health <= 0.0f) {
					parent->parts[PART_GUN].debris->sub_65780("amount_min", 15.0f);
					parent->parts[PART_GUN].debris->sub_65780("amount_max", 25.0f);
					parent->parts[PART_GUN].debris->sub_65780("scale_min", 1.0f);
					parent->parts[PART_GUN].debris->sub_65780("scale_max", 1.5f);
					parent->parts[PART_GUN].debris->mass.position_velocity = parent->vf_100();
					parent->parts[PART_GUN].debris->activate.send(sid, uid, 1);
					explode(parent->bone_vulcan_spawn);
					parent->play_damage_anim(1.0f);
					snd_position(parent->lose_part_sound, parent->get_world_pos());
					snd_play(parent->lose_part_sound);
					parent->vulcan_fire = false;
					parent->vulcan_lost_time = (float)server->loc_time;
				}
			}
		}
		break;
	case 'e':	// porkchopper_engine
		if (parent->vulnerable && parent->drop_pig_num <= 0 && parent->health > 0.0f) {
			spawn_bolt(parent->bone_engine_spawn, 50.0f, 2.0f);
			parent->health -= damage;
			game_module->sub_e7f30((int)parent->health);
			if (!parent->engine_bp1_broken && parent->health < parent->engine_bp1_health) {
				parent->engine_bp1_broken = true;
				skmod_set_part_visible_by_name(model_inst, parent->def->get_value("part_name", parent->def->get_int("engine_bp1", -1)), false);
				parent->parts[PART_ENGINE].debris->mass.position_velocity = parent->vf_100();
				parent->parts[PART_ENGINE].debris->activate.send(sid, uid, 1);
				parent->parts[PART_ENGINE].smoke->rate_max = 30.0f;
				parent->parts[PART_ENGINE].smoke->rate_min = 25.0f;
				skmod_set_part_visible_by_name(parent->model_inst, parent->def->get_value("part_name", parent->def->get_int("engine_aux_bp1", -1)), false);
				parent->parts[PART_ENGINE_AUX1].debris->mass.position_velocity = parent->vf_100();
				parent->parts[PART_ENGINE_AUX1].debris->activate.send(sid, uid, 1);
				parent->parts[PART_ENGINE_AUX1].smoke->rate_max = 30.0f;
				parent->parts[PART_ENGINE_AUX1].smoke->rate_min = 25.0f;
				explode(parent->bone_rear_stab_spawn);
				parent->play_damage_anim(0.2f);
				snd_position(parent->lose_part_sound, parent->get_world_pos());
				snd_play(parent->lose_part_sound);
			}
			if (!parent->engine_bp2_broken && parent->health < parent->engine_bp2_health) {
				parent->engine_bp2_broken = true;
				skmod_set_part_visible_by_name(model_inst, parent->def->get_value("part_name", parent->def->get_int("engine_bp2", -1)), false);
				parent->parts[PART_ENGINE].debris->mass.position_velocity = parent->vf_100();
				parent->parts[PART_ENGINE].debris->activate.send(sid, uid, 1);
				parent->parts[PART_ENGINE].smoke->rate_max = 35.0f;
				parent->parts[PART_ENGINE].smoke->rate_min = 30.0f;
				skmod_set_part_visible_by_name(parent->model_inst, parent->def->get_value("part_name", parent->def->get_int("engine_aux_bp2", -1)), false);
				parent->parts[PART_ENGINE_AUX2].debris->mass.position_velocity = parent->vf_100();
				parent->parts[PART_ENGINE_AUX2].debris->activate.send(sid, uid, 1);
				parent->parts[PART_ENGINE_AUX2].smoke->rate_max = 30.0f;
				parent->parts[PART_ENGINE_AUX2].smoke->rate_min = 25.0f;
				explode(parent->bone_windshield_spawn);
				parent->play_damage_anim(0.4f);
				snd_position(parent->lose_part_sound, parent->get_world_pos());
				snd_play(parent->lose_part_sound);
			}
			if (!parent->engine_bp3_broken && parent->health < parent->engine_bp3_health) {
				parent->engine_bp3_broken = true;
				skmod_set_part_visible_by_name(model_inst, parent->def->get_value("part_name", parent->def->get_int("engine_bp3", -1)), false);
				parent->parts[PART_ENGINE].debris->mass.position_velocity = parent->vf_100();
				parent->parts[PART_ENGINE].debris->activate.send(sid, uid, 1);
				parent->parts[PART_ENGINE].smoke->rate_max = 45.0f;
				parent->parts[PART_ENGINE].smoke->rate_min = 35.0f;
				skmod_set_part_visible_by_name(parent->model_inst, parent->def->get_value("part_name", parent->def->get_int("engine_aux_bp3", -1)), false);
				parent->parts[PART_ENGINE_AUX3].debris->mass.position_velocity = parent->vf_100();
				parent->parts[PART_ENGINE_AUX3].debris->activate.send(sid, uid, 1);
				parent->parts[PART_ENGINE_AUX3].smoke->rate_max = 30.0f;
				parent->parts[PART_ENGINE_AUX3].smoke->rate_min = 25.0f;
				explode(parent->bone_fuselage_rear_spawn);
				parent->play_damage_anim(0.7f);
				snd_position(parent->lose_part_sound, parent->get_world_pos());
				snd_play(parent->lose_part_sound);
			}
			if (parent->health <= 0.0f) {
				parent->parts[PART_ENGINE].debris->sub_65780("amount_min", 15.0f);
				parent->parts[PART_ENGINE].debris->sub_65780("amount_max", 25.0f);
				parent->parts[PART_ENGINE].debris->sub_65780("scale_min", 1.0f);
				parent->parts[PART_ENGINE].debris->sub_65780("scale_max", 1.5f);
				parent->parts[PART_ENGINE].debris->mass.position_velocity = parent->vf_100();
				parent->parts[PART_ENGINE].debris->activate.send(sid, uid, 1);
				explode(parent->bone_engine_spawn);
				parent->play_damage_anim(1.0f);
				snd_position(parent->lose_part_sound, parent->get_world_pos());
				snd_play(parent->lose_part_sound);
			}
		}
		break;
	}
}

void boss_porkchopper_child_e::draw(const vec3_t &view)
{
	actor_model_e::draw(view);
	if (!model_enabled) {
		model_enabled = true;
		skmod_set_model_enabled(model_inst, true);
		for (int i = 0; i < attachment_count; i++)
			skmod_set_model_enabled(attachments[i], model_enabled);
	}
}

void boss_porkchopper_child_e::spawn_bolt(int bone, float radius, float duration)
{
	actor_proj_fm_bolt_e *bolt = (actor_proj_fm_bolt_e *)game_module->sub_e9120(server, classname_actor_proj_fm_bolt, 0);
	bolt->init();
	parent->get_bone_world_pos(&bolt->mass.r_position, bone);
	bolt->set_transforms_dirty();
	bolt->damage = 0.0f;
	bolt->radius = radius;
	bolt->spark_time = 0.05f;
	bolt->target_time = duration;
	while (field_a20) {
		class_137000 *old = field_a20->object;
		sub_8b580(old);
		srv_kill(old->server, old);
	}
	colldesc_t collision;
	collision.entity = this;
	bolt->touch(&collision);
}

void boss_porkchopper_child_e::explode(int bone)
{
	actor_explo_e *explosion = (actor_explo_e *)game_module->sub_e9120(server, classname_actor_explo, 0);
	explosion->vf_132("Effect 1");
	explosion->init();
	parent->get_bone_world_pos(&explosion->mass.r_position, bone);
	explosion->mass.position_velocity = parent->vf_100();
	explosion->set_transforms_dirty();
	explosion->damage_amount = 0.0f;
}

const vec3_t &boss_porkchopper_child_e::get_world_pos()
{
	get_bone_world_pos(&center, center_bone);
	return center;
}

const char *classname_boss_porkchopper_child = "boss_porkchopper_child";
