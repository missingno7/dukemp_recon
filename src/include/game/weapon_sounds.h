// Sounds of a weapon that are played in turn; names ours.
#ifndef GAME_WEAPON_SOUNDS_H
#define GAME_WEAPON_SOUNDS_H
#include "game/game.h"

struct weapon_sounds_t {	// size 0x1c
	snd_element_t *sounds[5];	// 0x0
	int current;	// 0x14
	int count;	// 0x18
	weapon_sounds_t()
	{
		memset(sounds, 0, sizeof(sounds));
		current = 0;
		count = 5;
	}
	void load(const char *path)	// `count' copies
	{
		if (snd_new) {
			for (int i = 0; i < count; i++) {
				if (sounds[i])
					snd_delete(sounds[i]);
				sounds[i] = snd_new(path, 0, (entity_proc_t *)-1);
			}
		}
	}
	void release()
	{
		for (int i = 0; i < 5; i++) {
			if (sounds[i])
				snd_delete(sounds[i]);
			sounds[i] = 0;
		}
	}
};

#endif
