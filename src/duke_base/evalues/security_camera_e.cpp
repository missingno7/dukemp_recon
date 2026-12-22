// Property records of security_camera_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class security_camera_e : public object_e { public: static evalue_def_t evd_rotation, evd_time_out, evd_start_active, evd_no_control, evd_manual_release, evd_overlay, evd_overlay_any_key, evd_overlay_script, evd_follow, evd_follow_offset; };

static bool def_manual_release = true;
static const char *def_overlay_script = "ui/scripts/scr_securitycam.sc";
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static vec3_t def_follow_offset(0.0f, 0.0f, 0.0f);
static float def_time_out = 0.0f;
static bool def_no_control = false;
static bool def_overlay = false;
static bool def_overlay_any_key = false;
static bool def_start_active = false;

evalue_def_t security_camera_e::evd_rotation = { object_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t security_camera_e::evd_time_out = { &security_camera_e::evd_rotation, "time_out", 0, &def_time_out, ET_REAL, 0x0, 4, -1, 0xb34, -1, -1, 0, ME_REAL, 0 };
evalue_def_t security_camera_e::evd_start_active = { &security_camera_e::evd_time_out, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, 0xb3a, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t security_camera_e::evd_no_control = { &security_camera_e::evd_start_active, "no_control", 0, &def_no_control, ET_BOOL, 0x0, 1, -1, 0xb38, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t security_camera_e::evd_manual_release = { &security_camera_e::evd_no_control, "manual_release", 0, &def_manual_release, ET_BOOL, 0x0, 1, -1, 0xb39, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t security_camera_e::evd_overlay = { &security_camera_e::evd_manual_release, "overlay", 0, &def_overlay, ET_BOOL, 0x0, 1, -1, 0xb4c, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t security_camera_e::evd_overlay_any_key = { &security_camera_e::evd_overlay, "overlay_any_key", 0, &def_overlay_any_key, ET_BOOL, 0x0, 1, -1, 0xb4d, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t security_camera_e::evd_overlay_script = { &security_camera_e::evd_overlay_any_key, "overlay_script", 0, def_overlay_script, ET_STRING, 0x0, 4, -1, 0xb50, -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t security_camera_e::evd_follow = { &security_camera_e::evd_overlay_script, "follow", 0, "", ET_STRING, 0x0, 4, -1, 0xb3c, -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t security_camera_e::evd_follow_offset = { &security_camera_e::evd_follow, "follow_offset", 0, &def_follow_offset, ET_POINT, 0x0, sizeof(vec3_t), -1, 0xb40, -1, -1, 0, ME_POINT, 0 };
