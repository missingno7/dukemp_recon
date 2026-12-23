// Names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "game/gen/ui_hdl_episode_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_text_e.h"
#include "game/gen/ui_button_e.h"
#include "game/api.h"
#include "p3/p3_defs.h"

void ui_hdl_episode_e::vf_71()
{
	ui_handler_default_e::vf_71();
}

ui_hdl_episode_e::ui_hdl_episode_e()
{
	part_count = 0;
	choice = 0;
	field_1d4 = 0;
	field_1d8 = 0;
	field_1e4 = true;
}

ui_hdl_episode_e::~ui_hdl_episode_e()
{
}

void ui_hdl_episode_e::handler()
{
	ui_handler_default_e::handler();
}

void ui_hdl_episode_e::vf_70()
{
	ui_handler_default_e::vf_70();
	strcpy(state.name, game_module->unk_48.get_text());
	state.load(0);
	sub_9fc30();
	sub_9fd20();
	sub_a0660();
	ui_view_e *button = window->vf_74(3);
	if (button) {
		window->set_focus(button);
	}
}

void ui_hdl_episode_e::sub_9fc30()
{
	bool open[3];
	int i;

	for (i = 0; i < 3; i++) {
		open[i] = state.is_finished(i);
	}
	if (state.is_finished(0) || state.is_finished(1) || state.is_finished(2)) {
		open[0] = true;
		open[1] = true;
		open[2] = true;
	}
	for (i = 0; i < 3; i++) {
		ui_view_e *view = window->vf_74(200 + i);
		if (view) {
			view->vf_77(open[i]);
			view->set_active(open[i]);
		}
	}
	ui_button_e *button = (ui_button_e *)window->vf_74(200 + state.difficulty);
	if (button) {
		button->vf_85(1);
	}
}

// The starting values of proc and group are needed for the match and read by nothing. HYPOTHESIS for this function, PROVEN as a habit in 0x7e3e0 and 0xe2640.
void ui_hdl_episode_e::sub_9fd20()
{
	char str[256];
	entity_proc_t *proc = NULL;
	ui_group_e *group = NULL;
	int episode = 0;
	int x = 0;
	int count = 0;
	int last = 9;
	proc = (entity_proc_t *)process_get("__ui_proc");
	group = (ui_group_e *)window->vf_74(4);

	if (group) {
		def_pool_t *pool = game_module->sub_e6d10(DEF_EPISODES);
		if (pool) {
			def_obj_t *def;
			while ((def = pool->find("episode", episode)) != NULL) {

				int open = sub_a0540(episode, 0);
				int parts = def->get_int("partcount", -1);
				for (int part = 0; part < parts; part++) {
					ui_button_e *nuke = (ui_button_e *)group->vf_74(10 + count);
					if (!nuke) {
						nuke = (ui_button_e *)srv_spawn_child_script(proc, "ui/scripts/episode_nuke.sc", 0, false);
						group->insert(nuke, 0);
					}
					if (nuke) {
						nuke->tab = 10 + episode * 3 + part;
						int nukes = def->get_int("nukecount", part);
						if (open) {
							if (state.finished[state.difficulty][episode][part]) {
								if (nukes <= state.results[state.difficulty][episode][part].nukes) {
									sprintf(str, "<COLOR VALUE=FFC0C0C0><IMG SRC=ui/shd_episode/nuke_perfect.shd XSCALE=STRETCH YSCALE=STRETCH>");
									nuke->n_pml = str;
									sprintf(str, "<IMG SRC=ui/shd_episode/nuke_complete.shd XSCALE=STRETCH YSCALE=STRETCH>");
									nuke->s_pml = str;
									nuke->d_pml = str;
									nuke->p_pml = str;
									last = 10 + count;
								} else {
									sprintf(str, "<COLOR VALUE=FFC0C0C0><IMG SRC=ui/shd_episode/nuke_complete.shd XSCALE=STRETCH YSCALE=STRETCH>");
									nuke->n_pml = str;
									sprintf(str, "<IMG SRC=ui/shd_episode/nuke_complete.shd XSCALE=STRETCH YSCALE=STRETCH>");
									nuke->s_pml = str;
									nuke->d_pml = str;
									nuke->p_pml = str;
									last = 10 + count;
								}
							} else {
								sprintf(str, "<COLOR VALUE=FFC0C0C0><IMG SRC=ui/shd_episode/nuke_notplayed.shd XSCALE=STRETCH YSCALE=STRETCH>");
								nuke->n_pml = str;
								sprintf(str, "<IMG SRC=ui/shd_episode/nuke_notplayed.shd XSCALE=STRETCH YSCALE=STRETCH>");
								nuke->s_pml = str;
								nuke->d_pml = str;
								nuke->p_pml = str;
							}
						} else {
							sprintf(str, "<COLOR VALUE=30FFFFFF><IMG SRC=ui/shd_episode/nuke_notplayed.shd XSCALE=STRETCH YSCALE=STRETCH>");
							nuke->n_pml = str;
							sprintf(str, "<COLOR VALUE=60FFFFFF><IMG SRC=ui/shd_episode/nuke_notplayed.shd XSCALE=STRETCH YSCALE=STRETCH>");
							nuke->s_pml = str;
							nuke->d_pml = str;
							nuke->p_pml = str;
						}
						nuke->set_id(10 + count);
						nuke->vf_77(true);
						rect_t *rect = &nuke->coords;
						rect->l = (float)x;
						rect->r = (float)(x + 16);
						rect->t = 50.0f;
						rect->b = 66.0f;
						nuke->vf_83(-1);
						count++;
						x += 20;
					}
				}
				ui_text_e *number = (ui_text_e *)group->vf_74(100 + episode);
				if (!number) {
					number = (ui_text_e *)srv_spawn_child_script(proc, "ui/scripts/episode_text.sc", 0, false);
					group->add_child(number);
				}
				episode++;
				if (number) {
					int left = x - parts * 20 / 2 - 30;
					if (!open) {
						sprintf(str, "<FONT FACE=main_buttons.font><COLOR VALUE=40FFFFFF><CENTER>%d</CENTER></FONT>", episode);
					} else {
						sprintf(str, "<FONT FACE=main_buttons.font><CENTER>%d</CENTER></FONT>", episode);
					}
					rect_t *rect = &number->coords;
					rect->l = (float)left;
					rect->r = (float)(left + 60);
					rect->t = 0.0f;
					rect->b = 60.0f;
					number->text = str;
					number->vf_83(1);
				}
				x += 12;
				}

		}
		group->coords.l = 7.0f;
		group->coords.t = 262.0f;
		group->coords.r = (float)x;
		group->coords.b = 328.0f;
		float width = group->coords.width();
		if (width > 640.0f) {
			field_1e4 = true;
		} else {
			field_1e4 = false;
			x = 320 - (int)width / 2;
			group->coords.l = (float)x;
			group->coords.t = 262.0f;
			group->coords.r = (float)x + width;
			group->coords.b = 328.0f;
		}
		group->vf_83(1);
	}
	if (last < count + 9) {
		last++;
	}
	sub_a01f0(last);
	part_count = count;
}

void ui_hdl_episode_e::sub_a01f0(int id)
{
	ui_view_e *group = window->vf_74(4);
	choice = id;
	if (group) {
		ui_view_e *nuke = group->vf_74(id);
		if (nuke) {
			float left = nuke->coords.l - 8.0f + group->coords.l;
			float top = nuke->coords.t - 8.0f + group->coords.t;
			ui_view_e *mark = window->vf_74(5);
			if (mark) {
				rect_t *rect = &mark->coords;
				rect->l = left;
				rect->t = top;
				rect->r = left + 32.0f;
				rect->b = top + 32.0f;
				mark->vf_83(1);
			}
			mark = window->vf_74(6);
			if (mark) {
				rect_t *rect = &mark->coords;
				rect->l = left;
				rect->t = top;
				rect->r = left + 32.0f;
				rect->b = top + 32.0f;
				mark->vf_83(1);
			}
		}
	}
}

bool ui_hdl_episode_e::vf_64(int id, int message, void *data, void *extra)
{
	ui_handler_default_e::vf_64(id, message, data, extra);
	if (message == 5) {
		if ((unsigned int)id >= 10 && (unsigned int)id < (unsigned int)(part_count + 10)) {
			sub_a01f0(id);
			sub_a0660();
			return false;
		}
		if (id != 3 && id != 2) {
			if (id == 200) {
				state.difficulty = 0;
				sub_9fd20();
				sub_a0660();
				return false;
			}
			if (id == 201) {
				state.difficulty = 1;
				sub_9fd20();
				sub_a0660();
				return false;
			}
			if (id == 202) {
				state.difficulty = 2;
				sub_9fd20();
				sub_a0660();
				return false;
			}
		} else if (sub_a0540(-1, -1) >= EPS_OPEN) {
			int episode, part;
			char str[256];
			sub_a04c0(&episode, &part);
			sprintf(str, "load \"%s\" %d %d %d", state.name, episode, part, state.difficulty);
			if (id == 2) {
				strcat(str, " r");
			}
			cmd_execute(str);
		}
	}
	return false;
}

void ui_hdl_episode_e::sub_a04c0(int *episode, int *part)
{
	int parts = 0;
	int n = choice - 10;
	int i = 0;
	def_pool_t *pool = game_module->sub_e6d10(DEF_EPISODES);

	if (pool) {
		def_obj_t *def = pool->find("episode", i);
		while (def) {
			parts = def->get_int("partcount", -1);
			n -= parts;
			if (n < 0) {
				*episode = i;
				n += parts;
				*part = n;
				return;
			}
			i++;
			def = pool->find("episode", i);
		}
	}
}

int ui_hdl_episode_e::sub_a0540(int episode, int part)
{
	if (episode < 0 || part < 0) {
		sub_a04c0(&episode, &part);
	}
	int this_episode = episode;
	int this_part = part;
	if (game_module->sub_e7c10(this_episode)) {
		if (episode == 0 && part == 0) {
			return state.finished[state.difficulty][0][0] ? EPS_FINISHED : EPS_OPEN;
		}
		if (part == 0 && episode > 0) {
			episode--;
			def_pool_t *pool = game_module->sub_e6d10(DEF_EPISODES);
			if (pool) {
				def_obj_t *def = pool->find("episode", episode);
				if (def) {
					part = def->get_int("partcount", -1) - 1;
				}
			}
		} else {
			part--;
		}
		if (part > -1 && episode > -1) {
			if (state.finished[state.difficulty][episode][part]) {
				return state.finished[state.difficulty][this_episode][this_part] ? EPS_FINISHED : EPS_OPEN;
			}
			return EPS_CLOSED;
		}
	}
	return EPS_LOCKED;
}

void ui_hdl_episode_e::sub_a0660()
{
	bool open = false;
	int episode, part;
	char str[256];

	sub_a04c0(&episode, &part);
	int choice_state = sub_a0540(-1, -1);
	ui_button_e *play = (ui_button_e *)window->vf_74(3);
	if (play) {
		if (choice_state == EPS_LOCKED) {
			play->s_pml = "<FONT FACE=main_buttons.font><RIGHT>@@i_buy@@</RIGHT></FONT>";
			play->s2_pml = "<FONT FACE=main_buttons.font TYPE=1><RIGHT>@@i_buy@@</RIGHT></FONT>";
			play->d_pml = "<FONT FACE=main_buttons.font TYPE=2><RIGHT>@@i_buy@@</RIGHT></FONT>";
			play->set_active(true);
		} else {
			play->s_pml = "<FONT FACE=main_buttons.font><RIGHT>@@i_play@@</RIGHT></FONT>";
			play->s2_pml = "<FONT FACE=main_buttons.font TYPE=1><RIGHT>@@i_play@@</RIGHT></FONT>";
			play->d_pml = "<FONT FACE=main_buttons.font TYPE=2><RIGHT>@@i_play@@</RIGHT></FONT>";
			if (choice_state != EPS_FINISHED && choice_state >= EPS_OPEN && state.is_skill_open(state.difficulty)) {
				play->set_active(true);
				open = true;
			} else {
				play->set_active(false);
			}
		}
		play->vf_83(1);
	}
	ui_button_e *replay = (ui_button_e *)window->vf_74(2);
	if (replay) {
		replay->s_pml = "<FONT FACE=main_buttons.font><RIGHT>@@i_replay@@</RIGHT></FONT>";
		replay->s2_pml = "<FONT FACE=main_buttons.font TYPE=1><RIGHT>@@i_replay@@</RIGHT></FONT>";
		replay->d_pml = "<FONT FACE=main_buttons.font TYPE=2><RIGHT>@@i_replay@@</RIGHT></FONT>";
		if (choice_state >= EPS_OPEN && state.is_skill_open(state.difficulty)) {
			replay->set_active(true);
			open = true;
		} else {
			replay->set_active(false);
		}
		replay->vf_83(1);
	}
	ui_text_e *monitor = (ui_text_e *)window->vf_74(7);
	if (monitor) {
		if (open) {
			sprintf(str, "<IMG SRC=ui/shd_episode/e%02d_p%02d_mon.shd XSCALE=STRETCH YSCALE=STRETCH>", episode + 1, part + 1);
		} else {
			strcpy(str, "<IMG SRC=ui/shd_episode/blank_mon.shd XSCALE=STRETCH YSCALE=STRETCH>");
		}
		monitor->text = str;
		monitor->vf_83(1);
	}
	ui_text_e *story = (ui_text_e *)window->vf_74(500);
	if (story) {
		sprintf(str, "scripts/story/e%02d_int.txt", episode + 1);
		void *file = vfs_open(str, 0, 0666);
		if (file) {
			struct _stat st;
			vfs_fstat(file, &st);
			int size = st.st_size + 256;
			char *text = (char *)mem_sys_alloc(size);
			sprintf(text, "<FONT FACE=help.font XSCALE=.8 YSCALE=.8><COLOR VALUE=%08X><CENTER>@@ep_name_%02d@@: @@i_part@@ %d<br></FONT><FONT FACE=help.font XSCALE=.5 YSCALE=.5><COLOR VALUE=%08X>", 0xffffcc99, episode + 1, part + 1, 0xff5eb6e0);
			int len = strlen(text);
			if (open) {
				len += vfs_read(file, text + len, size - len);
				text[len] = 0;
			}
			strcat(text, "</CENTER></FONT>");
			story->text = text;
			story->vf_83(1);
			vfs_close(file);
			mem_sys_free(text);
		}
	}
}

bool ui_hdl_episode_e::vf_75()
{
	return true;
}
