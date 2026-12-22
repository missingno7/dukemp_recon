// Property records of game_track_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class class_138490 { public: static evalue_def_t evd_camera_trans; static evalue_def_t *last_evalue_def() { return &evd_camera_trans; } };
class game_track_e : public class_138490 { public: static evalue_def_t evd_route_point, evd_route_dir, evd_camera_offset, evd_no_offset, evd_add_offset, evd_sync_cameras, evd_looped, evd_track; };

static const char *enum_sync_cameras[] = { "Don't Edit Sync", (const char *)0, "Literal Offset", (const char *)1, "Length Scale", (const char *)2, 0 };
static vec3_t def_camera_offset(300.0f, 0.0f, 0.0f);
static vec3_t def_route_dir(0.0f, 0.0f, 0.0f);
static vec3_t def_route_point(0.0f, 0.0f, 0.0f);
static vec3_t def_add_offset(0.0f, 0.0f, 0.0f);
static bool def_no_offset = false;
static int def_sync_cameras = 0;
static bool def_looped = false;

evalue_def_t game_track_e::evd_route_point = { class_138490::last_evalue_def(), "route_point", 0, &def_route_point, ET_POINT, 0x382, sizeof(vec3_t), 8, 0xaf8, -1, 0xafc, 0, ME_POINT, 0 };
evalue_def_t game_track_e::evd_route_dir = { &game_track_e::evd_route_point, "route_dir", 0, &def_route_dir, ET_POINT, 0x122, sizeof(vec3_t), 8, 0xb00, -1, 0xb04, 0, ME_POINT, 0 };
evalue_def_t game_track_e::evd_camera_offset = { &game_track_e::evd_route_dir, "camera_offset", 0, &def_camera_offset, ET_POINT, 0x122, sizeof(vec3_t), 8, 0xb08, -1, 0xb0c, 0, ME_POINT, 0 };
evalue_def_t game_track_e::evd_no_offset = { &game_track_e::evd_camera_offset, "no_offset", 0, &def_no_offset, ET_BOOL, 0x2, 1, 8, 0xb10, -1, 0xb14, 0, ME_BOOL, 0 };
evalue_def_t game_track_e::evd_add_offset = { &game_track_e::evd_no_offset, "add_offset", 0, &def_add_offset, ET_POINT, 0x2, sizeof(vec3_t), 8, 0xb18, -1, 0xb1c, 0, ME_POINT, 0 };
evalue_def_t game_track_e::evd_sync_cameras = { &game_track_e::evd_add_offset, "sync_cameras", 0, &def_sync_cameras, ET_ENUM, 0x0, sizeof(int), -1, 0xb20, -1, -1, 0, ME_INT, (void *)enum_sync_cameras };
evalue_def_t game_track_e::evd_looped = { &game_track_e::evd_sync_cameras, "looped", 0, &def_looped, ET_BOOL, 0x0, 1, -1, 0xb24, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t game_track_e::evd_track = { &game_track_e::evd_looped, "track", 0, 0, ET_STRUCT, 0x100, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"route_point route_dir camera_offset no_offset add_offset" };
