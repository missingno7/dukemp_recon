// Functions that the engine calls: buttons of the user interface, localised text, pictures of the screen. A file of its own: its copy of
// main_menu_command lies at 0x174694, that of game_process.cpp at 0x173300. Names ours.
#include <string.h>
#include "game/gen/game_module_t.h"
#include "game/game_process.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/ui_event.h"
#include "game/module_process.h"
#include "p3/if_vfs.h"
#include "p3/p3_render.h"
#include "p3/p3_image.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"

bool write_bmp(void *file, const hbmp_t *bitmap);	// bitmap_file.cpp

void picture_taken(const hbmp_t *picture)
{
	const hbmp_t *bitmap = picture;
	char path[256] = {0};
	char index[256] = {0};
	game_base_proc_t *game = game_module->game;
	hbmp_t scaled;
	void *f;
	memset(&scaled, 0, sizeof(scaled));
	if (game->shot_name.get_length() == 0) {
		if (!game_module->sub_e9560(path, sizeof(path), index, sizeof(index))) {
			error("screenshot directory full!");
			return;
		}
		vfs_unlink(path);
		f = vfs_open(path, 0x701, 0666);
	} else {
		v_strncpy(path, game->shot_name.get_text(), sizeof(path) - 1);
		f = vfs_open(game->shot_name.get_text(), 0x101, 0666);
	}
	if (game->shot_height > 0 && game->shot_width > 0) {
		scaled.type = (hbmp_type)1;
		scaled.x_size = game->shot_width;
		scaled.y_size = game->shot_height;
		scaled.surface = mem_sys_alloc((((scaled.x_size + 1) * 3) & ~3) * scaled.y_size);
		hbmp_resample(&scaled, bitmap);
		bitmap = &scaled;
	}
	if (f) {
		if (write_bmp(f, bitmap))
			message("screen shot: %s", path);
		else
			message("could not save bitmap: %s", path);
		vfs_close(f);
		if (index[0])
			game_module->sub_e9600(path, index);
	} else {
		error("could not create file [%s]", path);
	}
	if (scaled.surface)
		mem_sys_free(scaled.surface);
	if (game->unk_563) {
		game->sub_e33e0(0);
		game->unk_563 = false;
	} else if (game->unk_562) {
		game->menu_command.set(main_menu_command);
		game->sub_e0ae0(10);
		game->unk_562 = false;
	}
}

const char *localize(const char *text)
{
	static char buffer[10000];
	strcpy(buffer, text);
	if (game_module)
		game_module->sub_e8070(text, buffer, sizeof(buffer));
	return buffer;
}

int control_flags(ui_event_t *event)
{
	int flags = 0;
	if (event->type == UIE_KEY) {
		if (!event->key.flags) {
			if (event->key.down) {
				if (event->key.code == 0xf)
					flags = 0x40;
				else if (event->key.code == 0x1c || event->key.code == 0x9c)
					flags = 1;
				if (event->key.code == 0xc8)
					flags |= 0x80;
				else if (event->key.code == 0xd0)
					flags |= 0x40;
				if (game_module->field_85) {
					if (event->key.code == 0xcb)
						flags |= 0x80;
					else if (event->key.code == 0xcd)
						flags |= 0x40;
				}
			} else {
				if (event->key.code == 0x1c || event->key.code == 0x9c)
					flags = 2;
				else if (event->key.code == 0xcb)
					flags = 4;
				else if (event->key.code == 0xcd)
					flags = 8;
				else if (event->key.code == 0xc8)
					flags = 0x10;
				else if (event->key.code == 0xd0)
					flags = 0x20;
			}
		} else if ((event->key.flags & 3) && event->key.down && event->key.code == 0xf) {
			flags = 0x80;
		}
	}
	if (event->type == UIE_POINTER) {
		if (event->pointer.button & 1) {
			if (event->pointer.down)
				flags |= 1;
			else
				flags |= 2;
		}
	}
	if (event->type == UIE_JOY) {
		if (event->joy.buttons & 1) {
			if (event->joy.down)
				flags |= 1;
			else
				flags |= 2;
		}
		if (event->joy.dir[0])
			flags |= 4;
		else if (event->joy.dir[1])
			flags |= 8;
		else if (event->joy.dir[2])
			flags |= 0x80;
		else if (event->joy.dir[3])
			flags |= 0x40;
	}
	return flags;
}
