// not matched: 1 of 341 bytes. Behaviour: same instructions as the original, only base and index of one lea change places
// unit: src/duke_base/classes/game_track_e.cpp
// before: bool game_track_e::is_beside(const vec3_t &pos, const vec3_t &a, const vec3_t &b)
int game_track_e::get_steps(int segment)
{
	int steps = (int)max_steps;
	int next;
	vec3_t point;
	if (segment >= route_point_count - 1 && !(segment == route_point_count - 1 && looped))
		return 1;
	if (segment == route_point_count - 1)
		next = 0;
	else
		next = segment + 1;
	float from = get_line_point_squaredist(route_point[segment], route_dir[segment], route_point[next], &point);
	vec3_t *route_dir2 = route_dir;
	float to = get_line_point_squaredist(route_dir2[segment], route_point[next], route_dir2[next], &point);
	if (from < 1.0f && to < 1.0f)
		return 1;
	if (from < 5.0f && to < 5.0f)
		return (int)(max_steps * 0.25f);
	if (from < 10.0f && to < 10.0f)
		return (int)(max_steps * 0.5f);
	return steps;
}
