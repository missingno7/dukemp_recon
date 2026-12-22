// Property records of lightning_light_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class light_e { public: P3SHARED static evalue_def_t evd_separate_map; static evalue_def_t *last_evalue_def() { return &evd_separate_map; } };
class lightning_light_e : public light_e { public: static evalue_def_t evd_on_value, evd_off_value, evd_periode_min, evd_periode_max, evd_delay_min, evd_delay_max, evd_flashes_min, evd_flashes_max, evd_flash_length, evd_start_on; };

static const float def_on_value = 1.0f;
static const float def_off_value = 0.0f;
static const float def_delay_min = 0.5f;
static const float def_delay_max = 3.0f;
static const float def_periode_min = 20.0f;
static const float def_periode_max = 30.0f;
static const int def_flashes_min = 1;
static const int def_flashes_max = 3;
static const float def_flash_length = 0.1f;
static const bool def_start_on = true;

evalue_def_t lightning_light_e::evd_on_value = { light_e::last_evalue_def(), "on_value", 0, &def_on_value, ET_REAL, 0x0, 4, -1, 0xa80, -1, -1, 0, ME_REAL, 0 };
evalue_def_t lightning_light_e::evd_off_value = { &lightning_light_e::evd_on_value, "off_value", 0, &def_off_value, ET_REAL, 0x0, 4, -1, 0xa84, -1, -1, 0, ME_REAL, 0 };
evalue_def_t lightning_light_e::evd_periode_min = { &lightning_light_e::evd_off_value, "periode_min", 0, &def_periode_min, ET_REAL, 0x0, 4, -1, 0xa94, -1, -1, 0, ME_REAL, 0 };
evalue_def_t lightning_light_e::evd_periode_max = { &lightning_light_e::evd_periode_min, "periode_max", 0, &def_periode_max, ET_REAL, 0x0, 4, -1, 0xa98, -1, -1, 0, ME_REAL, 0 };
evalue_def_t lightning_light_e::evd_delay_min = { &lightning_light_e::evd_periode_max, "delay_min", 0, &def_delay_min, ET_REAL, 0x0, 4, -1, 0xa9c, -1, -1, 0, ME_REAL, 0 };
evalue_def_t lightning_light_e::evd_delay_max = { &lightning_light_e::evd_delay_min, "delay_max", 0, &def_delay_max, ET_REAL, 0x0, 4, -1, 0xaa0, -1, -1, 0, ME_REAL, 0 };
evalue_def_t lightning_light_e::evd_flashes_min = { &lightning_light_e::evd_delay_max, "flashes_min", 0, &def_flashes_min, ET_INT, 0x0, sizeof(int), -1, 0xa88, -1, -1, 0, ME_INT, 0 };
evalue_def_t lightning_light_e::evd_flashes_max = { &lightning_light_e::evd_flashes_min, "flashes_max", 0, &def_flashes_max, ET_INT, 0x0, sizeof(int), -1, 0xa8c, -1, -1, 0, ME_INT, 0 };
evalue_def_t lightning_light_e::evd_flash_length = { &lightning_light_e::evd_flashes_max, "flash_length", 0, &def_flash_length, ET_REAL, 0x0, 4, -1, 0xa90, -1, -1, 0, ME_REAL, 0 };
evalue_def_t lightning_light_e::evd_start_on = { &lightning_light_e::evd_flash_length, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, 0xaa4, -1, -1, 0, ME_BOOL, 0 };
