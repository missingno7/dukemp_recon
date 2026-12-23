// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_debris_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/map_settings_e.h"
#include <stddef.h>
#include <stdlib.h>

const char *classname_actor_debris = "actor_debris";

inline void str_copy(char *d, const char *s) { while ((*d++ = *s++) != 0) { } }

static const char *enum_type[] = { "Glopp Particles", (const char *)0, "Pipe Bomb Scrap", (const char *)1, "Smoke", (const char *)2, "Bullet Casing", (const char *)3, "Brick", (const char *)4, "Metal", (const char *)5, "Wood", (const char *)6, "Sparks", (const char *)7, "Generic", (const char *)8, "Cinder Block", (const char *)9, "Glass", (const char *)10, "Earth", (const char *)11, "Robot", (const char *)12, 0 };

static bool def_start_active = true;
evalue_def_t actor_debris_e::evd_start_active = { actor_model_e::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(actor_debris_e, start_active), -1, -1, 0, ME_BOOL, 0 };
static int def_type = 8;
evalue_def_t actor_debris_e::evd_type = { &actor_debris_e::evd_start_active, "type", 0, &def_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(actor_debris_e, type), -1, -1, 0, ME_INT, (void *)enum_type };
static float def_delay = 0.0f;
evalue_def_t actor_debris_e::evd_delay = { &actor_debris_e::evd_type, "delay", 0, &def_delay, ET_REAL, 0x0, 4, -1, offsetof(actor_debris_e, delay), -1, -1, 0, ME_REAL, 0 };
static int def_amount_min = 10;
evalue_def_t actor_debris_e::evd_amount_min = { &actor_debris_e::evd_delay, "amount_min", 0, &def_amount_min, ET_INT, 0x0, sizeof(int), -1, offsetof(actor_debris_e, amount_min), -1, -1, 0, ME_INT, 0 };
static int def_amount_max = 10;
evalue_def_t actor_debris_e::evd_amount_max = { &actor_debris_e::evd_amount_min, "amount_max", 0, &def_amount_max, ET_INT, 0x0, sizeof(int), -1, offsetof(actor_debris_e, amount_max), -1, -1, 0, ME_INT, 0 };
static int def_number_of_uses = 1;
evalue_def_t actor_debris_e::evd_number_of_uses = { &actor_debris_e::evd_amount_max, "number_of_uses", 0, &def_number_of_uses, ET_INT, 0x0, sizeof(int), -1, offsetof(actor_debris_e, number_of_uses), -1, -1, 0, ME_INT, 0 };
static bool def_auto_reset = false;
evalue_def_t actor_debris_e::evd_auto_reset = { &actor_debris_e::evd_number_of_uses, "auto_reset", 0, &def_auto_reset, ET_BOOL, 0x0, 1, -1, offsetof(actor_debris_e, auto_reset), -1, -1, 0, ME_BOOL, 0 };
static vec3_t def_rotation(90.0f, 0.0f, 0.0f);
evalue_def_t actor_debris_e::evd_rotation = { &actor_debris_e::evd_auto_reset, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
static float def_force_multiplier = 1.0f;
evalue_def_t actor_debris_e::evd_force_multiplier = { &actor_debris_e::evd_rotation, "force_multiplier", 0, &def_force_multiplier, ET_REAL, 0x0, 4, -1, offsetof(actor_debris_e, force_multiplier), -1, -1, 0, ME_REAL, 0 };
static float def_flare_degree = 13.0f;
evalue_def_t actor_debris_e::evd_flare_degree = { &actor_debris_e::evd_force_multiplier, "flare_degree", 0, &def_flare_degree, ET_REAL, 0x0, 4, -1, offsetof(actor_debris_e, flare_degree), -1, -1, 0, ME_REAL, 0 };
static bool def_use_gravity = true;
evalue_def_t actor_debris_e::evd_use_gravity = { &actor_debris_e::evd_flare_degree, "use_gravity", 0, &def_use_gravity, ET_BOOL, 0x0, 1, -1, offsetof(actor_debris_e, use_gravity), -1, -1, 0, ME_BOOL, 0 };

actor_debris_e::~actor_debris_e()
{
}

void actor_debris_e::destroy()
{
	actor_model_e::destroy();
	particles.release();
	if (sound) {
		snd_delete(sound);
	}
}

void actor_debris_e::init()
{
	actor_model_e::init();
	field_f98 = get_world_pos();
	mass.coll_matcher.reset_rules(false);
	mass.stop_matcher.reset_rules(false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.accept_superset(0x100, 0, true);
	particles.coll_matcher.reset_rules(false);
	particles.stop_matcher.reset_rules(false);
	particles.stop_matcher.deny_superset(2, 0x20000, false);
	particles.stop_matcher.deny_superset(0x100, 0x10000, false);
	particles.stop_matcher.deny_superset(0x100, 0x20000, false);
	particles.stop_matcher.accept_superset(0x100, 0, true);
	activate.send(sid, uid, start_active);
	float now = (float)get_time();
	field_f58 = now;
	field_f60 = delay;
	field_f64 = now;
	if (owner && (owner->type & 0x100)) {
		field_f4d = true;
	}
	if (number_of_uses <= 0) {
		field_c08 = true;
	}
	map_settings_e *settings = game_module->sub_e7020(server);
	if (settings) {
		field_f68 = settings->gravity_scale * 0.01f;
	}
	field_f7c = (int)((field_c10 - field_c0c) * 100.0f);
	sub_662c0(field_f88, field_f8c);
	switch (type) {
	case 0:
		init_glopp();
		break;
	case 1:
		init_pipe_bomb();
		break;
	case 2:
		init_smoke();
		break;
	case 3:
		init_casing();
		break;
	case 4:
		init_brick();
		break;
	case 5:
		init_metal();
		break;
	case 6:
		init_wood();
		break;
	case 7:
		init_sparks();
		break;
	case 8:
		init_generic();
		break;
	case 9:
		init_cinder_block();
		break;
	case 10:
		init_glass();
		break;
	case 11:
		init_earth();
		break;
	case 12:
		init_robot();
		break;
	}
	gravity *= field_f68;
	field_f6c *= field_f68;
	particles.gravity = gravity;
}

void actor_debris_e::init_glopp()
{
	if (use_shader_name) {
		particles.set_shader(shader_name.get_text());
	} else {
		particles.set_shader("shaders/effects/glopp_glow.shd");
	}
	particles.alloc(get_amount(100), 0);
	gravity.set(0.0f, -350.0f, 0.0f);
	field_f6c = -600.0f;
}

void actor_debris_e::init_pipe_bomb()
{
	particles.alloc(0, get_amount(100));
	set_mesh(particles.meshes[0], "models/e01/proj/debri1.shd", "models/e01/proj/glopp.grn", 1.0f);
}

void actor_debris_e::init_smoke()
{
	if (use_shader_name) {
		particles.set_shader(shader_name.get_text());
	} else {
		particles.set_shader("shaders/particles/smoke1.shd");
	}
	particles.alloc(get_amount(50), 0);
}

void actor_debris_e::init_casing()
{
	if (use_shader_name) {
		particles.set_shader(shader_name.get_text());
	} else {
		particles.set_shader("shaders/particles/bullet_casing.shd");
	}
	particles.alloc(get_amount(50), 0);
	if (field_c24) {
		particles.sounds.count = 3;
		particles.sounds.load(sound_name.get_text(), server);
	}
	gravity.set(0.0f, -700.0f, 0.0f);
	field_f6c = -1000.0f;
}

void actor_debris_e::init_brick()
{
	particles.alloc(0, get_amount(100));
	set_mesh(particles.meshes[0], "models/e01/effect/brick.shd", "models/e01/effect/brick_big.grn", 0.15f);
	set_mesh(particles.meshes[1], "models/e01/effect/brick.shd", "models/e01/effect/brick_med.grn", 0.25f);
	set_mesh(particles.meshes[2], "models/e01/effect/brick.shd", "models/e01/effect/brick_sml.grn", 0.6f);
	particles.copy_meshes();
}

void actor_debris_e::init_metal()
{
	particles.alloc(0, get_amount(100));
	set_mesh(particles.meshes[0], "models/e01/effect/metal.shd", "models/e01/effect/metal_big.grn", 0.15f);
	set_mesh(particles.meshes[1], "models/e01/effect/metal.shd", "models/e01/effect/metal_med.grn", 0.25f);
	set_mesh(particles.meshes[2], "models/e01/effect/metal.shd", "models/e01/effect/metal_sml.grn", 0.6f);
	particles.copy_meshes();
}

void actor_debris_e::init_wood()
{
	particles.alloc(0, get_amount(100));
	set_mesh(particles.meshes[0], "models/e01/effect/wood.shd", "models/e01/effect/wood_big.grn", 0.15f);
	set_mesh(particles.meshes[1], "models/e01/effect/wood.shd", "models/e01/effect/wood_med.grn", 0.25f);
	set_mesh(particles.meshes[2], "models/e01/effect/wood.shd", "models/e01/effect/wood_sml.grn", 0.6f);
	particles.copy_meshes();
}

void actor_debris_e::init_sparks()
{
	if (use_shader_name) {
		particles.set_shader(shader_name.get_text());
	} else {
		particles.set_shader("shaders/particles/spark1.shd");
	}
	particles.oriented = true;
	particles.alloc(get_amount(150), 0);
	gravity.set(0.0f, -500.0f, 0.0f);
	field_f6c = -800.0f;
}

void actor_debris_e::init_generic()
{
	particles.alloc(0, get_amount(100));
	set_mesh(particles.meshes[0], "models/e01/effect/earth.shd", "models/e01/effect/earth_big.grn", 0.8f);
	set_mesh(particles.meshes[1], "models/e01/effect/earth.shd", "models/e01/effect/earth_med.grn", 0.12f);
	set_mesh(particles.meshes[2], "models/e01/effect/earth.shd", "models/e01/effect/earth_sml.grn", 0.3f);
	set_mesh(particles.meshes[3], "models/e01/effect/metal.shd", "models/e01/effect/metal_big.grn", 0.8f);
	set_mesh(particles.meshes[4], "models/e01/effect/metal.shd", "models/e01/effect/metal_med.grn", 0.12f);
	set_mesh(particles.meshes[5], "models/e01/effect/metal.shd", "models/e01/effect/metal_sml.grn", 0.3f);
	particles.copy_meshes();
}

void actor_debris_e::init_cinder_block()
{
	particles.alloc(0, get_amount(100));
	set_mesh(particles.meshes[0], "models/e01/effect/cinder.shd", "models/e01/effect/cinder_big.grn", 0.15f);
	set_mesh(particles.meshes[1], "models/e01/effect/cinder.shd", "models/e01/effect/cinder_med.grn", 0.25f);
	set_mesh(particles.meshes[2], "models/e01/effect/cinder.shd", "models/e01/effect/cinder_sml.grn", 0.6f);
	particles.copy_meshes();
}

void actor_debris_e::init_glass()
{
	particles.alloc(0, get_amount(100));
	set_mesh(particles.meshes[0], "models/e01/effect/glass.shd", "models/e01/effect/glass_big.grn", 0.15f);
	set_mesh(particles.meshes[1], "models/e01/effect/glass.shd", "models/e01/effect/glass_med.grn", 0.25f);
	set_mesh(particles.meshes[2], "models/e01/effect/glass.shd", "models/e01/effect/glass_sml.grn", 0.6f);
	particles.copy_meshes();
}

void actor_debris_e::init_earth()
{
	particles.alloc(0, get_amount(100));
	set_mesh(particles.meshes[0], "models/e01/effect/earth.shd", "models/e01/effect/earth_big.grn", 0.15f);
	set_mesh(particles.meshes[1], "models/e01/effect/earth.shd", "models/e01/effect/earth_med.grn", 0.25f);
	set_mesh(particles.meshes[2], "models/e01/effect/earth.shd", "models/e01/effect/earth_sml.grn", 0.6f);
	particles.copy_meshes();
}

void actor_debris_e::init_robot()
{
	particles.alloc(0, get_amount(100));
	set_sound("sounds/e01/explo/metal-debris.ogg");
	particles.meshes[0].used = true;
	particles.meshes[0].item = sub_3e3e0("models/e01/effect/robot.shd", "models/e01/effect/robot_big.grn");
	if (particles.meshes[0].item) {
		particles.electric.set_model(particles.meshes[0].item);
	}
	set_mesh_range(particles.meshes[0], 0.15f);
	set_mesh(particles.meshes[1], "models/e01/effect/robot.shd", "models/e01/effect/robot_med.grn", 0.25f);
	set_mesh(particles.meshes[2], "models/e01/effect/robot.shd", "models/e01/effect/robot_sml.grn", 0.6f);
	particles.copy_meshes();
}

void actor_debris_e::sub_655b0(const char *a1)
{
	int v1 = _stricmp("glopp particles", a1);
	if (!v1) {
		type = v1;
	} else {
		if (!_stricmp("pipe bomb scrap", a1)) {
			type = 1;
		} else {
			if (!_stricmp("smoke", a1)) {
				type = 2;
			} else {
				if (!_stricmp("casing", a1)) {
					type = 3;
				} else {
					if (!_stricmp("brick", a1)) {
						type = 4;
					} else {
						if (_stricmp("metal", a1)) {
							if (_stricmp("ladder", a1)) {
								if (!_stricmp("wood", a1)) {
									type = 6;
								} else {
									if (!_stricmp("sparks", a1)) {
										type = 7;
									} else {
										if (!_stricmp("generic", a1)) {
											type = 8;
										} else {
											if (_stricmp("cinder block", a1)) {
												if (_stricmp("concrete", a1)) {
													if (!_stricmp("glass", a1)) {
														type = 10;
													} else {
														if (!_stricmp("earth", a1)) {
															type = 11;
														} else {
															if (!_stricmp("robot", a1)) {
																type = 12;
															}
														}
													}
												} else {
													type = 9;
												}
											} else {
												type = 9;
											}
										}
									}
								}
							} else {
								type = 5;
							}
						} else {
							type = 5;
						}
					}
				}
			}
		}
	}
}

void actor_debris_e::set_sound(const char *name)
{
	if (sound) {
		snd_delete(sound);
	}
	sound = snd_new(name, 1, (entity_proc_t *)-1);
}
