// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/class_130c50.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/area_ladder_e.h"
#include "game/gen/class_12d858.h"
#include "game/gen/class_138490.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_defs.h"
#include "plugins/p3_inl.h"

class_130c50::class_130c50()
{
	int i;

	type_user |= 0x800;
	storeable_state = 0;
	weapon = 0;
	command = 0;
	old_command = 0;
	status = 0;
	state = WPS_NONE;
	now = 0.0f;
	last_shot = 0.0f;
	anim_class = "single";
	anim_desc = 0;
	cur_anim = 0;
	anims = 0;
	anim_stopped = false;
	fade.active = false;
	for (i = 0; i < 5; i++)
		timers[i].active = false;
	have_pre_draw = 1;
	mass.physics = 0;
	draw_enabled = false;
	projectiles.list.init_mm(2, &projectiles.mm);
	idle_delay = 1.0f;
	field_b48.set(0.0f, 0.0f, 0.0f);
	field_b8b = false;
	field_b8c = false;
	vf_98(vec3_t(20.0f, 20.0f, 20.0f));
}

class_130c50::~class_130c50()
{
	sub_510b0();
	while (projectiles.list.get_count())
		projectiles.list.remove_first();
}

void class_130c50::init()
{
	actor_model_e::init();
	if (model_inst) {
		for (int i = 0; i < skmod_get_part_count(model_inst); i++) {
			if (stricmp(skmod_get_part_name(model_inst, i), "hide") == 0)
				skmod_set_part_visible(model_inst, i, false);
		}
	}
}

int class_130c50::vf_143(const char *name)
{
	for (int i = 0; i < WPS_COUNT; i++) {
		if (stricmp(name, weapon_state_names[i]) == 0)
			return i;
	}
	return -1;
}

void class_130c50::vf_132(vec3_t *dir)
{
	class_137378 *actor = (class_137378 *)owner;
	if (actor && actor->type & 2 && actor->type_user & 0x10) {
		actor->update_transforms();
		actor->vf_135(dir);
	}
}

void class_130c50::sub_508f0(vec3_t *pos)
{
	class_137378 *actor = (class_137378 *)owner;
	if (actor && actor->type & 2 && actor->type_user & 0x10) {
		actor->update_transforms();
		actor->vf_136(pos);
	}
}

void class_130c50::vf_133(vec3_t *out, const vec3_t &offset)
{
	mass.axial.matrix.mult_point(out, offset);
}

void class_130c50::vf_134(vec3_t *out, const vec3_t &offset)
{
	if (model_inst) {
		update_transforms();
		int bone = skmod_get_bone_index(model_inst, "m_flash");
		if (bone != -1) {
			matrix_t m;
			*out = offset;
			skmod_get_bone_transform(model_inst, bone, &m);
			m.mult_point(out);
			mass.axial.matrix.mult_point(out);
		}
	}
}

void class_130c50::c_handler()
{
	now = server->loc_time;
	sub_51520();
	if (field_b8b == true && !pose.crouched) {
		sub_51730();
	}
	field_b8b = pose.crouched;
	vf_137();
	if (!cur_anim) {
		status &= ~WPF_FIRE;
		old_command = command;
	} else {
		old_command = command;
	}
}

void class_130c50::vf_137()
{
	float time = skmod_get_time();
	sub_50fc0(time);
	if (fade.active == true && cur_anim && anims) {
		skmod_model_t *model = vf_142();
		if (model) {
			float frame_time = server->loc_tdelta;
			fade.left -= frame_time;
			if (fade.left <= 0.0f) {
				fade.active = false;
				skmod_set_anim_parm(model, cur_anim, 2, 1.0f);
				skmod_remove_anim(model, cur_anim);
				cur_anim = 0;
				if (fade.keep_status == true)
					status &= ~WPF_FIRE;
				vf_135(WPS_IDLE);
			} else {
				skmod_set_anim_parm(model, cur_anim, 4, fade.left / fade.time);
			}
		}
	}
	if (!anim_desc)
		anim_done = true;
	else if (time >= anim_end)
		anim_done = true;
	else
		anim_done = false;
}

bool class_130c50::vf_135(int id, int variant, float speed, float a4, float a5, float priority)
{
	if (field_b8c == true)
		return false;
	if (!anims)
		return false;
	skmod_model_t *model = vf_142();
	if (!model)
		return false;
	if (cur_anim) {
		fade.active = false;
		skmod_set_anim_parm(model, cur_anim, 2, 1.0f);
		skmod_remove_anim(model, cur_anim);
		cur_anim = 0;
	}
	anim_desc = anims->get_anim(id, variant);
	if (anim_desc && anim_desc->anim) {
		cur_anim = skmod_add_animation(model, anim_desc->anim);
		if (priority >= 0.0f)
			skmod_anim_priority(model, cur_anim, priority);
		else
			skmod_anim_priority(model, cur_anim, anim_desc->priority);
		skmod_set_anim_parm(model, cur_anim, 5, anim_desc->ease_in);
		skmod_set_anim_parm(model, cur_anim, 6, anim_desc->ease_in_time);
		if (a4 >= 0.0f)
			skmod_set_anim_parm(model, cur_anim, 7, a4);
		else
			skmod_set_anim_parm(model, cur_anim, 7, anim_desc->ease_out);
		if (a5 >= 0.0f)
			skmod_set_anim_parm(model, cur_anim, 8, a5);
		else
			skmod_set_anim_parm(model, cur_anim, 8, anim_desc->ease_out_time);
		skmod_set_anim_parm(model, cur_anim, 3, anim_desc->loop);
		skmod_set_anim_parm(model, cur_anim, 4, anim_desc->weight);
		skmod_set_anim_parm(model, cur_anim, 2, speed * anim_desc->speed);
		anim_end = (float)skmod_get_anim_parm(model, cur_anim, 1) - 0.05f;
		anim_stopped = false;
	}
	return true;
}

float class_130c50::vf_136()
{
	skmod_model_t *model = vf_142();
	float time = skmod_get_time();
	if (model && cur_anim) {
		float left = skmod_get_anim_parm(model, cur_anim, 1) - time;
		return left > 0.0f ? left : 0.0f;
	}
	return 0.0f;
}

void class_130c50::vf_138()
{
	if (anim_stopped != true && anims) {
		skmod_model_t *model = vf_142();
		if (model && cur_anim) {
			skmod_set_anim_parm(model, cur_anim, 2, 0.0f);
			anim_stopped = true;
		}
	}
}

void class_130c50::vf_139(float time, bool keep_status)
{
	if (anims) {
		skmod_model_t *model = vf_142();
		if (model && cur_anim) {
			skmod_set_anim_parm(model, cur_anim, 2, 0.0f);
			fade.active = true;
			fade.time = time;
			fade.left = time;
			fade.keep_status = keep_status;
		}
	}
}

skmod_model_t *class_130c50::vf_142()
{
	if (owner && owner->type & 2 && owner->type_user & 2)
		return ((actor_model_e *)owner)->model_inst;
	return 0;
}

void class_130c50::vf_144(anim_set_t *set, const char *section)
{
	anims = set;
	anims->load("scripts/weap/weapons.def", section, WPS_COUNT);
}

void class_130c50::sub_50f50(float delay, int id)
{
	int i = sub_50fa0();
	if (i != -1) {
		timers[i].active = true;
		timers[i].time = skmod_get_time() + delay;
		timers[i].id = id;
	}
}

int class_130c50::sub_50fa0()
{
	for (int i = 0; i < 5; i++) {
		if (!timers[i].active)
			return i;
	}
	return -1;
}

void class_130c50::sub_50fc0(float time)
{
	for (int i = 0; i < 5; i++) {
		if (!timers[i].active || time < timers[i].time)
			continue;
		timers[i].active = false;
		vf_131(timers[i].id);
	}
}

void class_130c50::sub_51000(class_12d858 *projectile)
{
	if (projectile && sub_51070(projectile) != true) {
		projectile->vf_133(this);
		projectiles.list.append(projectile);
	}
}

void class_130c50::sub_51040(class_12d858 *projectile)
{
	if (projectile)
		projectiles.list.remove_ptr_try(projectile);
}

bool class_130c50::sub_51070(class_12d858 *projectile)
{
	if (projectile) {
		for (projectiles.pos = projectiles.list.get_first(); projectiles.pos; projectiles.pos = projectiles.list.get_next(projectiles.pos)) {
			if (projectile == projectiles.list.get_ptr(projectiles.pos))
				return true;
		}
	}
	return false;
}

void class_130c50::sub_510b0()
{
	for (projectiles.pos = projectiles.list.get_first(); projectiles.pos; projectiles.pos = projectiles.list.get_next(projectiles.pos))
		((class_12d858 *)projectiles.list.get_ptr(projectiles.pos))->vf_133(0);
}

class_137000 *class_130c50::sub_510f0()
{
	if (!owner)
		return 0;
	return owner->type & 2 ? (class_137000 *)owner : 0;
}

void class_130c50::sub_51110(const char *section)
{
	void *pos;
	c_item_t *item = mm_precache("scripts/weap/weapons.def");
	if (item) {
		def_pool_t *pool = (def_pool_t *)ci_get_mem_fix(item);
		if (pool) {
			def_obj_t *def = pool->find(section, -1);
			if (def) {
				for (const char *key = def->get_entry_first(&pos); key; key = def->get_entry_next(&pos))
					vf_140(key, def);
			}
		}
		ci_unfix(item);
		ci_dec_refs(item);
	}
}

void class_130c50::vf_141(weapon_flash_t *flash)
{
	if (flash->active && flash->shader) {
		vec3_t dir, pos, ypr;
		matrix_t m;
		int width, height;

		vf_132(&dir);
		vf_134(&pos, vec3_t(0.0f, 0.0f, 0.0f));
		pos += dir * 15.0f;
		mass.axial.inverse.mult_vector(&dir, dir);
		mass.axial.inverse.mult_point(&pos, pos);
		if (!flash->position_valid) {
			flash->position = pos;
			flash->position_valid = true;
		} else {
			pos = flash->position;
		}
		cartes_2_ypr(&ypr, dir);
		m = mass.axial.matrix;
		m.translate(pos);
		m.rotate(ypr);

		shader_t *shader = (shader_t *)ci_get_mem_fix(flash->shader);
		if (shader) {
			shader->layer_sizes(&width, &height);
			ci_unfix(flash->shader);
		}
		float h = height * 0.2f;
		float w = width * 0.2f;
		flash->vertices[0].set(0.0f, h, -w);
		flash->vertices[1].set(0.0f, h, w);
		flash->vertices[2].set(0.0f, -h, -w);
		flash->vertices[3].set(0.0f, h, w);
		flash->vertices[4].set(0.0f, -h, w);
		flash->vertices[5].set(0.0f, -h, -w);

		rend_push_mult(&m, &m);
		vec3_t *vertices = flash->vertices;
		vec2_t *texcoords = flash->texcoords;
		unsigned long *colors = flash->colors;
		rend_cache_render(0x45, 0, 0, 0.0f, (g_type)0, flash->shader, 6, 0, &vertices, &colors, &texcoords, 0, 0, 0, 0, 0.0f, 0);
		rend_pop();
		if (now > flash->end_time)
			flash->active = false;
	}
}

void class_130c50::sub_51520()
{
	actor_player_e *player = game_module->sub_e7060(server);

	if (player && player == owner) {
		switch (player->field_c10) {
		case 3:
			pose.field_2 = true;
			pose.crouched = false;
			break;
		case 4:
			pose.field_2 = false;
			pose.crouched = true;
			break;
		default:
			pose.field_2 = false;
			pose.crouched = false;
			break;
		}
		switch (player->field_c1c) {
		case 2:
			pose.up = true;
			break;
		default:
			pose.up = false;
			break;
		}
		if (player->field_b20) {
			if (player->field_b7c == 6) {
				vec3_t v;
				pose.ladder = true;
				pose.ladder_left = false;
				int side = player->field_b20->vf_115(player);
				bool inside = player->field_b20->vf_114(player, &v);
				switch (player->field_bcc->type) {
				case 0:
					if ((side && inside) || (!side && !inside)) {
						pose.ladder_left = true;
						pose.ladder_back = false;
					} else {
						pose.ladder_left = false;
						pose.ladder_back = false;
					}
					break;
				case 1:
					pose.ladder_back = true;
					break;
				case 2:
					pose.ladder_back = true;
					break;
				}
			} else {
				pose.ladder = false;
			}
		} else if (player->field_bd8) {
			pose.ladder = true;
			pose.ladder_back = false;
			if (player->mass.c_rotation[1] == 0.0f)
				pose.ladder_left = false;
			else
				pose.ladder_left = true;
		} else {
			pose.ladder = false;
		}
		if (player->field_bd0)
			pose.swinging = true;
		else
			pose.swinging = false;
	} else {
		pose.crouched = false;
		pose.up = false;
		pose.ladder = false;
		pose.ladder_left = false;
		pose.ladder_back = false;
		pose.field_2 = false;
		pose.swinging = false;
	}
}

void class_130c50::sub_516b0(vec3_t *velocity)
{
	if (owner && owner->type & 2 && owner->type_user & 2)
		*velocity = ((class_137000 *)owner)->vf_100();
	else
		velocity->set(0.0f, 0.0f, 0.0f);
}

void class_130c50::vf_130()
{
	sub_51730();
	field_b8c = true;
}

void class_130c50::sub_51730()
{
	if (anims) {
		skmod_model_t *model = vf_142();
		if (model && cur_anim) {
			fade.active = false;
			skmod_set_anim_parm(model, cur_anim, 2, 1.0f);
			skmod_remove_anim(model, cur_anim);
			cur_anim = 0;
		}
	}
}

void class_130c50::vf_129()
{
	if (owner && owner->type & 2 && owner->type_user & 0x100) {
		((actor_player_e *)owner)->sub_7bdc0(this);
	}
}

void class_130c50::sub_550a0()
{
	if (state != WPS_IDLE && state != WPS_ATTACKING) {
		if (state == WPS_HOLSTERING && anim_done == true) {
			state = WPS_NONE;
			status &= ~WPF_DRAWN;
		}
	} else {
		if (!(command & WPF_DRAWN)) {
			if (vf_135(WPS_HOLSTERING)) {
				state = WPS_HOLSTERING;
			}
		}
	}
}

void class_130c50::sub_587f0()
{
	int old = state;
	if (!old) {
		if (WPF_DRAWN & command) {
			if (vf_135(WPS_UNHOLSTERING)) {
				draw_enabled = true;
				state = WPS_UNHOLSTERING;
				status |= WPF_DRAWN;
			}
		}
	} else {
		if (old == WPS_UNHOLSTERING && anim_done == true) {
			vf_135(WPS_IDLE);
			state = WPS_IDLE;
		}
	}
}

void class_130c50::destroy()
{
	actor_model_e::destroy();
}

void class_130c50::vf_128()
{
}

void class_130c50::vf_131(int a1)
{
}

void class_130c50::vf_140(const char *key, def_obj_t *def)
{
}
