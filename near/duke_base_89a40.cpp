// not matched: 4 of 2146 bytes. Behaviour: same instructions as the original, only two squares of a length are added in the other order (last bit of a float at most)
// Tested 2026-12-23: exact if the one line `hit = hit - p->mass.r_position` calls a second by-value subtraction, `vec3_t r; V3_SUB(r, a, b); return r;` on operator[] instead of dp().
// Not used: nothing shows that such a helper existed. In 20 similar places of accepted functions it changes 18 not at all and breaks 0x83b10 and 0x87560; at the vector operations of
// the other open functions that compiled with it, it brings nothing. A helper that also sets y to 0 fits here too, but breaks 11 of the 20.
// unit: src/duke_base/classes/player_state.cpp
// before: bool player_state_t::sub_8a2b0(actor_player_e *p, unsigned int *type, unsigned int *type_user)
bool player_state_t::sub_89a40(actor_player_e *p, vec3_t *pos, object_e **edge)
{
	float dt = p->server->loc_tdelta;
	tmatcher_t match;
	if ((p->field_b7c == 3 || p->field_b7c == 14) && !((float)p->server->loc_time - p->field_ea8 < 0.2f) && p->mass.position_velocity[1] < 0.0f) {
		vec3_t line[3], hit, place, size;
		float space[2];
		p->update_transforms();
		match.reset_rules(true);
		match.inherit(&p->mass.stop_matcher);
		match.deny_superset(0x100, 0x10000, false);
		match.deny_superset(0x100, 0x20000, false);
		match.deny_superset(0x200000, 0x400, false);
		match.deny_superset(2, 0x20, false);
		match.deny_ptr(p);
		float angle = (45.0 - fmod(p->mass.c_rotation[1], 90.0));
		double diagonal = sqrt(p->mass.dimensions[2] * p->mass.dimensions[2] + p->mass.dimensions[2] * p->mass.dimensions[2]);
		float radius = cos(angle * (3.14159265f / 180.0)) * diagonal;
		line[0] = vec3_t(0.0f, p->mass.dimensions[1] + 0.1f, 0.0f);
		line[1] = line[0] + vec3_t(0.0f, 0.0f, radius * 2.0f);
		p->mass.axial.matrix.mult_point(&line[0], line[0]);
		p->mass.axial.matrix.mult_point(&line[1], line[1]);
		colldesc_t *desc = phys_ray_test(p->server, line[0], line[1], &match, &match);
		if (!desc)
			space[0] = radius;
		else
			space[0] = (desc->local_pos - line[0]).length() - radius;
		line[0] = vec3_t(0.0f, 0.0f, 0.0f);
		line[1] = line[0] + vec3_t(0.0f, 0.0f, radius);
		p->mass.axial.matrix.mult_point(&line[0], line[0]);
		p->mass.axial.matrix.mult_point(&line[1], line[1]);
		desc = phys_bound_test(p->server, line[0], line[1], p->mass.dimensions, &match, &match);
		if (desc) {
			hit = desc->local_pos;
			space[1] = (hit - line[0]).length();
			if (space[0] - space[1] >= edge_reach_far * radius - 0.1f) {
				{
				float reach = (edge_reach * radius) + radius + 0.1f;
				line[0] = vec3_t(0.0f, p->mass.dimensions[1] + 0.1f, reach);
				line[1] = line[0] + vec3_t(0.0f, V_MIN(-8.0f, (dt * p->mass.position_velocity[1]) * 1.01f - 0.1f), 0.0f);
				}
				p->mass.axial.matrix.mult_point(&line[0], line[0]);
				p->mass.axial.matrix.mult_point(&line[1], line[1]);
				desc = phys_ray_test(p->server, line[0], line[1], &match, &match);
				if (!desc) {
					{
					float reach = (edge_reach_far * radius) + radius - 0.1f;
					line[0] = vec3_t(0.0f, p->mass.dimensions[1] + 0.1f, reach);
					line[1] = line[0] + vec3_t(0.0f, V_MIN(-8.0f, (dt * p->mass.position_velocity[1]) * 1.01f - 0.1f), 0.0f);
					}
					p->mass.axial.matrix.mult_point(&line[0], line[0]);
					p->mass.axial.matrix.mult_point(&line[1], line[1]);
					desc = phys_ray_test(p->server, line[0], line[1], &match, &match);
				}
				if (!desc) {
					{
					line[0] = vec3_t(0.0f, p->mass.dimensions[1] + 0.1f, (radius + 1.0f));
					line[1] = line[0] + vec3_t(0.0f, V_MIN(-8.0f, (dt * p->mass.position_velocity[1]) * 1.01f - 0.1f), 0.0f);
					}
					p->mass.axial.matrix.mult_point(&line[0], line[0]);
					p->mass.axial.matrix.mult_point(&line[1], line[1]);
					desc = phys_ray_test(p->server, line[0], line[1], &match, &match);
				}
				if (desc) {
					object_e *object = (object_e *)desc->entity;
					place.set(0.0f, desc->local_pos[1] - p->mass.dimensions[1], 0.0f);
					hit = hit - p->mass.r_position;
					hit[1] = 0.0f;
					float dist = hit.length();
					hit.normalize();
					hit.mul(dist - 0.01f);
					place += hit;
					place[0] += p->mass.r_position[0];
					place[2] += p->mass.r_position[2];
					line[0] = vec3_t(0.0f, p->mass.dimensions[1] + 0.1f, radius + 0.1f);
					line[1] = line[0] + vec3_t(0.0f, p->mass.dimensions[1] * 2.0f, 0.0f);
					matrix_t m;
					m.unify();
					m.translate(place);
					m.rotate(p->mass.c_rotation);
					m.mult_point(&line[0], line[0]);
					m.mult_point(&line[1], line[1]);
					if (!phys_ray_test(p->server, line[0], line[1], &match, &match)) {
						line[0][1] = p->get_world_pos()[1];
						line[1] = place - vec3_t(0.0f, p->mass.dimensions[1] * 1.25f, 0.0f);
						size = p->mass.dimensions;
						size[1] = 1.0f;
						size *= 0.999f;
						if (!phys_bound_test(p->server, place, line[1], size, &match, &match)
							&& (!object || !(object->type & 0x1000000) || !(object->type_user & 8) || !((mover_adv_e *)object)->no_grab)) {
							if (pos)
								*pos = place;
							if (edge)
								*edge = object;
							return true;
						}
					}
				}
			}
		}
	}
	return false;
}
