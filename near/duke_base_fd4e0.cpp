// not matched: 3 of 780 bytes. Behaviour: same instructions as the original, only base and index of an address change places
// unit: src/duke_base/classes/mover_curve_e.cpp
// before: void mover_curve_e::update_local_transforms()
void mover_curve_e::sub_fd4e0()
{
	vec3_t move;
	if (field_ce4 < 0.1f) {
		if (stop_at_point)
			active.receive(sid, uid, 0);
		sub_fd330();
		if (loop_type == 2 && field_cdc == 0) {
			move = way_point[0] - way_point[field_cd8];
			mass.r_position += move;
			set_transforms_dirty();
			sub_fd330();
			active.receive(sid, uid, 0);
		}
		point_signal.send(sid, uid, 1);
		pos_signal.send(sid, uid, field_cd8);
	} else {
		float step = (float)server->loc_tdelta * speed;
		if (field_ce4 - step < 0.0f)
			step = field_ce4;
		float t = 1.0f - (field_ce4 - step) / field_ce8;
		vec3_t from;
		vec3_t value;
		value = (way_curve[field_cd8] - way_point[field_cd8]) * way_factor[field_cd8];
		from = value;
		vec3_t to;
		to = way_curve[field_cdc] - way_point[field_cdc];
		vec3_t pos, tangent;
		smooth_curve(way_point[field_cd8], from, way_point[field_cdc], to, t, &pos, &tangent);
		pos.subm(pos, get_world_pos());
		vec3_normalize_fast(&pos, pos);
		move = pos * step;
		set_delta(move);
		quat_t q;
		q.slerp(rot_from, rot_to, t);
		mass.c_rotation = q.get_ypr();
		set_transforms_dirty();
	}
}
