// Script classes the module offers: factories and their registration with the engine (0xf9510-0xfb466).
// The names of the classes are original strings; the file name and the identifiers of the functions are ours.
#include "game/game.h"
#include "game/map_resources.h"
#include "p3/p3_process.h"
#include "p3/if_ci.h"
#include "p3/if_mm.h"
#include "game/gen/game_module_t.h"
#include "game/gen/_1of10_e.h"
#include "game/gen/_1of16_e.h"
#include "game/gen/_1of4_e.h"
#include "game/gen/and_3_e.h"
#include "game/gen/and_4_e.h"
#include "game/gen/and_e.h"
#include "game/gen/breakable_e.h"
#include "game/gen/cmp_e.h"
#include "game/gen/controlled_light_e.h"
#include "game/gen/counter_e.h"
#include "game/gen/decal_e_1469e8.h"
#include "game/gen/decal_placer_e.h"
#include "game/gen/decal_pmd_e.h"
#include "game/gen/decal_scaled_e.h"
#include "game/gen/decal_wrap_e.h"
#include "game/gen/dist_fog_e.h"
#include "game/gen/flip_flop_e.h"
#include "game/gen/fog_area_e.h"
#include "game/gen/free_light_e.h"
#include "game/gen/gen_sprite_e.h"
#include "game/gen/hinged_door_e.h"
#include "game/gen/juke_box_e_178668.h"
#include "game/gen/lightning_light_e.h"
#include "game/gen/map_e.h"
#include "game/gen/mover_curve_e.h"
#include "game/gen/mover_e.h"
#include "game/gen/mover_lin_e.h"
#include "game/gen/nand_3_e.h"
#include "game/gen/nand_4_e.h"
#include "game/gen/nand_e.h"
#include "game/gen/not_e.h"
#include "game/gen/or_e.h"
#include "game/gen/particles_e.h"
#include "game/gen/pendulum_e.h"
#include "game/gen/plain_light_e.h"
#include "game/gen/plainsound_e_145d18.h"
#include "game/gen/player_start_e_147258.h"
#include "game/gen/portal_dest_e.h"
#include "game/gen/portal_e.h"
#include "game/gen/ramp_light_e.h"
#include "game/gen/random_light_e.h"
#include "game/gen/rnd_e.h"
#include "game/gen/rotor_e.h"
#include "game/gen/scale_e.h"
#include "game/gen/skylink_e.h"
#include "game/gen/slide_door_e.h"
#include "game/gen/spot_light_e.h"
#include "game/gen/sprite_e.h"
#include "game/gen/static_cam_e.h"
#include "game/gen/strobe_light_e.h"
#include "game/gen/sun_light_e.h"
#include "game/gen/target_point_e.h"
#include "game/gen/timer_e.h"
#include "game/gen/warn_light_e.h"
#include "game/gen/waves_light_e.h"
#include "game/gen/xor_e.h"

typedef entity_base_t *(*entity_factory_t)(const char *);
P3_IF(void, script_register, (const char *, const char *, int, int, entity_base_t *(*)(const char *, entity_factory_t), void (*)(entity_base_t *), entity_factory_t));

static const char *particles_script_name = "particles";

static void (*process_lock_hook)();
static void (*process_unlock_hook)();

void unload_assets()
{
	mm_mem_free_unreferenced_ops(&lightmap_ops);
	mm_remove_unreferenced_ops(&lightmap_ops);
	mm_mem_free_unreferenced_ops(&lightmap_child_ops);
	mm_remove_unreferenced_ops(&lightmap_child_ops);
	mm_mem_free_unreferenced_ops(&mesh_table_ops);
	mm_remove_unreferenced_ops(&mesh_table_ops);
	mm_mem_free_unreferenced_ops(&texture_table_ops);
	mm_remove_unreferenced_ops(&texture_table_ops);
	mm_mem_free_unreferenced_ops(&visible_tree_ops);
	mm_remove_unreferenced_ops(&visible_tree_ops);
	mm_mem_free_unreferenced_ops(&box_tree_ops);
	mm_remove_unreferenced_ops(&box_tree_ops);
}

void process_lock()
{
	process_lock_hook();
}

void process_unlock()
{
	process_unlock_hook();
}

void set_process_lock(void (*lock)(), void (*unlock)())
{
	process_lock_hook = lock;
	process_unlock_hook = unlock;
}

static void delete_asset_entity(entity_base_t *e)
{
	if (e)
		delete e;
	process_unlock();
}

static entity_base_t *create_asset_entity(const char *name, entity_factory_t factory);

static entity_base_t *new_asset_mover_lin_e(const char *)
{
	return new mover_lin_e;
}

static entity_base_t *new_asset_mover_curve_e(const char *)
{
	return new mover_curve_e;
}

static entity_base_t *new_asset_map_e(const char *)
{
	return new map_e;
}

static entity_base_t *new_asset_mover_e(const char *)
{
	return new mover_e;
}

static entity_base_t *new_asset_rotor_e(const char *)
{
	return new rotor_e;
}

static entity_base_t *new_asset_breakable_e(const char *)
{
	return new breakable_e;
}

static entity_base_t *new_asset_particles_e(const char *)
{
	return new particles_e;
}

static entity_base_t *new_asset_player_start_e_147258(const char *)
{
	return new player_start_e_147258;
}

static entity_base_t *new_asset_target_point_e(const char *)
{
	return new target_point_e;
}

static entity_base_t *new_asset_timer_e(const char *)
{
	return new timer_e;
}

static entity_base_t *new_asset_and_e(const char *)
{
	return new and_e;
}

static entity_base_t *new_asset_or_e(const char *)
{
	return new or_e;
}

static entity_base_t *new_asset_and_3_e(const char *)
{
	return new and_3_e;
}

static entity_base_t *new_asset_and_4_e(const char *)
{
	return new and_4_e;
}

static entity_base_t *new_asset_nand_e(const char *)
{
	return new nand_e;
}

static entity_base_t *new_asset_nand_3_e(const char *)
{
	return new nand_3_e;
}

static entity_base_t *new_asset_nand_4_e(const char *)
{
	return new nand_4_e;
}

static entity_base_t *new_asset_xor_e(const char *)
{
	return new xor_e;
}

static entity_base_t *new_asset_rnd_e(const char *)
{
	return new rnd_e;
}

static entity_base_t *new_asset_scale_e(const char *)
{
	return new scale_e;
}

static entity_base_t *new_asset__1of4_e(const char *)
{
	return new _1of4_e;
}

static entity_base_t *new_asset__1of10_e(const char *)
{
	return new _1of10_e;
}

static entity_base_t *new_asset__1of16_e(const char *)
{
	return new _1of16_e;
}

static entity_base_t *new_asset_counter_e(const char *)
{
	return new counter_e;
}

static entity_base_t *new_asset_not_e(const char *)
{
	return new not_e;
}

static entity_base_t *new_asset_cmp_e(const char *)
{
	return new cmp_e;
}

static entity_base_t *new_asset_flip_flop_e(const char *)
{
	return new flip_flop_e;
}

static entity_base_t *new_asset_plainsound_e_145d18(const char *)
{
	return new plainsound_e_145d18;
}

static entity_base_t *new_asset_juke_box_e_178668(const char *)
{
	return new juke_box_e_178668;
}

static entity_base_t *new_asset_plain_light_e(const char *)
{
	return new plain_light_e;
}

static entity_base_t *new_asset_random_light_e(const char *)
{
	return new random_light_e;
}

static entity_base_t *new_asset_sun_light_e(const char *)
{
	return new sun_light_e;
}

static entity_base_t *new_asset_strobe_light_e(const char *)
{
	return new strobe_light_e;
}

static entity_base_t *new_asset_ramp_light_e(const char *)
{
	return new ramp_light_e;
}

static entity_base_t *new_asset_controlled_light_e(const char *)
{
	return new controlled_light_e;
}

static entity_base_t *new_asset_lightning_light_e(const char *)
{
	return new lightning_light_e;
}

static entity_base_t *new_asset_warn_light_e(const char *)
{
	return new warn_light_e;
}

static entity_base_t *new_asset_free_light_e(const char *)
{
	return new free_light_e;
}

static entity_base_t *new_asset_spot_light_e(const char *)
{
	return new spot_light_e;
}

static entity_base_t *new_asset_waves_light_e(const char *)
{
	return new waves_light_e;
}

static entity_base_t *new_asset_gen_sprite_e(const char *)
{
	return new gen_sprite_e;
}

static entity_base_t *new_asset_sprite_e(const char *)
{
	return new sprite_e;
}

static entity_base_t *new_asset_decal_placer_e(const char *)
{
	return new decal_placer_e;
}

static entity_base_t *new_asset_decal_e_1469e8(const char *)
{
	return new decal_e_1469e8;
}

static entity_base_t *new_asset_decal_scaled_e(const char *)
{
	return new decal_scaled_e;
}

static entity_base_t *new_asset_decal_wrap_e(const char *)
{
	return new decal_wrap_e;
}

static entity_base_t *new_asset_decal_pmd_e(const char *)
{
	return new decal_pmd_e;
}

static entity_base_t *new_asset_pendulum_e(const char *)
{
	return new pendulum_e;
}

static entity_base_t *new_asset_slide_door_e(const char *)
{
	return new slide_door_e;
}

static entity_base_t *new_asset_hinged_door_e(const char *)
{
	return new hinged_door_e;
}

static entity_base_t *new_asset_dist_fog_e(const char *)
{
	return new dist_fog_e;
}

static entity_base_t *new_asset_fog_area_e(const char *)
{
	return new fog_area_e;
}

static entity_base_t *new_asset_portal_e(const char *)
{
	return new portal_e;
}

static entity_base_t *new_asset_portal_dest_e(const char *)
{
	return new portal_dest_e;
}

static entity_base_t *new_asset_skylink_e(const char *)
{
	return new skylink_e;
}

static entity_base_t *new_asset_static_cam_e(const char *)
{
	return new static_cam_e;
}

void register_assets()
{
	init_lightmap_ops();
	ci_makeup_ops(&lightmap_ops);
	ci_makeup_ops(&lightmap_child_ops);
	ci_makeup_ops(&mesh_table_ops);
	ci_makeup_ops(&visible_tree_ops);
	ci_makeup_ops(&box_tree_ops);
	ci_makeup_ops(&texture_table_ops);
	script_register("mover_lin", "movers", 0, 1, create_asset_entity, delete_asset_entity, new_asset_mover_lin_e);
	script_register("mover_curve", "movers", 0, 1, create_asset_entity, delete_asset_entity, new_asset_mover_curve_e);
	script_register("map", "world", 0, 0, create_asset_entity, delete_asset_entity, new_asset_map_e);
	script_register("mover", "world", 0, 1, create_asset_entity, delete_asset_entity, new_asset_mover_e);
	script_register("rotor", "world", 0, 1, create_asset_entity, delete_asset_entity, new_asset_rotor_e);
	script_register("breakable", "world", 0, 1, create_asset_entity, delete_asset_entity, new_asset_breakable_e);
	script_register("player_start", "spawnpoint.startpos", 0, 1, create_asset_entity, delete_asset_entity, new_asset_player_start_e_147258);
	script_register("target_point", "spawnpoint", 0, 1, create_asset_entity, delete_asset_entity, new_asset_target_point_e);
	script_register("timer", "logic", 0, 1, create_asset_entity, delete_asset_entity, new_asset_timer_e);
	script_register("or", "logic", 0, 1, create_asset_entity, delete_asset_entity, new_asset_or_e);
	script_register("and", "logic", 0, 1, create_asset_entity, delete_asset_entity, new_asset_and_e);
	script_register("and_3", "logic", 0, 1, create_asset_entity, delete_asset_entity, new_asset_and_3_e);
	script_register("and_4", "logic", 0, 1, create_asset_entity, delete_asset_entity, new_asset_and_4_e);
	script_register("nand", "logic", 0, 1, create_asset_entity, delete_asset_entity, new_asset_nand_e);
	script_register("nand_3", "logic", 0, 1, create_asset_entity, delete_asset_entity, new_asset_nand_3_e);
	script_register("nand_4", "logic", 0, 1, create_asset_entity, delete_asset_entity, new_asset_nand_4_e);
	script_register("xor", "logic", 0, 1, create_asset_entity, delete_asset_entity, new_asset_xor_e);
	script_register("rnd", "logic", 0, 1, create_asset_entity, delete_asset_entity, new_asset_rnd_e);
	script_register("scale", "logic", 0, 1, create_asset_entity, delete_asset_entity, new_asset_scale_e);
	script_register("1of4", "logic", 0, 1, create_asset_entity, delete_asset_entity, new_asset__1of4_e);
	script_register("1of10", "logic", 0, 1, create_asset_entity, delete_asset_entity, new_asset__1of10_e);
	script_register("1of16", "logic", 0, 1, create_asset_entity, delete_asset_entity, new_asset__1of16_e);
	script_register("counter", "logic", 0, 1, create_asset_entity, delete_asset_entity, new_asset_counter_e);
	script_register("not", "logic", 0, 1, create_asset_entity, delete_asset_entity, new_asset_not_e);
	script_register("cmp", "logic", 0, 1, create_asset_entity, delete_asset_entity, new_asset_cmp_e);
	script_register("flip-flop", "logic", 0, 1, create_asset_entity, delete_asset_entity, new_asset_flip_flop_e);
	script_register("plainsound", "sound", 0, 1, create_asset_entity, delete_asset_entity, new_asset_plainsound_e_145d18);
	script_register("juke_box", "sound", 0, 1, create_asset_entity, delete_asset_entity, new_asset_juke_box_e_178668);
	script_register("plain_light", "light", 0, 1, create_asset_entity, delete_asset_entity, new_asset_plain_light_e);
	script_register("random_light", "light", 0, 1, create_asset_entity, delete_asset_entity, new_asset_random_light_e);
	script_register("sun_light", "light", 0, 1, create_asset_entity, delete_asset_entity, new_asset_sun_light_e);
	script_register("strobe_light", "light", 0, 1, create_asset_entity, delete_asset_entity, new_asset_strobe_light_e);
	script_register("ramp_light", "light", 0, 1, create_asset_entity, delete_asset_entity, new_asset_ramp_light_e);
	script_register("controlled_light", "light", 0, 1, create_asset_entity, delete_asset_entity, new_asset_controlled_light_e);
	script_register("lightning_light", "light", 0, 1, create_asset_entity, delete_asset_entity, new_asset_lightning_light_e);
	script_register("warn_light", "light", 0, 1, create_asset_entity, delete_asset_entity, new_asset_warn_light_e);
	script_register("free_light", "light", 0, 1, create_asset_entity, delete_asset_entity, new_asset_free_light_e);
	script_register("spot_light", "light", 0, 0, create_asset_entity, delete_asset_entity, new_asset_spot_light_e);
	script_register("waves_light", "light", 0, 1, create_asset_entity, delete_asset_entity, new_asset_waves_light_e);
	script_register(particles_script_name, "object", 0, 1, create_asset_entity, delete_asset_entity, new_asset_particles_e);
	script_register("gen_sprite", "object", 0, 1, create_asset_entity, delete_asset_entity, new_asset_gen_sprite_e);
	script_register("sprite", "object", 0, 1, create_asset_entity, delete_asset_entity, new_asset_sprite_e);
	script_register("static_cam", "camera", 0, 1, create_asset_entity, delete_asset_entity, new_asset_static_cam_e);
	script_register("decal_placer", "decals", 0, 1, create_asset_entity, delete_asset_entity, new_asset_decal_placer_e);
	script_register("decal", "decals", 0, 0, create_asset_entity, delete_asset_entity, new_asset_decal_e_1469e8);
	script_register("decal_scaled", "decals", 0, 0, create_asset_entity, delete_asset_entity, new_asset_decal_scaled_e);
	script_register("decal_wrap", "decals", 0, 0, create_asset_entity, delete_asset_entity, new_asset_decal_wrap_e);
	script_register("decal_pmd", "decals", 0, 0, create_asset_entity, delete_asset_entity, new_asset_decal_pmd_e);
	script_register("pendulum", "world", 0, 1, create_asset_entity, delete_asset_entity, new_asset_pendulum_e);
	script_register("slide_door", "world", 0, 1, create_asset_entity, delete_asset_entity, new_asset_slide_door_e);
	script_register("hinged_door", "world", 0, 1, create_asset_entity, delete_asset_entity, new_asset_hinged_door_e);
	script_register("dist_fog", "areas", 0, 1, create_asset_entity, delete_asset_entity, new_asset_dist_fog_e);
	script_register("fog_area", "areas", 0, 1, create_asset_entity, delete_asset_entity, new_asset_fog_area_e);
	script_register("portal_dest", "portals", 0, 1, create_asset_entity, delete_asset_entity, new_asset_portal_dest_e);
	script_register("portal", "portals", 0, 1, create_asset_entity, delete_asset_entity, new_asset_portal_e);
	script_register("skylink", "portals", 0, 1, create_asset_entity, delete_asset_entity, new_asset_skylink_e);
}

static entity_base_t *create_asset_entity(const char *name, entity_factory_t factory)
{
	entity_base_t *e = factory(name);
	if (!e)
		error("%s: entity %s not found", "<p3core>", name);
	else
		process_lock();
	return e;
}
