// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_137000.h"
#include "game/gen/game_module_t.h"

void class_137000::net_send_user_state(void *a1)
{
	store_user_state(a1);
}

void class_137000::net_receive_user_state(void *a1)
{
	restore_user_state(a1);
}

void class_137000::vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5)
{
}

void class_137000::vf_104(entity_t *a1)
{
}

void class_137000::vf_106(unsigned char a1)
{
}

void class_137000::c_handler()
{
	entity_t::c_handler();
	if (field_a1c > 0) {
		field_a1c--;
	}
}

void class_137000::vf_95()
{
	field_a14 = true;
}

void class_137000::vf_96()
{
	field_a14 = false;
}

void class_137000::vf_99(camera_shot_t *a1)
{
}

const char *class_137000::vf_103(float *a1)
{
	return 0;
}

void class_137000::update_local_transforms()
{
	mass.axial.translate(mass.r_position);
	mass.axial.rotate(mass.c_rotation);
}

void class_137000::sub_8b520(class_137000 *object)
{
	if (object && !object->field_a18) {
		attached_object_t *node = (attached_object_t *)mem_sys_alloc(sizeof(attached_object_t));
		node->object = object;
		node->prev = 0;
		node->next = 0;
		if (field_a20)
			field_a20->prev = node;
		node->next = field_a20;
		field_a20 = node;
		object->field_a18 = this;
	}
}

void class_137000::sub_8b580(class_137000 *object)
{
	if (object && field_a20) {
		attached_object_t *next;
		for (attached_object_t *node = field_a20; node; node = next) {
			next = node->next;
			if (node->object == object) {
				object->field_a18 = 0;
				if (node->next)
					node->next->prev = node->prev;
				if (node->prev)
					node->prev->next = node->next;
				if (node == field_a20)
					field_a20 = node->next;
				mem_sys_free(node);
			}
		}
	}
}

vec3_t class_137000::vf_94(float *radius)
{
	*radius = mass.bsphere.radius;
	return get_world_pos();
}
