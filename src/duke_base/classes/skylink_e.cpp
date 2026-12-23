// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/skylink_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include "p3/if_rend.h"
#include <string.h>

static const bool def_start_active = true;

evalue_def_t skylink_e::evd_world_name = { class_14af50::last_evalue_def(), "world_name", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(skylink_e, world_name), -1, -1, 0, ME_STRING, 0 };
evalue_def_t skylink_e::evd_portal_name = { &skylink_e::evd_world_name, "portal_name", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(skylink_e, portal_name), -1, -1, 0, ME_STRING, 0 };
evalue_def_t skylink_e::evd_start_active = { &skylink_e::evd_portal_name, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(skylink_e, start_active), -1, -1, 0, ME_BOOL, 0 };

skylink_e::skylink_e()
{
	world_name[0] = 0;
	portal_name[0] = 0;
	start_active = true;
	dest = 0;
	type &= ~0x100;
	active.assign((pin_assign_t)1);
	active.set_type((pin_type_t)0);
	regp(&active, "active");
	have_pre_draw = 1;
}

evalue_def_t *skylink_e::get_evalue_root()
{
	return &evd_start_active;
}

const char *skylink_e::get_classname()
{
	return "skylink";
}

void skylink_e::destroy()
{
	if (world_server) {
		world_server->unlock();
		spawn_game_world_free(world_server);
	}
}

void skylink_e::draw_portals(const vec3_t &pos, bool mirrored)
{
	pre_draw();
	if (dest && active.value) {
		vec3_t camera;
		update_transforms();
		dest->update_transforms();
		rend_get_camera(&camera);
		field_1310.unify();
		vec3_t origin(0.0f, 0.0f, 0.0f);
		dest->retransform(&field_1310);
		mult_point_matrixf(&origin, &origin, &field_1310.inverse, 1, sizeof(vec3_t), sizeof(vec3_t));
		rend_push_mult(&field_1310.matrix, &field_1310.inverse);
		rend_translate(camera);
		vec3_t forward(0.0f, 0.0f, 1.0f);
		vec3_t direction;
		mult_vector_matrix(&direction, &forward, &dest->mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		cartes_2_ypr(&direction, direction);
		rend_rotate(direction);
		spawn_draw_server(dest->server, origin);
		rend_cache_flush();
		rend_props_flush();
		rend_clear(2, 0);
		rend_pop();
	}
}

void skylink_e::pre_init()
{
	object_e::pre_init();
	active.receive(sid, uid, start_active);
}

void skylink_e::pre_draw()
{
	entity_t::pre_draw();
	if (!dest && world_name[0]) {
		world_server = spawn_game_world_alloc(world_name);
		if (world_server) {
			world_server->lock();
			world_server->field_478_0 = 0;
			spawn_search("s=%d?t=%d", sid = world_server->sid, 0x10000);
			dest = (entry_point_e *)spawn_search_get();
			while (dest && stricmp(dest->name, portal_name))
				dest = (entry_point_e *)spawn_search_get();
			spawn_search_stop();
			world_server->flags |= 2;
		} else {
			world_name[0] = 0;
		}
	}
}
