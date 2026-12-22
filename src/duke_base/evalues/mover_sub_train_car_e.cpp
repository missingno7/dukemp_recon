// Property records of mover_sub_train_car_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class mover_sub_e { public: static evalue_def_t evd_when_blocked; static evalue_def_t *last_evalue_def() { return &evd_when_blocked; } };
class mover_sub_train_car_e : public mover_sub_e { public: static evalue_def_t evd_car_number, evd_tstart_sound, evd_trun_sound, evd_derail_track_name; };

static const int def_car_number = 0;

evalue_def_t mover_sub_train_car_e::evd_car_number = { mover_sub_e::last_evalue_def(), "car_number", 0, &def_car_number, ET_INT, 0x0, sizeof(int), -1, 0xfc0, -1, -1, 0, ME_INT, 0 };
evalue_def_t mover_sub_train_car_e::evd_tstart_sound = { &mover_sub_train_car_e::evd_car_number, "tstart_sound", 0, "", ET_SOUND, 0x0, 64, -1, 0x1044, -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_sub_train_car_e::evd_trun_sound = { &mover_sub_train_car_e::evd_tstart_sound, "trun_sound", 0, "", ET_SOUND, 0x0, 64, -1, 0x1084, -1, -1, 0, ME_STRING, 0 };
evalue_def_t mover_sub_train_car_e::evd_derail_track_name = { &mover_sub_train_car_e::evd_trun_sound, "derail_track_name", 0, "", ET_STRING, 0x0, 4, -1, 0x1040, -1, -1, 0, ME_DSTRING, 0 };
