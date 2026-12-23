// not matched: 9 of 710 bytes. Behaviour: same instructions as the original, only one lea stands an instruction earlier
// unit: src/duke_base/classes/actor_proj_glopp_e.cpp
// before: void actor_proj_glopp_e::damage_touching(const glopp_glob_t *glob)
void actor_proj_glopp_e::move_globs()
{
	if (globs) {
		glopp_glob_t *glob = first;
		glopp_glob_t *prev = 0;
		while (glob) {
			if (glob->state == GLOPP_IDLE || type == 0) {
				glob->life -= frame_time;
				if (glob->life <= 0.0f) {
					glopp_glob_t *next = glob->next;
					remove_glob(glob);
					glob = next;
					if (prev)
						prev->next = glob;
					continue;
				}
			} else if (done) {
				glob->fade_delay = 0.0f;
				glob->life -= frame_time;
			}
			switch (glob->state) {
			case GLOPP_ACTIVE:
				glob->damage_delay = 0.5f;
				damage_touching(glob);
				break;
			case GLOPP_WAIT:
				glob->damage_delay -= frame_time;
				if (glob->damage_delay <= 0.0f)
					glob->state = GLOPP_ACTIVE;
				break;
			}
			if (glob->gravity == true)
				apply_gravity(&glob->velocity, glob->gravity_factor);
			shape_glob(glob);
			if (glob->on_ground)
				glob->gravity_factor = 1.0f;
			switch (glob->collision) {
			case 1:
				move_glob(glob);
				break;
			default:
				glob->position += glob->velocity * frame_time;
				break;
			}
			glob->rotation += glob->spin * frame_time;
			if (type == 0 || type == 2) {
				switch (glob->fade_state) {
				case 1:
					glob->fade_delay -= frame_time;
					if (glob->fade_delay <= 0.0f)
						glob->fade_state = 2;
					break;
				case 2:
					{
						if (done)
							glob->alpha -= glob->fade * frame_time * 3.0f;
						else
							glob->alpha -= glob->fade * frame_time;
						if (glob->alpha < 0.0f)
							glob->alpha = 0.0f;
						if (glob->alpha > 1.0f)
							glob->alpha = 1.0f;
						int c = (int)(glob->alpha * 255.0f);
						glopp_quad_t *halo = &glob->halo;
						int color = c;
						glob->color = PACK_COLOR(c, c, c, 255);
						color = PACK_COLOR(color, color, color, 255);
						glopp_quad_t *shadow = &glob->shadow;
						for (int i = 0; i < 6; i++) {
							shadow->color[i] = color;
							halo->color[i] = color;
						}
					}
					break;
				}
			}
			prev = glob;
			glob = glob->next;
		}
	}
}
