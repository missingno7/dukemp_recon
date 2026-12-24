// not matched: 2 of 1227 bytes. Behaviour: same as the original, only the two factors of one product (view[0] and dir[0]) are exchanged. The references are ours
// unit: src/duke_base/classes/lens_flare_e.cpp
// before: void lens_flare_e::update_line()
P3_IF(bool, phys_ray_visible, (entity_proc_t *, const vec3_t &, const vec3_t &, tmatcher_t *));
static inline vec3_t corner(lens_flare_e *f, float x, float y)
{
	vec3_t v(f->radius * x, f->radius * y, 0.0f);
	f->mass.axial.matrix.mult_point(&v);
	return v;
}
int lens_flare_e::check_visible()
{
	vec3_t pos;
	int result;
	if (infinite) {
		rend_get_camera(&pos);
		vec3_t dir(get_world_pos() - pos);
		dir.normalize_fast();
		dir *= 100.0f;
		pos += dir;
	} else {
		pos = get_world_pos();
	}
	if (rend_sphere_visible(pos, mass.radius)) {
		vec3_t camera;
		rend_get_camera(&camera);
		bool center = phys_ray_visible(server, camera, get_world_pos(), &mass.stop_matcher);
		bool corner1 = phys_ray_visible(server, camera, corner(this, 0.707, 0.707), &mass.stop_matcher);
		bool corner2 = phys_ray_visible(server, camera, corner(this, -0.707, 0.707), &mass.stop_matcher);
		bool corner3 = phys_ray_visible(server, camera, corner(this, 0.707, -0.707), &mass.stop_matcher);
		bool corner4 = phys_ray_visible(server, camera, corner(this, -0.707, -0.707), &mass.stop_matcher);
		if (center && corner1 && corner2 && corner3 && corner4)
			result = 1;
		else if (center || corner1 || corner2 || corner3 || corner4)
			result = 2;
		else
			result = 0;
	} else {
		result = 0;
	}
	if (directional && result) {
		vec3_t dir;
		ypr_2_cartes(&dir, mass.c_rotation);
		vec3_t camera;
		rend_get_camera(&camera);
		vec3_t view;
		view = camera - get_world_pos();
		view.normalize_fast();
		view.normalize_fast();
		view.normalize_fast();
		const vec3_t &a = view;
		const vec3_t &b = dir;
		const vec3_t &c = view;
		if ((float)fabs(a[0] * b[0] + a[1] * b[1] + c[2] * dir[2]) < cos_fov)
			return 0;
		if (camera.dist_squared(mass.r_position) < camera.dist_squared(mass.r_position + dir * 200.0f))
			return 0;
	}
	return result;
}
