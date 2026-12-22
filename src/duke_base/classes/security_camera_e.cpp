// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/security_camera_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_security_camera = "security_camera";

static bool def_manual_release = true;
static const char *def_overlay_script = "ui/scripts/scr_securitycam.sc";
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static vec3_t def_follow_offset(0.0f, 0.0f, 0.0f);
static float def_time_out = 0.0f;
static bool def_no_control = false;
static bool def_overlay = false;
static bool def_overlay_any_key = false;
static bool def_start_active = false;

evalue_def_t security_camera_e::evd_rotation = { &object_e::evd_useable, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t security_camera_e::evd_time_out = { &security_camera_e::evd_rotation, "time_out", 0, &def_time_out, ET_REAL, 0x0, 4, -1, offsetof(security_camera_e, time_out), -1, -1, 0, ME_REAL, 0 };
evalue_def_t security_camera_e::evd_start_active = { &security_camera_e::evd_time_out, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(security_camera_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t security_camera_e::evd_no_control = { &security_camera_e::evd_start_active, "no_control", 0, &def_no_control, ET_BOOL, 0x0, 1, -1, offsetof(security_camera_e, no_control), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t security_camera_e::evd_manual_release = { &security_camera_e::evd_no_control, "manual_release", 0, &def_manual_release, ET_BOOL, 0x0, 1, -1, offsetof(security_camera_e, manual_release), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t security_camera_e::evd_overlay = { &security_camera_e::evd_manual_release, "overlay", 0, &def_overlay, ET_BOOL, 0x0, 1, -1, offsetof(security_camera_e, overlay), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t security_camera_e::evd_overlay_any_key = { &security_camera_e::evd_overlay, "overlay_any_key", 0, &def_overlay_any_key, ET_BOOL, 0x0, 1, -1, offsetof(security_camera_e, overlay_any_key), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t security_camera_e::evd_overlay_script = { &security_camera_e::evd_overlay_any_key, "overlay_script", 0, def_overlay_script, ET_STRING, 0x0, 4, -1, offsetof(security_camera_e, overlay_script), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t security_camera_e::evd_follow = { &security_camera_e::evd_overlay_script, "follow", 0, "", ET_STRING, 0x0, 4, -1, offsetof(security_camera_e, follow), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t security_camera_e::evd_follow_offset = { &security_camera_e::evd_follow, "follow_offset", 0, &def_follow_offset, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(security_camera_e, follow_offset), -1, -1, 0, ME_POINT, 0 };

security_camera_e::~security_camera_e()
{
}

void security_camera_e::destroy()
{
	if (overlay) {
		sub_736c0(0, 0);
	}
	class_137000::destroy();
}

void security_camera_e::store_user_state(void *a1)
{
	int v1 = 1;
	entity_t::store_user_state(a1);
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &active.value, 4);
}

void security_camera_e::restore_user_state(void *a1)
{
	unsigned long v2 = active.value;
	entity_t::restore_user_state(a1);
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &active.value, 4);
	if (active.value != v2) {
		active.changed = 1;
	}
}
