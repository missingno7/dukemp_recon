// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_debris_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_actor_debris = "actor_debris";

static bool def_start_active = true;
static const char *enum_type[] = { "Glopp Particles", (const char *)0, "Pipe Bomb Scrap", (const char *)1, "Smoke", (const char *)2, "Bullet Casing", (const char *)3, "Brick", (const char *)4, "Metal", (const char *)5, "Wood", (const char *)6, "Sparks", (const char *)7, "Generic", (const char *)8, "Cinder Block", (const char *)9, "Glass", (const char *)10, "Earth", (const char *)11, "Robot", (const char *)12, 0 };
static int def_type = 8;
static int def_amount_min = 10;
static int def_amount_max = 10;
static int def_number_of_uses = 1;
static float def_force_multiplier = 1.0f;
static float def_flare_degree = 13.0f;
static bool def_use_gravity = true;
static vec3_t def_rotation(90.0f, 0.0f, 0.0f);
static float def_delay = 0.0f;
static bool def_auto_reset = false;

evalue_def_t actor_debris_e::evd_start_active = { actor_model_e::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(actor_debris_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t actor_debris_e::evd_type = { &actor_debris_e::evd_start_active, "type", 0, &def_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(actor_debris_e, type), -1, -1, 0, ME_INT, (void *)enum_type };
evalue_def_t actor_debris_e::evd_delay = { &actor_debris_e::evd_type, "delay", 0, &def_delay, ET_REAL, 0x0, 4, -1, offsetof(actor_debris_e, delay), -1, -1, 0, ME_REAL, 0 };
evalue_def_t actor_debris_e::evd_amount_min = { &actor_debris_e::evd_delay, "amount_min", 0, &def_amount_min, ET_INT, 0x0, sizeof(int), -1, offsetof(actor_debris_e, amount_min), -1, -1, 0, ME_INT, 0 };
evalue_def_t actor_debris_e::evd_amount_max = { &actor_debris_e::evd_amount_min, "amount_max", 0, &def_amount_max, ET_INT, 0x0, sizeof(int), -1, offsetof(actor_debris_e, amount_max), -1, -1, 0, ME_INT, 0 };
evalue_def_t actor_debris_e::evd_number_of_uses = { &actor_debris_e::evd_amount_max, "number_of_uses", 0, &def_number_of_uses, ET_INT, 0x0, sizeof(int), -1, offsetof(actor_debris_e, number_of_uses), -1, -1, 0, ME_INT, 0 };
evalue_def_t actor_debris_e::evd_auto_reset = { &actor_debris_e::evd_number_of_uses, "auto_reset", 0, &def_auto_reset, ET_BOOL, 0x0, 1, -1, offsetof(actor_debris_e, auto_reset), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t actor_debris_e::evd_rotation = { &actor_debris_e::evd_auto_reset, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t actor_debris_e::evd_force_multiplier = { &actor_debris_e::evd_rotation, "force_multiplier", 0, &def_force_multiplier, ET_REAL, 0x0, 4, -1, offsetof(actor_debris_e, force_multiplier), -1, -1, 0, ME_REAL, 0 };
evalue_def_t actor_debris_e::evd_flare_degree = { &actor_debris_e::evd_force_multiplier, "flare_degree", 0, &def_flare_degree, ET_REAL, 0x0, 4, -1, offsetof(actor_debris_e, flare_degree), -1, -1, 0, ME_REAL, 0 };
evalue_def_t actor_debris_e::evd_use_gravity = { &actor_debris_e::evd_flare_degree, "use_gravity", 0, &def_use_gravity, ET_BOOL, 0x0, 1, -1, offsetof(actor_debris_e, use_gravity), -1, -1, 0, ME_BOOL, 0 };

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
