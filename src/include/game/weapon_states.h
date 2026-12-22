// Names of the weapon states as script strings. The data of 47 translation units starts with this list, so it was a static object
// in a header that these files include before everything else that has data. File and object names are ours.
#ifndef GAME_WEAPON_STATES_H
#define GAME_WEAPON_STATES_H

static const char *weapon_state_names[] = {
	"WPS_none", "WPS_idle", "WPS_unholstering", "WPS_holstering", "WPS_spinup", "WPS_spindown", "WPS_attacking"
};

#endif
