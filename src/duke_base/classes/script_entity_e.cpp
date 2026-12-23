// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/script_entity_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_script_entity = "script_entity";

static const int def_target_point = 0;
static const float def_target_time = 0.0f;
static const int def_target_type = 0;
static const int def_anim_loop = -1;
static const int def_wait_type = 0;
static const float def_wait_value = 0.0f;
static const float def_run_for = 0.0f;
static const int def_trigger_value = 0;
static const float def_trigger_delay = 0.0f;
static const bool def_skipable = false;
static const char *enum_target_type[] = { "NONE", (const char *)0, "POINT", (const char *)1, "TRACK", (const char *)2, 0 };
static const char *enum_wait_type[] = { "NONE", (const char *)0, "TIME", (const char *)1, "COMMAND", (const char *)2, "PIN", (const char *)3, 0 };
static vec3_t def_target_orient(0.0f, 0.0f, 0.0f);
static vec3_t def_pointlist(0.0f, 0.0f, 0.0f);
static bool def_letterbox = false;
static bool def_start_active = false;
static bool def_always_play = false;
static bool def_ground = false;

evalue_def_t script_entity_e::evd_letterbox = { &object_e::evd_useable, "letterbox", 0, &def_letterbox, ET_BOOL, 0x0, 1, -1, offsetof(script_entity_e, letterbox), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t script_entity_e::evd_start_active = { &script_entity_e::evd_letterbox, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(script_entity_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t script_entity_e::evd_skipable = { &script_entity_e::evd_start_active, "skipable", 0, &def_skipable, ET_BOOL, 0x0, 1, -1, offsetof(script_entity_e, skipable), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t script_entity_e::evd_always_play = { &script_entity_e::evd_skipable, "always_play", 0, &def_always_play, ET_BOOL, 0x0, 1, -1, offsetof(script_entity_e, always_play), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t script_entity_e::evd_pointlist = { &script_entity_e::evd_always_play, "pointlist", 0, &def_pointlist, ET_POINT, 0x282, sizeof(vec3_t), 8, 0xa18, -1, 0xa1c, 0, ME_POINT, 0 };
evalue_def_t script_entity_e::evd_entity_name = { &script_entity_e::evd_pointlist, "entity_name", 0, "", ET_STRING, 0x102, 4, 8, 0xa20, -1, 0xa28, 0, ME_DSTRING, 0 };
evalue_def_t script_entity_e::evd_target_type = { &script_entity_e::evd_entity_name, "target_type", 0, &def_target_type, ET_ENUM, 0x102, sizeof(int), 8, 0xa2c, -1, 0xa30, 0, ME_INT, (void *)enum_target_type };
evalue_def_t script_entity_e::evd_target_track = { &script_entity_e::evd_target_type, "target_track", 0, "", ET_STRING, 0x102, 4, 8, 0xa34, -1, 0xa3c, 0, ME_DSTRING, 0 };
evalue_def_t script_entity_e::evd_target_point = { &script_entity_e::evd_target_track, "target_point", 0, &def_target_point, ET_INT, 0x102, sizeof(int), 8, 0xa40, -1, 0xa44, 0, ME_INT, 0 };
evalue_def_t script_entity_e::evd_target_orient = { &script_entity_e::evd_target_point, "target_orient", 0, &def_target_orient, ET_ANGLEPOINT, 0x142, sizeof(vec3_t), 8, 0xa48, -1, 0xa4c, 0, ME_POINT, 0 };
evalue_def_t script_entity_e::evd_target_time = { &script_entity_e::evd_target_orient, "target_time", 0, &def_target_time, ET_REAL, 0x102, 4, 8, 0xa50, -1, 0xa54, 0, ME_REAL, 0 };
evalue_def_t script_entity_e::evd_animation = { &script_entity_e::evd_target_time, "animation", 0, "", ET_FILE, 0x102, 64, 8, 0xa60, -1, 0xa68, 0, ME_STRING, (void *)".grn|/models/" };
evalue_def_t script_entity_e::evd_ground = { &script_entity_e::evd_animation, "ground", 0, &def_ground, ET_BOOL, 0x102, 1, 8, 0xa58, -1, 0xa5c, 0, ME_BOOL, 0 };
evalue_def_t script_entity_e::evd_anim_loop = { &script_entity_e::evd_ground, "anim_loop", 0, &def_anim_loop, ET_INT, 0x102, sizeof(int), 8, 0xa6c, -1, 0xa70, 0, ME_INT, 0 };
evalue_def_t script_entity_e::evd_wait_type = { &script_entity_e::evd_anim_loop, "wait_type", 0, &def_wait_type, ET_ENUM, 0x102, sizeof(int), 8, 0xa74, -1, 0xa78, 0, ME_INT, (void *)enum_wait_type };
evalue_def_t script_entity_e::evd_wait_value = { &script_entity_e::evd_wait_type, "wait_value", 0, &def_wait_value, ET_REAL, 0x102, 4, 8, 0xa7c, -1, 0xa80, 0, ME_REAL, 0 };
evalue_def_t script_entity_e::evd_run_for = { &script_entity_e::evd_wait_value, "run_for", 0, &def_run_for, ET_REAL, 0x102, 4, 8, 0xa84, -1, 0xa88, 0, ME_REAL, 0 };
evalue_def_t script_entity_e::evd_trigger_value = { &script_entity_e::evd_run_for, "trigger_value", 0, &def_trigger_value, ET_INT, 0x102, sizeof(int), 8, 0xa8c, -1, 0xa90, 0, ME_INT, 0 };
evalue_def_t script_entity_e::evd_trigger_delay = { &script_entity_e::evd_trigger_value, "trigger_delay", 0, &def_trigger_delay, ET_REAL, 0x102, 4, 8, 0xa94, -1, 0xa98, 0, ME_REAL, 0 };
evalue_def_t script_entity_e::evd_commandlist = { &script_entity_e::evd_trigger_delay, "commandlist", 0, 0, ET_STRUCT, 0x100, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"entity_name target_type target_track target_point target_orient target_time ground animation anim_loop wait_type wait_value run_for trigger_value trigger_delay" };

int script_entity_e::edit_draw(edit_draw_command_t *a1, vec3_t *a2, edit_draw_state_t a3, const vec3_t &a4)
{
	return entity_base_t::edit_draw(a1, a2, a3, a4);
}

void script_entity_e::store_user_state(void *a1)
{
	int v1 = 1;
	entity_t::store_user_state(a1);
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &field_ac8, 1);
}

void script_entity_e::restore_user_state(void *a1)
{
	entity_t::restore_user_state(a1);
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &field_ac8, 1);
}

void script_entity_e::sub_b40f0()
{
	field_a9f = field_ac8 = true;
	handler();
}
