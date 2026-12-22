// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_1284e8.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"

extern const char *classname_monst_gatoroid1;
extern const char *classname_monst_gatoroid3;
extern const char *classname_monst_gatoroidB;

class_1284e8::~class_1284e8()
{
}

void class_1284e8::init()
{
	class_12b838::init();
	field_ee8 = 0;
	field_eec = 0;
	field_ef0 = 0;
	field_ee0 &= ~0xe3;
	flags.punch_flash = true;
	field_f2c = snd_new("sounds/e02/monst/gatoroid_fire.ogg", 1, server);
	if (field_f2c)
		snd_distances(field_f2c, 1000.0f, 3000.0f);
	field_f34 = snd_new("sounds/e02/monst/gatoroid_kick_prep.ogg", 1, server);
	if (field_f34)
		snd_distances(field_f2c, 1000.0f, 3000.0f);
	field_f38 = snd_new("sounds/e02/monst/gatoroid_kick.ogg", 1, server);
	if (field_f38)
		snd_distances(field_f2c, 1000.0f, 3000.0f);
	sounds.voice[MSND_PAIN].set("sounds/e02/monst/gatoroid_pain.ogg", server);
	sounds.voice[MSND_PAIN].priority = 1;
	sounds.voice[MSND_PAIN].interval = 1.0f;
	sounds.voice[MSND_IDLE].set("sounds/e02/monst/gatoroid_idle.ogg", server);
	sounds.voice[MSND_IDLE].set_delay(6.0f, 14.0f);
	sounds.voice[MSND_DEATH].set("sounds/e02/monst/gatoroid_death.ogg", server);
	sounds.voice[MSND_DEATH].priority = 2;
	sounds.voice[MSND_NOTICE].set("sounds/e02/monst/gatoroid_notice.ogg", server);
	sounds.voice[MSND_NOTICE].priority = 10000;
	sounds.voice[MSND_NOTICE].interval = 1.0f;

	if (model_inst && attachment_count > 0) {
		skmod_set_part_visible_by_name(attachments[0], "hat", false);
		skmod_set_part_visible_by_name(attachments[0], "cuffs", false);
		skmod_set_part_visible_by_name(attachments[0], "loincloth", false);
		skmod_set_part_visible_by_name(attachments[0], "sword", false);
		skmod_set_part_visible_by_name(attachments[0], "armor", false);
		if (get_classname() != classname_monst_gatoroid1) {
			skmod_set_part_visible_by_name(attachments[0], "hat", true);
			if (get_classname() == classname_monst_gatoroid3 || get_classname() == classname_monst_gatoroidB) {
				skmod_set_part_visible_by_name(attachments[0], "sword", true);
				skmod_set_part_visible_by_name(attachments[0], "armor", true);
			}
		}
	}

	// muzzle flash: a quad of two triangles
	field_f3c = mm_precache("shaders/effects/pigcop_weapon_flash.shd");
	flash_uv[0].set(0.0f, 0.0f);
	flash_uv[1].set(1.0f, 0.0f);
	flash_uv[2].set(0.0f, 1.0f);
	flash_uv[3].set(1.0f, 0.0f);
	flash_uv[4].set(1.0f, 1.0f);
	flash_uv[5].set(0.0f, 1.0f);
	flash_colors[0] = 0xffffffff;
	flash_colors[1] = 0xffffffff;
	flash_colors[2] = 0xffffffff;
	flash_colors[3] = 0xffffffff;
	flash_colors[4] = 0xffffffff;
	flash_colors[5] = 0xffffffff;
	flash_vertices[0].set(0.0f, 7.0f, -7.0f);
	flash_vertices[1].set(0.0f, 7.0f, 7.0f);
	flash_vertices[2].set(0.0f, -7.0f, -7.0f);
	flash_vertices[3].set(0.0f, 7.0f, 7.0f);
	flash_vertices[4].set(0.0f, -7.0f, 7.0f);
	flash_vertices[5].set(0.0f, -7.0f, -7.0f);

	field_fdc.set(10.0f, 13.48f, 40.0f);
	field_fdc *= scale;
	field_fe8.set(-13.0f, 13.48f, 18.0f);
	field_fe8 *= scale;
	field_ee0 |= 8;
	field_efc = 0;
	field_f00 = 0;
}

void class_1284e8::destroy()
{
	if (field_f2c) {
		snd_delete(field_f2c);
		field_f2c = 0;
	}
	if (field_f34) {
		snd_delete(field_f34);
		field_f34 = 0;
	}
	if (field_f38) {
		snd_delete(field_f38);
		field_f38 = 0;
	}
	if (field_f3c) {
		ci_dec_refs(field_f3c);
	}
	field_f3c = 0;
	class_12b838::destroy();
}

void class_1284e8::vf_166()
{
	class_12b838::vf_166();
}

void class_1284e8::vf_192(bool a1, bool a2, int a3, int a4)
{
	class_12b838::vf_192(a1, a2, a3, a4);
	if (field_f2c) {
		if (snd_playing(field_f2c)) {
			snd_stop(field_f2c);
		}
	}
}

void class_1284e8::vf_191(int a1, float a2, const vec3_t &a3, int a4, entity_t *a5)
{
	if (a2 != 0.0f && anim >= 42 && anim <= 44) {
		flags.punch_flash = false;
		punch_flash_time = 1.0f;
		mass.position_velocity[0] = 0.0f;
		mass.position_velocity[1] = 0.0f;
		mass.position_velocity[2] = 0.0f;
	}
	class_12b838::vf_191(a1, a2, a3, a4, a5);
}

void class_1284e8::restore_user_state(void *a1)
{
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &field_ee0, 4);
	vfs_read(a1, &field_ee4, 4);
	vfs_read(a1, &field_ee8, 4);
	vfs_read(a1, &field_ef4, 4);
	vfs_read(a1, &field_eec, 4);
	vfs_read(a1, &field_ef0, 4);
	vfs_read(a1, &field_ef8, 4);
	vfs_read(a1, &field_efc, 4);
	vfs_read(a1, &field_f04, 12);
	class_12b838::restore_user_state(a1);
}

void class_1284e8::draw(const vec3_t &a1)
{
	class_12b838::draw(a1);
	if (field_fd0 == true && !flags.dead) {
		sub_1e5e0();
	}
}
