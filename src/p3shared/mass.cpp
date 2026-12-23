// Physical state of an object. File name: ours.
#define P3_API __declspec(dllexport)
#include "p3/p3_entity.h"

mass_t::mass_t()
{
	w_position.reset();
	r_position.reset();
	o_rotation.set(vec3_t(0.0f, 1.0f, 0.0f), 0.0f);
	c_rotation.set(0.0f, 0.0f, 0.0f);
	q_rotation.set(0.0f, 1.0f, 0.0f);
	acceleration.reset();
	acked_position.reset();
	weight = 0.0f;
	volume = 0.0f;
	dimensions.set(2.0f, 2.0f, 2.0f);
	dimensions_yred = 0.0f;
	rotation_delta.set(vec3_t(0.0f, 1.0f, 0.0f), 0.0f);
	qrotation_velocity.set(vec3_t(0.0f, 1.0f, 0.0f), 0.0f);
	position_velocity.reset();
	rotation_velocity.reset();
	physics_delta.reset();
	movement_delta.reset();
	external_delta.reset();
	external_object = NULL;
	physics = 0;
	coll_exact = 0;
	coll_rough = 0;
	steady = 1;
	coll_matcher.reset_rules(true);
	stop_matcher.reset_rules(true);
	coll_imatcher.reset_rules(false);
	stop_imatcher.reset_rules(false);
	slide_hops = 3;
	stair_height = 1;
	priority = 0;
	walkable_norm.set(0.0f, 1.0f, 0.0f);
	walkable_epsi = -2.0f;
}
