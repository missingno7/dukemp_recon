// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/breakable_e.h"
#include "game/map_resources.h"
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include "plugins/p3_inl.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const int def_health = 1;

evalue_def_t breakable_e::evd_health = { class_145ea0::last_evalue_def(), "health", 0, &def_health, ET_INT, 0x0, sizeof(int), -1, offsetof(breakable_e, health), -1, -1, 0, ME_INT, 0 };

bool breakable_e::vf_108()
{
	return broken.value;
}

breakable_e::breakable_e()
{
	field_b0c = 1.0f;
	health = 1;
	broken.assign(PA_output);
	broken.set_type(PT_logical);
	broken.value = 0;
	regp(&broken, "broken");
	break_.assign(PA_input);
	break_.set_type(PT_logical);
	break_.value = 0;
	regp(&break_, "break");
	type |= 4;
	mass.physics = 1;
	s_role = NET_authority;
	c_role = NET_simulated;
}

breakable_e::~breakable_e()
{
}

void breakable_e::handler()
{
	map_e::handler();
	if (break_.changed && break_.value) {
		break_.reset();
		vf_111();
	}
}

void breakable_e::init()
{
	object_e::init();
	field_b0c = (float)health;
	if (field_b0c < 0.0) {
		broken.value = 1;
	} else {
		broken.value = 0;
	}
	sub_f1400();
}

// The box around all meshes.
void breakable_e::sub_f1400()
{
	vec3_t max, min;
	min.set(KDOP_MAX, KDOP_MAX, KDOP_MAX);
	max.set(-KDOP_MAX, -KDOP_MAX, -KDOP_MAX);
	if (mesh_item) {
		const mesh_table_t *table = (const mesh_table_t *)ci_get_mem_fix(mesh_item);
		if (table) {
			for (unsigned int i = 0; i < table->count; i++) {
				const mesh_t *mesh = table->meshes[i];
				if (mesh) {
					for (unsigned int j = 0; j < mesh->vertex_count; j++) {
						if (mesh->vertices[j][0] < min[0])
							min[0] = mesh->vertices[j][0];
						if (mesh->vertices[j][0] > max[0])
							max[0] = mesh->vertices[j][0];
						if (mesh->vertices[j][1] < min[1])
							min[1] = mesh->vertices[j][1];
						if (mesh->vertices[j][1] > max[1])
							max[1] = mesh->vertices[j][1];
						if (mesh->vertices[j][2] < min[2])
							min[2] = mesh->vertices[j][2];
						if (mesh->vertices[j][2] > max[2])
							max[2] = mesh->vertices[j][2];
					}
				}
			}
			ci_unfix(mesh_item);
			mass.bbox.set(min[0], min[1], min[2], max[0], max[1], max[2]);
			mass.bbox.expand();
		}
	}
}

void breakable_e::damage(object_e *source, float amount)
{
	field_b0c -= amount;
	if (field_b0c < 0.0f && (server->flags & 8)) {
		char message = 1;
		net_send(&message, 1, true);
	}
}

void breakable_e::vf_111()
{
	if (!broken.value) {
		broken.send(sid, uid, 1);
	}
	mass.physics = 0;
}

void breakable_e::net_recv_update(bool a1)
{
	char message;
	while (net_receive(&message, 1) > 0) {
		if (message == 1 && !broken.value)
			vf_111();
	}
}

void breakable_e::draw(const vec3_t &camera)
{
	if (!vf_108()) {
		update_transforms();
		rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
		vf_106(camera);
		rend_pop();
	}
}

void breakable_e::vf_110()
{
	field_b0c = (float)health;
	broken.reset();
	break_.reset();
	broken.value = 0;
	broken.send(sid, uid, 0);
	mass.physics = 1;
}

void breakable_e::vf_109(float a1)
{
	field_b0c = (a1 + field_b0c);
	if (field_b0c > 0.0) {
		broken.value = 0;
		broken.send(sid, uid, 0);
		break_.reset();
		mass.physics = 1;
	}
}

void breakable_e::store_user_state(void *a1)
{
	int v1 = 1;
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &field_b0c, 4);
	vfs_write(a1, &mass.physics, 1);
	vfs_write(a1, &broken.value, 4);
	entity_t::store_user_state(a1);
}

void breakable_e::restore_user_state(void *a1)
{
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &field_b0c, 4);
	vfs_read(a1, &mass.physics, 1);
	vfs_read(a1, &broken.value, 4);
	entity_t::restore_user_state(a1);
}

void breakable_e::system()
{
	entity_t::system();
}
