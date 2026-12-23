// not accepted: all 1230 bytes are equal, but only with `proc = NULL` and `group = NULL`, which nothing reads. Two accepted functions of the module have such values (0x7e3e0, 0xe2640); for this one it is a HYPOTHESIS.
// Without them 4 bytes differ (two reloads change places). Cause and rule: docs/idioms.md, "Order of two reloads".
// unit: src/duke_base/classes/ui_hdl_episode_e.cpp
// before: void ui_hdl_episode_e::sub_a01f0(int id)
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
