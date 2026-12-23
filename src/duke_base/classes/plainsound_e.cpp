// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/plainsound_e.h"
#include <stdlib.h>
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_plainsound = "plainsound";

static bool def_pausable = false;

evalue_def_t plainsound_e::evd_pausable = { &sound_e::evd_max_dist, "pausable", 0, &def_pausable, ET_BOOL, 0x0, 1, -1, offsetof(plainsound_e, pausable), -1, -1, 0, ME_BOOL, 0 };

plainsound_e::plainsound_e()
{
	type |= 0x200000;
	pausable = def_pausable;
	volume_ctrl.assign(PA_input);
	volume_ctrl.set_type(PT_analog);
	regp(&volume_ctrl, "volume_ctrl");
}

plainsound_e::~plainsound_e()
{
}

void plainsound_e::init()
{
	sound_e::init();
	volume_ctrl.value = volume;
}

void plainsound_e::handler()
{
	sound_e::handler();
	if (volume_ctrl.changed) {
		volume_ctrl.reset();
		volume_ctrl.value = __min(100, volume_ctrl.value);
		volume = volume_ctrl.value;
		for (vptrlist_t::node_t *node = sounds.get_first(); node; node = node->next) {
			if (node->ptr)
				snd_volume((snd_element_t *)node->ptr, volume * 0.01f);
		}
	}
}

void plainsound_e::system()
{
	sound_e::system();
	if (pausable) {
		for (vptrlist_t::node_t *node = sounds.get_first(); node; node = node->next) {
			if (server->state == PS_alive && (active.value || multi_play)) {
				if (snd_paused((snd_element_t *)sounds.get_ptr(node)))
					snd_resume((snd_element_t *)sounds.get_ptr(node));
			} else if (server->state != PS_alive) {
				snd_element_t *sound = (snd_element_t *)sounds.get_ptr(node);
				if (!snd_paused(sound) && snd_playing((snd_element_t *)sounds.get_ptr(node)))
					snd_pause((snd_element_t *)sounds.get_ptr(node));
			}
		}
	}
}
