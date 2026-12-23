// Particles and debris of projectiles, dissolving monsters and effects (0xc5fc0..0xc8ee0). The file name and all names are ours; see the header.
#include "game/menu_command.h"
#include <math.h>
#include "game/particle_system.h"
#include "game/skmod_instance.h"
#include "game/gen/game_module_t.h"
#include "pmd/engine_inline.h"
#include "p3/p3_collide.h"
#include "p3/if_decal.h"

static const char *debri_system_name = "debri_system";	// 0x16f948, read by no code; name ours

// Ours: the shape of the original macro is only known from its code.
#define MAKE_RGBA(r, g, b, a) \
	((((((unsigned char)(a) << 8) | (unsigned char)(r)) << 8 | (unsigned char)(g)) << 8) | (unsigned char)(b))

// Additive sprites fade to black, the others become transparent.
static inline unsigned long fade_color(const unsigned long &color, const float &alpha, const int &additive)
{
	unsigned long c;
	if (additive)
		c = MAKE_RGBA((unsigned char)(color >> 16) * alpha, (unsigned char)(color >> 8) * alpha, (unsigned char)color * alpha, (int)(alpha * 255.0f));
	else
		c = ((int)(alpha * 255.0f) << 24) | color;
	return c;
}

particle_system_t::particle_system_t()
{
	debris = 0;
	max_debris = 0;
	used_debris = 0;
	first_debris = 0;
	unused_debris = 0;
	debris_count = 0;
	debris_type = 0;
	debris_center.set(0.0f, 0.0f, 0.0f);
	particles = 0;
	max_particles = 0;
	used = 0;
	first = 0;
	unused = 0;
	count = 0;
	sorted = 0;
	sort = false;
	shader = 0;
	center.set(0.0f, 0.0f, 0.0f);
	sprite_width = 0.2f;
	sprite_height = 0.2f;
	oriented = false;
	color = 0xffffff;
	for (int i = 0; i < 6; i++) {
		psys_mesh_t *mesh = &meshes[i];
		mesh->used = false;
		mesh->parts = 0;
	}
	gravity.set(0.0f, -800.0f, 0.0f);
	server = 0;
	radius_squared = 1.0f;
}

// Gives back the shader, the models and the sounds.
particle_system_t::~particle_system_t()
{
	if (particles)
		mem_sys_free(particles);
	particles = 0;
	if (debris)
		mem_sys_free(debris);
	debris = 0;
	if (sorted)
		mem_sys_free(sorted);
	sorted = 0;
}

void particle_system_t::release()
{
	if (shader)
		ci_dec_refs(shader);
	shader = 0;
	for (int i = 0; i < 6; i++) {
		if (meshes[i].used) {
			if (meshes[i].item)
				skmod_free(meshes[i].item);
			meshes[i].item = 0;
			psys_mesh_part_t *part = meshes[i].parts;
			while (part) {
				if (part->data)
					mem_sys_free(part->data);
				psys_mesh_part_t *p = part;
				part = part->next;
				mem_sys_free(p);
			}
			meshes[i].used = false;
		}
	}
	sounds.release();
}

void particle_system_t::set_shader(const char *name)
{
	if (!shader)
		shader = mm_precache(name);
}

// The numbers are for full detail.
void particle_system_t::alloc(int particle_count, int debris_count)
{
	if (max_particles <= 0 && max_debris <= 0) {
		max_particles = (int)(game_module->sub_e7f40() * particle_count);
		max_debris = (int)(game_module->sub_e7f40() * debris_count);
		if (max_particles > 0) {
			particles = (psys_particle_t *)mem_sys_alloc(max_particles * sizeof(psys_particle_t));
			for (int i = 0; i < max_particles; i++) {
				particles[i].uv0.set(0.0f, 0.0f);
				particles[i].uv1.set(1.0f, 1.0f);
				particles[i].next_sprite = 0;
				particles[i].next = 0;
			}
			if (sort == true) {
				sorted = (psys_particle_t **)mem_sys_alloc(max_particles * sizeof(psys_particle_t *));
				memset(sorted, 0, max_particles * sizeof(psys_particle_t *));
			}
		}
		if (max_debris > 0)
			debris = (psys_debris_t *)mem_sys_alloc(max_debris * sizeof(psys_debris_t));
	}
}

void particle_system_t::update(entity_proc_t *server)
{
	this->server = server;
	if (server) {
		frame_time = (float)server->loc_tdelta;
		move_particles();
		move_debris();
	}
}

void particle_system_t::draw(const vec3_t &camera, bool identity)
{
	if (identity) {
		rend_push();
		rend_identity();
	}
	draw_particles();
	if (identity)
		rend_pop();
	draw_debris();
}

static int compare_depth(const void *a, const void *b)
{
	return (int)((*(psys_particle_t **)b)->depth - (*(psys_particle_t **)a)->depth);
}

void particle_system_t::draw_particles()
{
	psys_particle_t *p = first;
	if (shader) {
		if (!sort) {
			if (count > 0) {
				while (p && oriented) {
					vec3_t v;
					mult_vector_matrixf(&v, &p->velocity, rend_camera_matrix(), 1, sizeof(vec3_t), sizeof(vec3_t));
					p->rotation = (float)RAD2DEG(atan2(v[1], v[0])) - 90.0f;
					p = p->next;
				}
				rend_sprite(shader, center, 255.0f, count, first, sprite_width, sprite_height, true, -1.0f);
			}
		} else if (sorted) {
			int n = 0;
			while (p) {
				sorted[n] = p;
				mult_point_matrix_z(&p->depth, &p->pos, rend_camera_matrix(), 1, sizeof(vec3_t), sizeof(vec3_t));
				p = p->next;
				n++;
			}
			if (n) {
				qsort(sorted, n, sizeof(psys_particle_t *), compare_depth);
				n--;
				for (int i = 0; i < n; i++)
					sorted[i]->next_sprite = sorted[i + 1];
				rend_sprite(shader, center, 255.0f, n + 1, sorted[0], sprite_width, sprite_height, true, -1.0f);
			}
		}
	}
}

psys_particle_t *particle_system_t::add_particle()
{
	psys_particle_t *p = unused;
	if (p) {
		unused = p->next;
	} else {
		if (used >= max_particles)
			return 0;
		p = &particles[used++];
	}
	if (p) {
		p->rotation = 0.0f;
		p->shrink = 0.0f;
		p->spin = 0.0f;
		p->rest_rotation = 0.0f;
		p->trail = 0;
		p->stopped = false;
		p->next_sprite = first;
		p->next = first;
		first = p;
		count++;
		return p;
	}
	return 0;
}

void particle_system_t::remove_particle(psys_particle_t *p)
{
	if (p) {
		if (p == first)
			first = p->next;
		p->next_sprite = unused;
		p->next = unused;
		unused = p;
		count--;
	}
}

// Fills the way since the last call with particles.
void particle_system_t::add_trail(psys_particle_t *p)
{
	float size = p->alpha * p->size;
	vec3_t end = p->pos;
	int additive = p->additive;
	float spin = p->spin;
	vec3_t step = end - p->trail_position;
	float length = step.length();
	vec3_t position = p->trail_position;
	int n = 1 - (int)(game_module->sub_e7f40() * length * -0.2f);
	length /= n;
	step.normalize();
	step *= length;
	p->trail_position = end;
	for (int i = 0; i < n; i++) {
		psys_particle_t *q = add_particle();
		if (!q)
			break;
		q->velocity.set(0.0f, (float)(rand() % 10), 0.0f);
		q->pos = position;
		q->life = 1.0f;
		q->size = size;
		q->shrink = -0.5f;
		q->additive = additive;
		q->alpha = 1.0f;
		q->fade = 1.0f;
		q->is_trail = 1;
		q->spin = spin;
		position += step;
	}
}

// Two copies in front of a fast particle that live for one frame.
void particle_system_t::add_ghosts(psys_particle_t *p)
{
	vec3_t step = p->velocity * 0.05f;
	vec3_t position = p->pos;
	int additive = p->additive;
	float size = p->size;
	float alpha = p->alpha;
	unsigned long color = p->color;
	for (int i = 0; i < 2; i++) {
		position += step;
		psys_particle_t *q = add_particle();
		if (!q)
			break;
		q->pos = position;
		q->velocity = p->velocity;
		q->alpha = alpha;
		q->color = color;
		q->life = 0.0001f;
		q->shrink = 0.0f;
		q->gravity = false;
		q->additive = additive;
		q->fade = 0.0f;
		q->collision = PSYS_COLLIDE_NONE;
		q->is_trail = 1;
		q->size = size;
	}
}

// Moves, fades and removes the particles; also finds their center.
void particle_system_t::move_particles()
{
	if (particles) {
		psys_particle_t *p = first;
		psys_particle_t *prev = 0;
		center.set(0.0f, 0.0f, 0.0f);
		unsigned int n = 0;
		while (p) {
			p->life -= frame_time;
			if (p->life <= 0.0f) {
				psys_particle_t *next = p->next;
				remove_particle(p);
				p = next;
				if (prev) {
					prev->next = p;
					prev->next_sprite = p;
				}
			} else {
				switch (p->trail) {
				case 1:
					if (!p->is_trail) {
						p->trail_delay -= frame_time;
						if (p->trail_delay <= 0.0f) {
							p->trail_delay = 0.05f;
							add_trail(p);
						}
					}
					break;
				case 2:
					if (!p->is_trail)
						add_ghosts(p);
					break;
				}
				if (p->gravity == true)
					apply_gravity(&p->velocity);
				switch (p->collision) {
				case PSYS_COLLIDE_STOP:
					collide_stop(p);
					break;
				case PSYS_COLLIDE_BOUNCE:
					collide_bounce(p);
					break;
				case PSYS_COLLIDE_GROUND:
					collide_ground(p);
					break;
				case PSYS_COLLIDE_SPLASH:
					collide_splash(p);
					break;
				}
				p->pos += p->velocity * frame_time;
				center += p->pos;
				n++;
				add_to_bounds(p->pos);
				p->size -= p->shrink * frame_time;
				p->rotation = (float)fmod(p->spin * frame_time + p->rotation, 360.0);
				p->alpha -= p->fade * frame_time;
				if (p->alpha < 0.0f)
					p->alpha = 0.0f;
				if (p->alpha > 1.0f)
					p->alpha = 1.0f;
				p->color = fade_color(color, p->alpha, p->additive);
				prev = p;
				p = p->next;
			}
		}
		if (n > 0)
			center *= 1.0f / n;
	}
}

void particle_system_t::apply_gravity(vec3_t *velocity)
{
	*velocity += gravity * frame_time;
}

void particle_system_t::collide_stop(psys_particle_t *p)
{
	if (p) {
		vec3_t start = p->pos;
		vec3_t end = start + p->velocity * frame_time;
		vec3_t hit;
		if (phys_ray_collide(server, start, end, &hit, &stop_matcher, &coll_matcher)) {
			p->velocity.set(0.0f, 0.0f, 0.0f);
			p->gravity = false;
			p->collision = PSYS_COLLIDE_NONE;
			p->stopped = true;
		}
	}
}

void particle_system_t::collide_bounce(psys_particle_t *p)
{
	if (p) {
		vec3_t start = p->pos;
		vec3_t end = start + p->velocity * frame_time;
		vec3_t hit;
		if (phys_ray_collide(server, start, end, &hit, &stop_matcher, &coll_matcher)) {
			vec3_t normal;
			get_hit_normal(&normal);
			vec3_t v = p->velocity;
			float d = vec3_dot(normal, v * -1.0f);
			p->velocity = normal * 2.0f * d + v;
			if (p->velocity.length() > 200.0f)
				p->velocity *= 0.6f;
			else
				p->velocity *= 0.45f;
			if (p->velocity.length() < 50.0f) {
				p->velocity.set(0.0f, 0.0f, 0.0f);
				p->gravity = false;
				p->collision = PSYS_COLLIDE_NONE;
				p->stopped = true;
				p->rotation = p->rest_rotation;
				p->spin = 0.0f;
			} else {
				p->stopped = false;
				p->spin = rand() % 2160 - 1080.0f;
			}
			snd_element_t *sound = sounds.next();
			if (sound) {
				float volume = 1.0f;
				float speed = v.length();
				if (speed < 300.0f)
					volume = speed * 0.0033f;
				if (volume > 0.0f) {
					snd_volume(sound, volume);
					snd_play(sound);
				}
			}
		}
	}
}

void particle_system_t::collide_ground(psys_particle_t *p)
{
	if (p) {
		if (p->ground_state == 1) {
			vec3_t start = p->pos;
			vec3_t hit;
			vec3_t end(start[0], start[1] - 400.0f, start[2]);
			if (!phys_ray_collide(server, start, end, &hit, &stop_matcher, &coll_matcher)) {
				p->ground = end[1];
				p->ground_state = 2;
			} else {
				p->ground = hit[1];
				p->ground_state = 0;
			}
		}
		if (p->pos[1] <= p->ground) {
			p->life = 0.0f;
			p->velocity.set(0.0f, 0.0f, 0.0f);
			p->gravity = false;
			p->collision = PSYS_COLLIDE_NONE;
			p->stopped = true;
		} else {
			p->stopped = false;
		}
	}
}

void particle_system_t::collide_splash(psys_particle_t *p)
{
	if (p) {
		if (p->ground_state == 1) {
			vec3_t start = p->pos;
			vec3_t hit;
			vec3_t end(start[0], start[1] - 400.0f, start[2]);
			if (!phys_ray_collide(server, start, end, &hit, &stop_matcher, &coll_matcher)) {
				p->ground = end[1];
				p->ground_state = 2;
				p->ground_normal.set(0.0f, 1.0f, 0.0f);
			} else {
				p->ground = hit[1];
				p->ground_state = 0;
				get_hit_normal(&p->ground_normal);
			}
		}
		if (p->pos[1] <= p->ground) {
			vec3_t v = p->velocity;
			float d = vec3_dot(p->ground_normal, v * -1.0f);
			p->velocity = p->ground_normal * 2.0f * d + v;
			vec3_t dir = p->velocity;
			float speed = p->velocity.length();
			dir.normalize();
			for (int i = 0; i < 3; i++) {
				psys_particle_t *q = add_particle();
				if (!q)
					break;
				q->pos = p->pos;
				q->velocity = dir;
				vec3_t forward;
				vec3_t angles;
				forward.set(0.0f, 0.0f, 1.0f);
				angles.set(rand() % 21 - 10.0f, rand() % 21 - 10.0f, 0.0f);
				forward.rotate(angles);
				cartes_2_ypr(&angles, q->velocity);
				forward.rotate(angles);
				q->velocity = forward;
				q->velocity *= 0.01f * ((rand() % 50 + 25.0f) * speed);
				q->life = p->life;
				q->size = (p->size * 0.75f);
				q->gravity = true;
				q->additive = 0;
				q->alpha = p->alpha;
				q->collision = PSYS_COLLIDE_GROUND;
				q->ground_state = 1;
				q->shrink = 0.0f;
				q->is_trail = 0;
			}
			p->life = 0.0f;
			p->velocity.set(0.0f, 0.0f, 0.0f);
			p->collision = PSYS_COLLIDE_NONE;
			p->gravity = false;
			p->stopped = true;
		} else {
			p->stopped = false;
		}
	}
}

// Normal of the surface that the last collision test found
void particle_system_t::get_hit_normal(vec3_t *normal)
{
	const vdatalist_t *history = phys_collide_history(server);
	if (history) {
		const vdatalist_t::node_t *node = history->get_first();
		if (node) {
			const colldesc_t *desc = (const colldesc_t *)vdatalist_t::get_data(node);
			if (desc) {
				normal->set(desc->plane[0], desc->plane[1], desc->plane[2]);
				normal->normalize();
			}
		}
	}
}

void particle_system_t::add_to_bounds(const vec3_t &position)
{
	vec3_t v = position - origin;
	float d = v.length_squared();
	if (d > radius_squared)
		radius_squared = d;
}

bool particle_system_t::active()
{
	if (count > 0 || debris_count > 0)
		return true;
	return false;
}

void particle_system_t::copy_meshes()
{
	for (int i = 0; i < 6; i++) {
		if (meshes[i].used && meshes[i].item) {
			skmod_set_color(meshes[i].item, 0, color | 0xff000000);
			copy_mesh(&meshes[i]);
		}
	}
}

// Copies the geometry of all parts of a model
void particle_system_t::copy_mesh(psys_mesh_t *mesh)
{
	if (mesh && mesh->item) {
		model_inst_t *inst = (model_inst_t *)((c_item_t *)mesh->item)->get_mem_fix();
		psys_mesh_part_t *part = mesh->parts;
		int count = inst->part_count;
		for (int i = 0; i < count; i++) {
			int size = skmod_copy_mesh(mesh->item, i, 0, 0);
			if (size > 0) {
				if (!part) {
					part = (psys_mesh_part_t *)mem_sys_alloc(sizeof(psys_mesh_part_t));
					mesh->parts = part;
				} else {
					part->next = (psys_mesh_part_t *)mem_sys_alloc(sizeof(psys_mesh_part_t));
					part = part->next;
				}
				part->next = 0;
				part->index = i;
				part->vertex_count = inst->vertex_counts[i];
				part->index_count = inst->index_counts[i];
				part->size = size;
				part->data = (vec3_t *)mem_sys_alloc(size);
				part->shader = inst->shaders[i];
				skmod_copy_mesh(mesh->item, part->index, part->data, part->size);
			}
		}
		((c_item_t *)mesh->item)->unfix(1);
	}
}

psys_debris_t *particle_system_t::add_debris()
{
	psys_debris_t *d = unused_debris;
	if (d) {
		unused_debris = d->next;
	} else {
		if (used_debris >= max_debris)
			return 0;
		d = &debris[used_debris++];
	}
	if (d) {
		d->mesh = 0;
		d->next = first_debris;
		d->rotation.set(0.0f, 0.0f, 0.0f);
		d->velocity.set(0.0f, 0.0f, 0.0f);
		d->spin.set(0.0f, 0.0f, 0.0f);
		d->stopped = false;
		d->trail = 0;
		d->fade_state = 1;
		d->alpha = 1.0f;
		d->color = color | 0xff000000;
		d->fade = 0.2f;
		d->fade_delay = 4.0f;
		first_debris = d;
		debris_count++;
		return d;
	}
	return 0;
}

void particle_system_t::remove_debris(psys_debris_t *d)
{
	if (d) {
		if (d == first_debris)
			first_debris = d->next;
		d->next = unused_debris;
		unused_debris = d;
		debris_count--;
	}
}

void particle_system_t::move_debris()
{
	debris_center.set(0.0f, 0.0f, 0.0f);
	unsigned int n = 0;
	if (debris) {
		float time = (float)server->loc_time;
		float dt = (float)server->loc_tdelta;
		if (debris_type == 1) {
			move_debris_1();
			return;
		}
		psys_debris_t *d = first_debris;
		psys_debris_t *prev = 0;
		while (d) {
			d->life -= dt;
			if (d->life <= 0.0f) {
				psys_debris_t *next = d->next;
				remove_debris(d);
				d = next;
				if (prev)
					prev->next = d;
			} else {
				if (d->gravity == true)
					apply_gravity(&d->velocity);
				switch (d->collision) {
				case 0:
					{
						float step = dt * 360.0f;
						if (d->spin[0] > 0.0f) {
							d->spin[0] -= step;
							if (d->spin[0] < 0.0f)
								d->spin[0] = 0.0f;
						} else {
							d->spin[0] += step;
							if (d->spin[0] > 0.0f)
								d->spin[0] = 0.0f;
						}
						if (d->spin[1] > 0.0f) {
							d->spin[1] -= step;
							if (d->spin[1] < 0.0f)
								d->spin[1] = 0.0f;
						} else {
							d->spin[1] += step;
							if (d->spin[1] > 0.0f)
								d->spin[1] = 0.0f;
						}
						if (d->spin[2] > 0.0f) {
							d->spin[2] -= step;
							if (d->spin[2] < 0.0f)
								d->spin[2] = 0.0f;
						} else {
							d->spin[2] += step;
							if (d->spin[2] > 0.0f)
								d->spin[2] = 0.0f;
						}
					}
					break;
				case 1:
					debris_stop(d);
					break;
				case 2:
					debris_bounce(d);
					break;
				case 3:
					debris_rest(d);
					break;
				case 4:
					debris_splash(d);
					break;
				}
				d->position += d->velocity * dt;
				add_to_bounds(d->position);
				debris_center += d->position;
				n++;
				d->size -= d->shrink * dt;
				d->rotation += d->spin * dt;
				switch (d->fade_state) {
				case 1:
					d->fade_delay -= dt;
					if (d->fade_delay <= 0.0f)
						d->fade_state = 2;
					break;
				case 2:
					d->alpha -= d->fade * dt;
					if (d->alpha < 0.0f)
						d->alpha = 0.0f;
					if (d->alpha > 1.0f)
						d->alpha = 1.0f;
					d->color = fade_color(color, d->alpha, 1);
					break;
				}
				switch (d->trail) {
				case 1:
					if (time >= d->trail_time) {
						d->trail_time = time + 0.05f;
						vec3_t position = d->position;
						float size = d->size;
						float alpha = d->alpha;
						if (alpha > 0.5f) {
							psys_particle_t *q = add_particle();
							if (q) {
								q->pos = position;
								q->velocity = d->velocity * 0.25f;
								q->shrink = 0.0f;
								q->additive = 0;
								q->fade = alpha * 0.5f;
								q->life = 2.0f;
								q->gravity = true;
								q->size = size;
								q->alpha = alpha;
								q->set_collision(PSYS_COLLIDE_GROUND);
								q->is_trail = 1;
								q->color = color | 0xff000000;
								q->rotation = (float)(rand() % 360);
							}
						}
					}
					break;
				}
				prev = d;
				d = d->next;
			}
		}
		if (n > 0)
			debris_center *= 1.0f / n;
	}
}

void particle_system_t::move_debris_1()
{
	float dt = get_tdelta();
	psys_debris_t *d = first_debris;
	psys_debris_t *prev = 0;
	unsigned int n = 0;
	debris_center.set(0.0f, 0.0f, 0.0f);
	while (d) {
		d->life -= dt;
		if (d->life <= 0.0f) {
			psys_debris_t *next = d->next;
			remove_debris(d);
			d = next;
			if (prev)
				prev->next = d;
		} else {
			if (d->gravity == true)
				apply_gravity(&d->velocity);
			switch (d->collision) {
			case 1:
				debris_stop(d);
				break;
			case 2:
				debris_bounce(d);
				break;
			case 3:
				debris_rest(d);
				break;
			case 4:
				debris_splash(d);
				break;
			}
			d->position += d->velocity * dt;
			add_to_bounds(d->position);
			d->rotation += d->spin * dt;
			debris_center += d->position;
			n++;
			switch (d->fade_state) {
			case 1:
				d->fade_delay -= dt;
				if (d->fade_delay <= 0.0f)
					d->fade_state = 2;
				break;
			case 2:
				d->alpha -= d->fade * dt;
				if (d->alpha < 0.0f)
					d->alpha = 0.0f;
				if (d->alpha > 1.0f)
					d->alpha = 1.0f;
				d->color = fade_color(color, d->alpha, 1);
				break;
			}
			switch (d->trail) {
			case 2:
				if (d->alpha < 0.5f)
					electric.stop();
				electric.update(server);
				break;
			}
			prev = d;
			d = d->next;
		}
	}
	if (n > 0)
		debris_center *= 1.0f / n;
}

void particle_system_t::draw_debris()
{
	psys_debris_t *d = first_debris;
	for (int i = 0; i < 6; i++) {
		if (meshes[i].used && meshes[i].item)
			skmod_set_model_enabled(meshes[i].item, true);
	}
	while (d) {
		c_item_t *model = d->model;
		vec3_t scale(d->size, d->size, d->size);
		if (model) {
			axial_t axial;
			axial.unify();
			axial.translate(d->position);
			axial.rotate(d->rotation);
			axial.scale(scale);
			rend_push_mult(&axial.matrix, &axial.inverse);
			vec3_t camera(0.0f, 0.0f, 0.0f);
			draw_debris_mesh(d, &camera);
			switch (d->trail) {
			case 2:
				{
					model_effect_t *effect = &electric;
					effect->draw(vec3_t(0.0f, 0.0f, 0.0f), false);
				}
				break;
			}
			rend_pop();
		}
		d = d->next;
	}
}

// Draws the parts of a debris model with the texture coordinates of the model instance. Name ours; the original has no copy of its own.
static inline void draw_mesh_parts(psys_mesh_part_t *part, model_inst_t *inst, vec3_t *camera, psys_debris_t *d)
{
	vec3_t *vertices;
	vec3_t *normals;
	vec2_t *texcoords;
	unsigned short *indices;
	while (part) {
		if (part->shader && part->data && part->vertex_count <= 200) {
			vertices = part->data;
			normals = vertices + part->vertex_count;
			indices = (unsigned short *)(normals + part->vertex_count);
			texcoords = inst->texcoords[part->index];
			rend_cache_render(0x8007, 1, 0, 0.0f, G_TRIANGLE_LIST, part->shader, part->vertex_count, part->index_count, &vertices, 0, &texcoords, &normals, 0,
				indices, camera, 25.0f, d->color);
		}
		part = part->next;
	}
}

void particle_system_t::draw_debris_mesh(psys_debris_t *d, vec3_t *camera)
{
	if (d->mesh) {
		psys_mesh_part_t *part = d->mesh->parts;
		model_inst_t *inst = (model_inst_t *)d->model->get_mem_fix();
		draw_mesh_parts(part, inst, camera, d);
		if (inst)
			d->model->unfix(1);
	}
}

void particle_system_t::debris_stop(psys_debris_t *d)
{
	if (d) {
		vec3_t start = d->position;
		vec3_t end = start + d->velocity * frame_time;
		vec3_t hit;
		if (phys_ray_collide(server, start, end, &hit, &stop_matcher, &coll_matcher)) {
			const vdatalist_t::node_t *node = phys_collide_history(server)->get_first();
			if (node) {
				const colldesc_t *desc = (const colldesc_t *)vdatalist_t::get_data(node);
				if (desc && desc->entity && ((object_e *)desc->entity)->mass.physics) {
					d->velocity.set(0.0f, 0.0f, 0.0f);
					d->spin.set(0.0f, 0.0f, 0.0f);
					d->stopped = true;
				}
			}
		}
	}
}

void particle_system_t::debris_bounce(psys_debris_t *d)
{
	if (d) {
		vec3_t start = d->position;
		vec3_t end = start + d->velocity * frame_time;
		vec3_t normal;
		vec3_t offset;
		offset = start - end;
		if ((float)sqrt(offset.length_squared()) < 0.01f)
			offset.normalize();
		offset.normalize();
		start += offset;
		vec3_t hit;
		if (!phys_ray_collide(server, start, end, &hit, &stop_matcher, &coll_matcher))
			return;
		get_hit_normal(&normal);
		if (!(int)normal.length_squared())
			return;
		vec3_t v = d->velocity;
		float dot = vec3_dot(normal, v * -1.0f);
		d->velocity = normal * 2.0f * dot + v;
		if (d->velocity.length() > 200.0f)
			d->velocity *= 0.4f;
		else
			d->velocity *= 0.3f;
		if (d->gravity == true && d->velocity.length() < 50.0f) {
			d->velocity.set(0.0f, 0.0f, 0.0f);
			d->spin.set(0.0f, 0.0f, 0.0f);
			d->life += 2.0f;
			d->collision = 1;
			d->field_3d = true;
			d->stopped = true;
			d->shrink = 1.0f;
		} else {
			d->stopped = false;
		}
	}
}

void particle_system_t::debris_rest(psys_debris_t *d)
{
	if (d) {
		vec3_t start = d->position;
		vec3_t end = start + d->velocity * frame_time;
		vec3_t hit;
		if (phys_ray_collide(server, start, end, &hit, &stop_matcher, &coll_matcher) == true) {
			const vdatalist_t::node_t *node = phys_collide_history(server)->get_first();
			if (node) {
				const colldesc_t *desc = (const colldesc_t *)vdatalist_t::get_data(node);
				if (desc && desc->entity && ((object_e *)desc->entity)->mass.physics) {
					d->velocity.set(0.0f, 0.0f, 0.0f);
					d->collision = 0;
					d->gravity = false;
				}
			}
		}
	}
}

// The debris bounces, leaves a decal and throws off a few drops.
void particle_system_t::debris_splash(psys_debris_t *d)
{
	if (d) {
		vec3_t start = d->position;
		vec3_t end = start + d->velocity * frame_time;
		vec3_t behind = d->velocity;
		vec3_t normal;
		vec3_t hit;
		if (phys_ray_collide(server, start, end, &hit, &stop_matcher, &coll_matcher)) {
			get_hit_normal(&normal);
			if ((int)normal.length_squared()) {
				vec3_t v = d->velocity;
				float dot = vec3_dot(normal, v * -1.0f);
				d->velocity = normal * 2.0f * dot + v;
				if (d->velocity.length() > 200.0f)
					d->velocity *= 0.5f;
				else
					d->velocity *= 0.4f;
				float speed = d->velocity.length();
				if (speed < 70.0f) {
					end = start;
					float drop = d->velocity.length() * frame_time * -3.0f;
					end[1] += drop;
					if (phys_ray_collide(server, start, end, &hit, &stop_matcher, &coll_matcher)) {
						d->velocity.set(0.0f, 0.0f, 0.0f);
						d->life += 2.0f;
						d->shrink = 0.0f;
						d->collision = 0;
						d->gravity = false;
						if (normal[1] > 0.0f)
							d->trail = 0;
						return;
					}
				}
				if (speed > 200.0f)
					d->spin.set((float)(rand() % 720), (float)(rand() % 720), 0.0f);
				else
					d->spin.set((float)(rand() % 360), (float)(rand() % 360), 0.0f);
				if (d->decal_count < 2) {
					d->decal_count++;
					tmatcher_t matcher;
					decal_params_t params;
					game_module->sub_e7850(&params.no_decal_materials, &params.no_decal_count);
					matcher.reset_rules(false);
					matcher.deny_superset(0x100, 0x10000, false);
					matcher.deny_superset(0x100, 0x20000, false);
					matcher.accept_superset(0x100, 0, true);
					behind += d->position;
					switch (d->decal_type) {
					case 1:
						decal_place(server, d->position, behind, &matcher, decal_1.get_text(), &params, 0, -1.0f);
						break;
					case 2:
						decal_place(server, d->position, behind, &matcher, decal_2.get_text(), &params, 0, -1.0f);
						break;
					case 3:
						decal_place(server, d->position, behind, &matcher, decal_3.get_text(), &params, 0, -1.0f);
						break;
					}
				}
				for (int i = 0; i < 3; i++) {
					psys_particle_t *q = add_particle();
					if (q) {
						q->pos = d->position;
						q->velocity = d->velocity;
						q->velocity.normalize();
						vec3_t forward(0.0f, 0.0f, 1.0f);
						vec3_t angles;
						angles.set(rand() % 31 - 15.0f, rand() % 31 - 15.0f, 0.0f);
						forward.rotate(angles);
						cartes_2_ypr(&angles, q->velocity);
						forward.rotate(angles);
						q->velocity = forward;
						q->velocity *= speed * 1.25f;
						q->life = 2.0f;
						q->size = d->size;
						q->shrink = 0.0f;
						q->gravity = true;
						q->additive = 0;
						q->alpha = 1.0f;
						q->fade = 0.5f;
						q->set_collision(PSYS_COLLIDE_GROUND);
						q->is_trail = 1;
						q->rotation = (float)(rand() % 360);
					}
				}
			}
		}
	}
}
