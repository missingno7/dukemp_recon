// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/laser_e.h"
#include "game/gen/actor_player_e.h"
#include "p3/if_rend.h"
#include "p3/if_ci.h"
#include "p3/p3_containers.h"
#include <math.h>
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_laser = "laser";

static const int def_width = 2;
static const bool def_start_active = true;
static const bool def_world_collide = true;
static const bool def_actor_collide = true;
static vec3_t def_target(0.0f, 0.0f, 0.0f);

evalue_def_t laser_e::evd_start_active = { &object_e::evd_useable, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(laser_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t laser_e::evd_shader = { &laser_e::evd_start_active, "shader", 0, "", ET_FILE, 0x0, 64, -1, offsetof(laser_e, shader), -1, -1, 0, ME_STRING, (void *)".shd|/shaders/effects/" };
evalue_def_t laser_e::evd_target = { &laser_e::evd_shader, "target", 0, &def_target, ET_POINT, 0x820, sizeof(vec3_t), -1, offsetof(laser_e, target), -1, -1, 0, ME_POINT, 0 };
evalue_def_t laser_e::evd_width = { &laser_e::evd_target, "width", 0, &def_width, ET_INT, 0x0, sizeof(int), -1, offsetof(laser_e, width), -1, -1, 0, ME_INT, 0 };
evalue_def_t laser_e::evd_world_collide = { &laser_e::evd_width, "world_collide", 0, &def_world_collide, ET_BOOL, 0x0, 1, -1, offsetof(laser_e, world_collide), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t laser_e::evd_actor_collide = { &laser_e::evd_world_collide, "actor_collide", 0, &def_actor_collide, ET_BOOL, 0x0, 1, -1, offsetof(laser_e, actor_collide), -1, -1, 0, ME_BOOL, 0 };

laser_e::laser_e()
{
	type |= 0x200000;
	obstructed.assign(PA_output);
	obstructed.set_type(PT_logical);
	regp(&obstructed, "obstructed");
	world_obstructed.assign(PA_output);
	world_obstructed.set_type(PT_logical);
	regp(&world_obstructed, "world_obstructed");
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
	shader[0] = '\0';
	material = 0;
	target = def_target;
	width = 2;
	start_active = true;
	world_collide = true;
	actor_collide = true;
	points = 0;
	texcoords = 0;
	visible = true;
	target.set(0.0f, 0.0f, 0.0f);
}

laser_e::~laser_e()
{
}

void laser_e::init()
{
	object_e::init();
	material = mm_precache(shader);
	points = (vec3_t *)mem_sys_alloc(4 * sizeof(vec3_t));
	texcoords = (vec2_t *)mem_sys_alloc(4 * sizeof(vec2_t));
	indices = (unsigned short *)mem_sys_alloc(6 * sizeof(unsigned short));
	indices[0] = 0;
	indices[1] = 3;
	indices[2] = 1;
	indices[3] = 1;
	indices[4] = 3;
	indices[5] = 2;
	active.receive(sid, uid, start_active);
	vec3_mag_rgh(&mass.bsphere.radius, target);
	mass.bsphere.radius *= 1.1f;
}

void laser_e::destroy()
{
	entity_t::destroy();
	ci_dec_refs(material);
	mem_sys_free(points);
	mem_sys_free(texcoords);
	mem_sys_free(indices);
}

void laser_e::c_handler()
{
	tmatcher_t matcher;
	vec3_t from = get_world_pos();
	vec3_t to, hit;
	entity_t::c_handler();
	mass.axial.matrix.mult_point(&to, target);
	end = to;
	if (visible && active.value && (world_collide || actor_collide)) {
		if (world_collide) {
			from = to - get_world_pos();
			from.normalize();
			from += get_world_pos();
			matcher.reset_rules(false);
			matcher.accept_any(0x100, 0, true);
			if (phys_ray_collide(server, from, to, &hit, &matcher, &matcher)) {
				end = hit;
				if (!world_obstructed.value)
					world_obstructed.send(sid, uid, 1);
			} else if (world_obstructed.value) {
				world_obstructed.send(sid, uid, 0);
			}
		}
		if (actor_collide) {
			actor_player_e *player = game_module->sub_e7060(server);
			if (player && player->ray_collide(get_world_pos(), end, &hit, 0, 0, 0)) {
				if (!obstructed.value)
					obstructed.send(sid, uid, 1);
			} else if (obstructed.value) {
				obstructed.send(sid, uid, 0);
			}
		}
	}
}

void laser_e::draw(const vec3_t &view)
{
	vec3_t origin(0.0f, 0.0f, 0.0f);
	axial_t axial;
	entity_t::draw(view);
	visible = rend_sphere_visible(get_world_pos(), mass.bsphere.radius);
	if (visible && active.value && material) {
		float length = end.dist(get_world_pos());
		// the parentheses count: without them the scheduler moves two loads further down
		float half = (((float)width) * 0.5f);
		float left = (-half);
		points[0].set(left, 0.0f, 0.0f);
		points[1].set(half, 0.0f, 0.0f);
		points[2].set(half, 0.0f, length);
		points[3].set(left, 0.0f, length);
		texcoords[0].set(0.0f, 0.0f);
		texcoords[1].set(1.0f, 0.0f);
		texcoords[2].set(0.0f, length / 32.0f);
		texcoords[3].set(1.0f, length / 32.0f);
		vec3_t ypr, camera;
		cartes_2_ypr(&ypr, end - get_world_pos());
		axial.unify();
		axial.translate(get_world_pos());
		axial.rotate(ypr);
		rend_get_camera(&camera);
		axial.inverse.mult_point(&camera, camera);
		ypr[2] = 90.0f - (float)RAD2DEG(atan2(camera[1], camera[0]));
		axial.unify();
		axial.translate(get_world_pos());
		axial.rotate(ypr);
		rend_push_mult(&axial.matrix, &axial.inverse);
		rend_cache_render(0x8005, 1, 0, 0.0f, G_TRIANGLE_LIST, material, 4, 6, &points, 0, &texcoords, 0, 0, indices, &origin, length, 0xffffffff);
		rend_pop();
	}
}

void laser_e::edit_set_initial(evalue_def_t *def, int index)
{
	if (stricmp(def->name, "target") == 0)
		target = mass.r_position + vec3_t(32.0f, 32.0f, 32.0f);
}

void laser_e::store_user_state(void *file)
{
	int version = 1;
	entity_t::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &active.value, 4);
}

void laser_e::restore_user_state(void *file)
{
	entity_t::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &active.value, 4);
}



