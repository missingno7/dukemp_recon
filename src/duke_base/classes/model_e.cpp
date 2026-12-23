// Names: see the header.
#include "game/menu_command.h"
#include "game/loop_forever.h"
#include "game/gen/model_e.h"
#include "p3/p3_collide.h"
#include <float.h>
#include <stdlib.h>
#include <string.h>
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_model = "model";

static const bool def_collision = false;
static const bool def_drop = false;
static const bool def_start_animated = true;
static const bool def_start_visible = true;
static const bool def_start_hide_parts = true;
static const bool def_start_alt_skins = false;
static const bool def_anim_looped = true;
static const int def_max_lights = -1;
static const float def_vis_radius = -1.0f;
static vec3_t def_model_scale_value(1.0f, 1.0f, 1.0f);
static vec3_t def_rotation_value(0.0f, 0.0f, 0.0f);
static vec3_t def_model_color_value(255.0f, 255.0f, 255.0f);


evalue_def_t model_e::evd_model_path = { &object_e::evd_useable, "model_path", 0, "", ET_SKMOD, 0x0, 64, -1, offsetof(model_e, model_path), -1, -1, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_skin_path = { &model_e::evd_model_path, "skin_path", 0, "", ET_SKIN, 0x2, 64, 1, offsetof(model_e, skin_path), -1, offsetof(model_e, skin_path_count), 0, ME_STRING, 0 };
evalue_def_t model_e::evd_skin_part = { &model_e::evd_skin_path, "skin_part", 0, "", ET_STRING, 0x2, 32, 1, offsetof(model_e, skin_part), -1, offsetof(model_e, skin_part_count), 0, ME_STRING, 0 };
evalue_def_t model_e::evd_alt_skin_path = { &model_e::evd_skin_part, "alt_skin_path", 0, "", ET_SKIN, 0x2, 64, 1, offsetof(model_e, alt_skin_path), -1, offsetof(model_e, alt_skin_path_count), 0, ME_STRING, 0 };
evalue_def_t model_e::evd_alt_skin_part = { &model_e::evd_alt_skin_path, "alt_skin_part", 0, "", ET_STRING, 0x2, 32, 1, offsetof(model_e, alt_skin_part), -1, offsetof(model_e, alt_skin_part_count), 0, ME_STRING, 0 };
evalue_def_t model_e::evd_model_scale = { &model_e::evd_alt_skin_part, "model_scale", 0, &def_model_scale_value, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(model_e, model_scale), -1, -1, 0, ME_POINT, 0 };
evalue_def_t model_e::evd_model_color = { &model_e::evd_model_scale, "model_color", 0, &def_model_color_value, ET_COLOR, 0x0, 16, -1, offsetof(model_e, model_color), -1, -1, 0, ME_POINT, 0 };
evalue_def_t model_e::evd_rotation = { &model_e::evd_model_color, "rotation", 0, &def_rotation_value, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, offsetof(model_e, mass.c_rotation), -1, -1, 0, ME_POINT, 0 };
evalue_def_t model_e::evd_animation = { &model_e::evd_rotation, "animation", 0, "", ET_SKMOD, 0x2, 64, 1, offsetof(model_e, animation), -1, offsetof(model_e, animation_count), 0, ME_STRING, 0 };
evalue_def_t model_e::evd_anim_looped = { &model_e::evd_animation, "anim_looped", 0, &def_anim_looped, ET_BOOL, 0x0, 1, -1, offsetof(model_e, anim_looped), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_start_animated = { &model_e::evd_anim_looped, "start_animated", 0, &def_start_animated, ET_BOOL, 0x0, 1, -1, offsetof(model_e, start_animated), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_start_visible = { &model_e::evd_start_animated, "start_visible", 0, &def_start_visible, ET_BOOL, 0x0, 1, -1, offsetof(model_e, start_visible), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_start_hide_parts = { &model_e::evd_start_visible, "start_hide_parts", 0, &def_start_hide_parts, ET_BOOL, 0x0, 1, -1, offsetof(model_e, start_hide_parts), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_start_alt_skins = { &model_e::evd_start_hide_parts, "start_alt_skins", 0, &def_start_alt_skins, ET_BOOL, 0x0, 1, -1, offsetof(model_e, start_alt_skins), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_collision = { &model_e::evd_start_alt_skins, "collision", 0, &def_collision, ET_BOOL, 0x0, 1, -1, offsetof(model_e, collision), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_drop = { &model_e::evd_collision, "drop", 0, &def_drop, ET_BOOL, 0x0, 1, -1, offsetof(model_e, drop_), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_max_lights = { &model_e::evd_drop, "max_lights", 0, &def_max_lights, ET_INT, 0x0, sizeof(int), -1, offsetof(model_e, max_lights), -1, -1, 0, ME_INT, 0 };
evalue_def_t model_e::evd_vis_radius = { &model_e::evd_max_lights, "vis_radius", 0, &def_vis_radius, ET_REAL, 0x0, 4, -1, offsetof(model_e, vis_radius), -1, -1, 0, ME_REAL, 0 };
evalue_def_t model_e::evd_att_bone_prnt = { &model_e::evd_vis_radius, "att_bone_prnt", 0, "", ET_STRING, 0x2, 32, 1, offsetof(model_e, att_bone_prnt), -1, offsetof(model_e, att_bone_prnt_count), 0, ME_STRING, 0 };
evalue_def_t model_e::evd_att_bone_chld = { &model_e::evd_att_bone_prnt, "att_bone_chld", 0, "", ET_STRING, 0x2, 32, 1, offsetof(model_e, att_bone_chld), -1, offsetof(model_e, att_bone_chld_count), 0, ME_STRING, 0 };
evalue_def_t model_e::evd_att_model = { &model_e::evd_att_bone_chld, "att_model", 0, "", ET_SKMOD, 0x2, 64, 1, offsetof(model_e, att_model), -1, offsetof(model_e, att_model_count), 0, ME_STRING, 0 };
evalue_def_t model_e::evd_att_skin = { &model_e::evd_att_model, "att_skin", 0, "", ET_SKIN, 0x2, 64, 1, offsetof(model_e, att_skin), -1, offsetof(model_e, att_skin_count), 0, ME_STRING, 0 };
evalue_def_t model_e::evd_hide_parts = { &model_e::evd_att_skin, "hide_parts", 0, "", ET_STRING, 0x2, 64, 1, offsetof(model_e, hide_parts), -1, offsetof(model_e, hide_parts_count), 0, ME_STRING, 0 };
evalue_def_t model_e::evd_attach = { &model_e::evd_hide_parts, "attach", 0, 0, ET_STRUCT, 0x0, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"att_bone_prnt att_bone_chld att_model att_skin" };
evalue_def_t model_e::evd_skins = { &model_e::evd_attach, "skins", 0, 0, ET_STRUCT, 0x0, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"skin_path skin_part" };
evalue_def_t model_e::evd_alt_skins = { &model_e::evd_skins, "alt_skins", 0, 0, ET_STRUCT, 0x0, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"alt_skin_path alt_skin_part" };

model_e::model_e()
{
	collision = false;
	start_animated = true;
	start_visible = true;
	start_hide_parts = true;
	start_alt_skins = false;
	anim_looped = true;
	max_lights = -1;
	model_color = def_model_color_value;
	vis_radius = def_vis_radius;
	drop_ = false;
	edit_drawn = false;
	anim_data = 0;
	anim = 0;
	anim_index = 0;
	hide_parts = 0;
	hide_parts_count = 0;
	animation = 0;
	animation_count = 0;
	alt_skin_path = 0;
	alt_skin_path_count = 0;
	alt_skin_part = 0;
	alt_skin_part_count = 0;
	animate.assign(PA_input);
	animate.set_type(PT_logical);
	regp(&animate, "animate");
	visible.assign(PA_input);
	visible.set_type(PT_logical);
	regp(&visible, "visible");
	hide_parts_pin.assign(PA_input);
	hide_parts_pin.set_type(PT_logical);
	regp(&hide_parts_pin, "hide_parts");
	alt_skins.assign(PA_input);
	alt_skins.set_type(PT_logical);
	regp(&alt_skins, "alt_skins");
	scale.assign(PA_input);
	scale.set_type(PT_analog);
	regp(&scale, "scale");
	scale.value = 100;
}

model_e::~model_e()
{
}

void model_e::init()
{
	(&scale)->receive(sid, uid, 100);
	mass.physics = collision;
	if ((unsigned int)animation_count > 0) {
		anim_data = (skmod_anim_data_t **)mem_sys_alloc(animation_count * sizeof(skmod_anim_data_t *));
		for (int i = 0; i < animation_count; i++) {
			anim_data[i] = skmod_load_animation(animation + i * 64);
			if (!anim_data[i])
				error("COULD NOT LOAD ANIMATION '%s'", animation + i * 64);
		}
	}
	(&animate)->receive(sid, uid, start_animated);
	(&visible)->receive(sid, uid, start_visible);
	(&hide_parts_pin)->receive(sid, uid, start_hide_parts);
	pin_t *pin = &alt_skins;
	pin->reset();
	if (start_alt_skins)
		pin->receive(sid, uid, 1);
	actor_model_e::init();
	update_dimensions(true);
	if (drop_) {
		vec3_t from = mass.r_position;
		vec3_t to = mass.r_position;
		tmatcher_t matcher;
		to[1] -= 1000.0f;
		matcher.reset_rules(false);
		matcher.accept_superset(0x100, 0, true);
		colldesc_t *hit = phys_ray_test(server, from, to, &mass.coll_matcher, &mass.stop_matcher);
		if (hit)
			mass.r_position[1] = hit->local_pos[1] + mass.dimensions[1];
	}
	if (vis_radius >= 0.0f)
	{
		mass.bound_radius = vis_radius;
		mass.bsphere.radius = vis_radius;
	}
}

void model_e::destroy()
{
	if (anim && model_inst)
		skmod_remove_anim(model_inst, anim);
	anim = 0;
	if (anim_data) {
		for (int i = 0; i < animation_count; i++) {
			if (anim_data[i])
				skmod_unload_animation(anim_data[i]);
		}
	}
	mem_sys_free(anim_data);
	anim_data = 0;
	actor_model_e::destroy();
}

void model_e::load_model()
{
	if (anim && model_inst)
		skmod_remove_anim(model_inst, anim);
	anim = 0;
	actor_model_e::load_model();
	if (alt_skins.value) {
		for (unsigned int i = 0; i < __max((unsigned int)alt_skin_path_count, (unsigned int)skmod_get_part_count(model_inst)); i++) {
			if (alt_skin_path[__min(i, (unsigned int)alt_skin_path_count - 1) * 64]) {
				set_part_skin_by_name(alt_skin_part + __min(i, (unsigned int)alt_skin_part_count - 1) * 32,
					alt_skin_path + __min(i, (unsigned int)alt_skin_path_count - 1) * 64);
			}
		}
	}
	if (max_lights > -1 && model_inst)
		skmod_set_light_limit(model_inst, max_lights);
	if (model_inst) {
		unsigned int color = (((((0xffffff00 | (int)model_color[2]) << 8) | (int)model_color[1]) << 8) | (int)model_color[0]);
		for (unsigned int i = 0; i < (unsigned int)skmod_get_part_count(model_inst); i++)
			skmod_set_color(model_inst, i, color);
	}
}

void model_e::c_handler()
{
	actor_model_e::c_handler();
	if (alt_skins.changed && alt_skin_path_count && model_inst) {
		alt_skins.reset();
		load_model();
		load_attachments();
		animate.send(sid, uid, animate.value);
	}
	if (model_inst && anim_data) {
		if (animate.value) {
			if (!anim || skmod_anim_finished(model_inst, anim)) {
				if (anim)
					skmod_remove_anim(model_inst, anim);
				anim = 0;
				anim = skmod_add_animation(model_inst, anim_data[anim_index]);
				if (anim) {
					if (anim_looped && animation_count == 1)
						skmod_set_anim_parm(model_inst, anim, 3, loop_forever);
					else
						skmod_set_anim_parm(model_inst, anim, 3, 1.0);
				}
				if (++anim_index > animation_count - 1) {
					anim_index = 0;
					if (!anim_looped)
						(&animate)->receive(sid, uid, 0);
				}
			}
		} else if (anim && anim_looped) {
			skmod_remove_anim(model_inst, anim);
			anim = 0;
		}
	}
	if (hide_parts_pin.changed && model_inst) {
		hide_parts_pin.reset();
		for (int part = 0; part < skmod_get_part_count(model_inst); part++) {
			for (int i = 0; i < hide_parts_count; i++) {
				if (!stricmp(skmod_get_part_name(model_inst, part), hide_parts + i * 64))
					skmod_set_part_visible(model_inst, part, hide_parts_pin.value == 0);
			}
		}
	}
	if (scale.changed) {
		scale.reset();
		set_transforms_dirty();
	}
}

void model_e::edit_draw_3d(edit_draw_state_t state, const vec3_t &position, const vec3_t &a3)
{
	edit_drawn = true;
	if (!model_inst) {
		load_model();
		load_attachments();
		update_dimensions(true);
		if (max_lights > -1 && model_inst)
			skmod_set_light_limit(model_inst, max_lights);
	}
	mass.r_position = position;
	set_transforms_dirty();
	draw(get_world_pos());
}

void model_e::vf_128(char *skin, const char *model_name)
{
	strcpy(skin, model_name);
	strlwr(skin);
	char *ext = strstr(skin, ".grn");
	if (ext)
		*ext = 0;
	strcat(skin, ".shd");
}

bool model_e::edit_val_changed(const char *name, int index, const char *value, const char *old_value)
{
	const char *names[32] = { "model_path", "skin_path", "skin_part", "att_bone_prnt", "att_bone_chld", "att_model", "att_skin", "model_color", 0 };
	char skin[64];
	int i = 0;
	bool changed = false;
	if (!stricmp(name, "model_path")) {
		if (!skin_path_count) {
			vf_128(skin, value);
			set_value_size("skin_path", 1);
			set_value("skin_path", 0, skin);
			set_value_size("skin_part", 1);
			set_value("skin_part", 0, "");
		}
		changed = true;
	} else if (!stricmp(name, "att_model")) {
		if ((int)att_skin_count > index && !att_skin[index * 64]) {
			vf_128(skin, value);
			set_value("att_skin", index, skin);
		}
		changed = true;
	}
	while (edit_drawn && i >= 0 && names[i]) {
		if (!stricmp(name, names[i])) {
			load_model();
			load_attachments();
			update_dimensions(true);
			i = -2;
		}
		i++;
	}
	return changed;
}

int model_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t state, const vec3_t &view)
{
	int command_count = 0;
	int point_count = 0;
	points[point_count] = mass.c_rotation;
	ypr_2_cartes(&points[point_count], points[point_count]);
	points[point_count] *= mass.dimensions[2] * 2.0f;
	const vec3_t &pos = mass.r_position;
	points[point_count] += pos;
	points[point_count + 1] = pos;
	commands[command_count].type = DTE_LINE;
	commands[command_count].offset = point_count;
	commands[command_count].count = 2;
	commands[command_count].color = 0xff808080;
	point_count += 2;
	command_count++;
	game_module->sub_e71f0(this, vec3_t(0.0f, 0.0f, 0.0f), commands, &command_count, points, &point_count, 0xff808080);
	return command_count;
}

void model_e::update_local_transforms()
{
	actor_model_e::update_local_transforms();
	float s = scale.value * 0.01f;
	mass.axial.scale(vec3_t(s, s, s));
}

void model_e::draw(const vec3_t &camera)
{
	if (visible.value || edit_drawn) {
		actor_model_e::draw(camera);
	}
	if (model_inst) {
		skmod_set_model_enabled(model_inst, anim > 0);
	}
}

void model_e::store_user_state(void *file)
{
	int version = 1;
	actor_model_e::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &animate.value, 4);
	vfs_write(file, &visible.value, 4);
	vfs_write(file, &hide_parts_pin.value, 4);
	vfs_write(file, &alt_skins.value, 4);
	vfs_write(file, &scale.value, 4);
}

void model_e::restore_user_state(void *file)
{
	actor_model_e::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &animate.value, 4);
	vfs_read(file, &visible.value, 4);
	vfs_read(file, &hide_parts_pin.value, 4);
	vfs_read(file, &alt_skins.value, 4);
	vfs_read(file, &scale.value, 4);
	hide_parts_pin.changed = 1;
	alt_skins.changed = 1;
	scale.changed = 1;
}
