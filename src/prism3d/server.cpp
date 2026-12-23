// World of the program (0x9e00-0xbdd1). File name and most names: ours (see srv.h).
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include <malloc.h>
#include <new.h>
#include <stdlib.h>
#include <string.h>
#include "prism3d/srv.h"
#include "prism3d/spawn.h"
#include "prism3d/new.h"
#include "prism3d/physics.h"
#include "prism3d/rend.h"
#include "prism3d/sys.h"
#include "prism3d/vfs.h"
#include "p3/p3_entities.h"
#include "p3/p3_system.h"

vfs_file *vfs_open_net(entity_proc_t *world);
void vfs_close_net(vfs_file *f);

#define NET_BUF_SIZE 0x4000

// First byte of a packet. Names: ours.
enum {
	MSG_UPDATE,            // values of the pins of an entity
	MSG_CONNECT,           // client -> server
	MSG_CONNECT_ACK,
	MSG_SPAWN,             // client -> server
	MSG_SPAWN_ACK,
	MSG_DISCONNECT,        // client -> server
	MSG_DISCONNECT_ACK,
	MSG_STATE,
	MSG_USER_STATE,
	MSG_CREATE,
	MSG_CREATED,
	MSG_KILL
};

// Values in packets and files are little-endian: nothing to do on this machine. Names: ours; the code shows one copy of each value.
static inline int little_long(int v)
{
	return v;
}

static inline unsigned short little_short(unsigned short v)
{
	return v;
}

static char rcv_buf[NET_BUF_SIZE];
static char send_buffer[NET_BUF_SIZE];
static unsigned int recv_size;
static unsigned int send_size;
static unsigned int recv_pos;
static int sid_counter;

server_t::server_t()
{
	unk_d0 = 0;
	priority = 10;
	world = 0;
	sid = sid_counter++;
	flag_1 = 0;
	announced = 1;
	frame_time = 0.0f;
	listener = 0;
	server = 0;
	client = 0;
	demo = 0;
	playback = 0;
	vptrlist_t::init_mm_only(256, &vis_mm);
	next_request = 0;
	vdatalist_t::init_mm_only(sizeof(spawn_request_t), 16, &request_mm);
	requests.init_mm(&request_mm);
	physics = new physics_t;
	listener = net_socket_alloc();
	listener->open(NET_ANY);
	file = vfs_open_net(this);
}

server_t::~server_t()
{
	vfs_close_net(file);
	delete physics;
	if (server) {
		net_socket_free(server);
		server = 0;
	}
	if (client) {
		net_socket_free(client);
		client = 0;
	}
	if (listener) {
		net_socket_free(listener);
		listener = 0;
	}
}

bool server_t::spawn_world(const char *name)
{
	char path[256];

	set_name(name);
	strcpy(map, this->name);
	v_snprintf(path, sizeof(path), "maps/%s/world.scr", name);
	world = (world_e *)srv_spawn_script(this, path, name);
	if (world && world->alive()) {
		world->refs++;
		frame();
		is_server = 1;
		return true;
	}
	world = 0;
	error("<srv> unable to spawn world '%s'", name);
	signal(GSIG_term);
	return false;
}

void server_t::entity_enter(entity_t *e)
{
	if (e->parent_type(1))
		physics->insert((object_e *)e);
	entity_proc_t::entity_enter(e);
}

void server_t::entity_remove(entity_t *e)
{
	if (e->parent_type(1))
		physics->remove((object_e *)e);
	entity_proc_t::entity_remove(e);
}

void server_t::system()
{
	if (pending_signal == GSIG_term && world) {
		world->refs--;
		world = 0;
	}
	entity_proc_t::system();
}

void server_t::handler()
{
	vprocess_t::handler();
	if (!pending_signal) {
		vptrlist_t::node_t *node;

		if (demo) {
			float delta = loc_tdelta;
			spawn_get_iface(NET_FILE)->ioctl(NET_ADD_TIME, &delta);
		}
		receive();
		for (node = active.get_first(); node; node = node->next) {
			entity_t *e = (entity_t *)node->ptr;
			if (e->alive()) {
				e->handler();
				if (is_server)
					e->s_handler();
				e->pin_io();
			}
		}
		send_updates();
		receive();
		for (node = active.get_first(); node; node = node->next) {
			entity_t *e = (entity_t *)node->ptr;
			if (flag_2 && e->alive())
				e->c_handler();
		}
	}
	float left = frame_time - loc_tdelta;
	frame_time = left + 1.0f / 60.0f;
	if (!pending_signal)
		run_physics();
}

void server_t::run_physics()
{
	object_e *o;

	spawn_search("s=%d?t=%d", sid, 1);
	while ((o = (object_e *)spawn_search_get()) != 0) {
		vec3_t v;

		o->physics();
		o->force_process(loc_tdelta);
		o->accel_table.eval(&o->mass.movement_delta, &v);
		o->accel_table.flush();
	}
	spawn_search_stop();
	spawn_search("s=%d?t=%d", sid, 1);
	while ((o = (object_e *)spawn_search_get()) != 0) {
		if (o->have_physics_correction)
			o->physics_correction();
	}
	spawn_search_stop();
	physics->process(loc_tdelta);
}

void server_t::draw(const vec3_t *eye, const vec3_t *)
{
	if (flag_1) {
		vptrlist_t::node_t *node;

		rend_set_time(loc_time);
		for (node = roots.get_first(); node; node = node->next) {
			object_e *o = (object_e *)node->ptr;
			if (o->parent_type(0x800100) && o->alive())
				o->draw_portals(*eye, true);
		}
		for (node = active.get_first(); node; node = node->next) {
			entity_t *e = (entity_t *)node->ptr;
			if (e->have_pre_draw && e->alive())
				e->pre_draw();
		}
		for (node = active.get_first(); node; node = node->next) {
			object_e *o = (object_e *)node->ptr;
			if (o->parent_type(1) && o->alive() && !o->use_vis)
				o->draw(*eye);
		}
		world->vis_draw(*eye);
		rend_cache_flush();
		rend_props_flush();
	}
}

void server_t::frame()
{
	sys_frame();
}

void server_t::vis_insert(entity_t *e)
{
	((object_e *)e)->vis_sectors.init_mm(&vis_mm);
	world->vis_insert((object_e *)e);
}

void server_t::vis_remove(entity_t *e)
{
	world->vis_remove((object_e *)e);
}

void server_t::vis_update(entity_t *e)
{
	world->vis_remove((object_e *)e);
	world->vis_insert((object_e *)e);
}

// The entity and all below it that exist on both sides.
vptrlist_t *server_t::make_replication_list(entity_t *root)
{
	if (root->c_role <= NET_dumb)
		return 0;
	vptrlist_t *l = (vptrlist_t *)vdatalist_t::get_data(data_list.append());
	new (l) vptrlist_t;
	l->init_mm(&list_mm);
	l->insert(root);
	root->refs++;
	for (vptrlist_t::node_t *node = l->get_first(); node; node = node->next) {
		for (entity_t *e = (entity_t *)((entity_t *)node->ptr)->child_list; e; e = (entity_t *)e->next_in_context) {
			if (e->c_role > NET_dumb) {
				l->append(e);
				e->refs++;
			}
		}
	}
	return l;
}

void server_t::free_replication_list(vptrlist_t *l)
{
	for (vptrlist_t::node_t *node = l->get_first(); node; node = node->next)
		((entity_t *)node->ptr)->refs--;
	l->remove_all();
	data_list.remove_pos(data_list.find_data(l));
}

int server_t::net_receive(void *data, unsigned int size)
{
	unsigned int n = recv_size - recv_pos;

	if (size < n)
		n = size;
	if (n) {
		memcpy(data, rcv_buf + recv_pos, n);
		recv_pos += n;
		return n;
	}
	return -1;
}

int server_t::net_send(const void *data, unsigned int size)
{
	unsigned int n = NET_BUF_SIZE - send_size;

	if (size < n)
		n = size;
	if (n) {
		memcpy(send_buffer + send_size, data, n);
		send_size += n;
		return n;
	}
	return -1;
}

void server_t::send_latch(entity_t *e)
{
	unsigned char type = MSG_UPDATE;

	if (client) {
		int uid = e->uid;
		unsigned int count, n, i;
		net_vec_t *v;
		vdatalist_t::node_t *node;

		e->net_send_update();
		count = e->reliable_latch.get_count();
		if (count > 0) {
			n = count + 2;
			v = (net_vec_t *)_alloca(n * sizeof(net_vec_t));
			v[0].base = &type;
			v[0].size = 1;
			v[1].base = &uid;
			v[1].size = 4;
			i = 0;
			for (node = e->reliable_latch.get_first(); node; node = node->next, i++) {
				latch_t *l = (latch_t *)vdatalist_t::get_data(node);
				v[i + 2].base = l->data;
				v[i + 2].size = l->size;
			}
			client->send(v, n, true);
			if (demo)
				demo->send(v, n, true);
			e->reliable_latch.remove_all();
		}
		count = e->unreliable_latch.get_count();
		if (count > 0) {
			n = count + 2;
			v = (net_vec_t *)_alloca(n * sizeof(net_vec_t));
			v[0].base = &type;
			v[0].size = 1;
			v[1].base = &uid;
			v[1].size = 4;
			i = 0;
			for (node = e->unreliable_latch.get_first(); node; node = node->next, i++) {
				latch_t *l = (latch_t *)vdatalist_t::get_data(node);
				v[i + 2].base = l->data;
				v[i + 2].size = l->size;
			}
			client->send(v, n, false);
			if (demo)
				demo->send(v, n, false);
			e->unreliable_latch.remove_all();
		}
	} else {
		e->reliable_latch.remove_all();
		e->unreliable_latch.remove_all();
	}
}

void server_t::send_updates()
{
	for (vptrlist_t::node_t *node = active.get_first(); node; node = node->next) {
		entity_t *e = (entity_t *)node->ptr;
		if (e->alive() && e->c_role > NET_dumb && e->s_role > NET_dumb)
			send_latch(e);
	}
	net_flush();
}

// Packets of the server, at the client.
void server_t::read_client_socket(net_socket_t *s)
{
	bool reliable = true;
	int n;

	for (;;) {
		while ((n = s->pending(reliable)) > 0) {
			unsigned char type;

			s->receive(rcv_buf, n, reliable);
			recv_pos = 0;
			recv_size = n;
			net_receive(&type, 1);
			switch (type) {
			case MSG_UPDATE: {
				int uid;
				net_receive(&uid, 4);
				entity_t *e = (entity_t *)uids->get_data(uid);
				if (e)
					e->net_recv_update(reliable);
				break;
			}
			case MSG_STATE: {
				int uid;
				net_receive(&uid, 4);
				entity_t *e = (entity_t *)uids->get_data(uid);
				e->net_receive_state(file);
				e->do_init();
				break;
			}
			case MSG_USER_STATE: {
				int uid;
				net_receive(&uid, 4);
				entity_t *e = (entity_t *)uids->get_data(uid);
				e->net_receive_user_state(file);
				break;
			}
			case MSG_CREATE: {
				int uid, owner;
				unsigned char len;
				net_receive(&uid, 4);
				net_receive(&owner, 4);
				net_receive(&len, 1);
				char *cls = (char *)_alloca(len + 1);
				net_receive(cls, len);
				cls[len] = '\0';
				entity_t *e = ent_spawn(cls);
				entity_register(e, uid);
				e->replicated = 1;
				if (owner != -1) {
					e->owner = (entity_t *)uids->get_data(uid);
				} else {
					make_root(e, 0);
				}
				entity_enter(e);
				e->post_construct();
				break;
			}
			case MSG_CREATED: {
				int uid;
				net_receive(&uid, 4);
				entity_t *e = (entity_t *)uids->get_data(uid);
				e->client_init();
				break;
			}
			case MSG_KILL: {
				int uid;
				net_receive(&uid, 4);
				entity_t *e = (entity_t *)uids->get_data(uid);
				kill(e);
				break;
			}
			case MSG_CONNECT_ACK:
				message("received connection ACK ... setting server valid flag");
				flag_0 = 1;
				flag_1 = 1;
				flag_2 = 1;
				break;
			case MSG_DISCONNECT_ACK:
				message("received disconnect...");
				flag_0 = 0;
				flag_1 = 0;
				flag_2 = 0;
				break;
			case MSG_SPAWN_ACK: {
				unsigned char id;
				int uid;
				spawn_request_t *r = 0;
				message("spawn ACK received");
				net_receive(&id, 1);
				net_receive(&uid, 4);
				entity_t *e = (entity_t *)uids->get_data(uid);
				for (vdatalist_t::node_t *node = requests.get_first(); node; node = node->next) {
					r = (spawn_request_t *)vdatalist_t::get_data(node);
					if (r->id == id)
						break;
				}
				message("entity found");
				r->entity = e;
				break;
			}
			}
		}
		if (!reliable)
			break;
		reliable = false;
	}
}

// Packets of the clients, at the server.
void server_t::read_server_socket(net_socket_t *s)
{
	bool reliable = true;
	int n;

	for (;;) {
		while ((n = s->pending(reliable)) > 0) {
			unsigned char type;
			unsigned short port;
			net_addr_t *from;

			s->receive(rcv_buf, n, &port, &from, reliable);
			recv_pos = 0;
			recv_size = n;
			net_receive(&type, 1);
			switch (type) {
			case MSG_DISCONNECT: {
				unsigned char reply = MSG_DISCONNECT_ACK;
				net_vec_t v = { &reply, 1 };
				s->send(&v, 1, true, port, from);
				message("received client disconnect request...");
				client->close();
				net_socket_free(client);
				client = 0;
				break;
			}
			case MSG_SPAWN: {
				unsigned char script_len, name_len, reply;
				spawn_request_t r;
				int uid;
				net_receive(&r.id, 1);
				net_receive(&script_len, 1);
				net_receive(&name_len, 1);
				net_receive(r.script, script_len);
				net_receive(r.name, name_len);
				r.script[script_len] = '\0';
				r.name[name_len] = '\0';
				message("got spawn request (%s:%s) (loop:%d)", r.script, r.name, port);
				entity_t *e = srv_spawn_script(this, r.script, r.name);
				reply = MSG_SPAWN_ACK;
				uid = e->uid;
				net_vec_t v[3] = { { &reply, 1 }, { &r.id, 1 }, { &uid, 4 } };
				s->send(v, 3, true, port, from);
				break;
			}
			case MSG_CONNECT: {
				unsigned char reply;
				message("accepting connection request from (loop:%d)", port);
				client = net_socket_alloc();
				client->open(NET_ANY);
				client->connect(port);
				client->set_addr(from);
				unsigned short id = client->id;
				reply = MSG_CONNECT_ACK;
				net_vec_t v[2] = { { &reply, 1 }, { &id, 2 } };
				client->send(v, 2, reliable);
				break;
			}
			}
			from->release();
		}
		if (!reliable)
			break;
		reliable = false;
	}
}

void server_t::receive()
{
	net_poll();
	if (server)
		read_client_socket(server);
	if (demo)
		read_client_socket(demo);
	if (listener)
		read_server_socket(listener);
}

void server_t::connect(net_addr_t *a, unsigned short port)
{
	message("connecting to (%s:%s:%d)", net_addr_type(a), net_addr_str(a), port);
	server = net_socket_alloc();
	server->open(NET_ANY);
	server->connect(port);
	server->set_addr(a);
	message("socket connected ...");
	unsigned char type = MSG_CONNECT;
	net_vec_t v = { &type, 1 };
	server->send(&v, 1, true);
}

void server_t::disconnect()
{
	message("disconnecting from (%s:%s)", net_addr_type(server->addr), net_addr_str(server->addr));
	unsigned char type = MSG_DISCONNECT;
	net_vec_t v = { &type, 1 };
	server->send(&v, 1, true);
	server->close();
	net_socket_free(server);
	server = 0;
}

void *server_t::spawn_request(const char *script, const char *name)
{
	vdatalist_t::node_t *node = requests.append();
	unsigned char type, script_len, name_len;

	lock();
	spawn_request_t *r = (spawn_request_t *)vdatalist_t::get_data(node);
	v_strncpy0(r->script, script, sizeof(r->script));
	v_strncpy0(r->name, name, sizeof(r->name));
	r->id = next_request;
	next_request++;
	r->entity = 0;
	script_len = strlen(r->script);
	name_len = strlen(r->name);
	type = MSG_SPAWN;
	net_vec_t v[6] = {
		{ &type, 1 },
		{ &r->id, 1 },
		{ &script_len, 1 },
		{ &name_len, 1 },
		{ r->script, script_len },
		{ r->name, name_len }
	};
	server->send(v, 6, true);
	return node;
}

entity_t *server_t::spawn_confirm(void *request)
{
	vdatalist_t::node_t *node = (vdatalist_t::node_t *)request;
	entity_t *e = ((spawn_request_t *)vdatalist_t::get_data(node))->entity;

	if (e) {
		requests.remove_pos(node);
		unlock();
	}
	return e;
}

void server_t::dm_store_sethandle(void *h)
{
	if (h) {
		net_if_t *n = spawn_get_iface(NET_FILE);
		n->open();
		net_addr_t *a = n->addr_alloc();
		n->set_addr(a, (const char *)h, 1);
		n->bind(a);
		n->ioctl(NET_RESET_TIME, 0);
		demo = net_socket_alloc();
		demo->set_addr(a);
		demo->open(NET_FILE_PORT);
		demo->connect(NET_FILE_PORT);
		demo->handle = h;
		a->release();
	} else {
		unsigned char type = MSG_DISCONNECT_ACK;
		net_vec_t v[2];
		v[0].base = &type;
		v[0].size = 1;
		demo->send(v, 1, true);
		demo->close();
		net_socket_free(demo);
		demo = 0;
		spawn_get_iface(NET_FILE)->close();
	}
}

void server_t::dm_play_sethandle(void *h)
{
	if (h) {
		net_if_t *n = spawn_get_iface(NET_FILE);
		net_addr_t *a = n->addr_alloc();
		n->open();
		n->set_addr(a, (const char *)h, 0);
		n->bind(a);
		n->ioctl(NET_RESET_TIME, 0);
		demo = net_socket_alloc();
		demo->set_addr(a);
		demo->open(NET_FILE_PORT);
		demo->connect(NET_FILE_PORT);
		demo->handle = h;
		a->release();
	} else {
		demo->close();
		net_socket_free(demo);
		demo = 0;
		spawn_get_iface(NET_FILE)->close();
	}
	playback = h;
}

void *server_t::dm_gethandle()
{
	if (demo)
		return demo->handle;
	return 0;
}

void server_t::replicate(entity_t *root)
{
	if (is_server && demo) {
		vptrlist_t *l = make_replication_list(root);

		if (l) {
			for (vptrlist_t::node_t *node = l->get_first(); node; node = node->next) {
				entity_t *e = (entity_t *)node->ptr;
				unsigned char user_type = MSG_USER_STATE;
				unsigned char state_type = MSG_STATE;
				unsigned char type = MSG_CREATE;
				unsigned char len;
				int uid, owner;

				e->srv_replicated = 1;
				uid = e->uid;
				owner = little_long(e->owner ? ((entity_t *)e->owner)->uid : -1);
				len = strlen(e->get_classname());
				net_vec_t v[5];
				v[0].base = &type;
				v[0].size = 1;
				v[1].base = &uid;
				v[1].size = 4;
				v[2].base = &owner;
				v[2].size = 4;
				v[3].base = &len;
				v[3].size = 1;
				v[4].base = e->get_classname();
				v[4].size = len;
				demo->send(v, 5, true);
				send_size = 0;
				e->net_send_state(file);
				if (send_size > 0) {
					net_vec_t *s = (net_vec_t *)_alloca(3 * sizeof(net_vec_t));
					s[0].base = &state_type;
					s[0].size = 1;
					s[1].base = &uid;
					s[1].size = 4;
					s[2].base = send_buffer;
					s[2].size = send_size;
					demo->send(s, 3, true);
				}
				send_size = 0;
				e->net_send_user_state(file);
				if (send_size > 0) {
					net_vec_t *s = (net_vec_t *)_alloca(3 * sizeof(net_vec_t));
					s[0].base = &user_type;
					s[0].size = 1;
					s[1].base = &uid;
					s[1].size = 4;
					s[2].base = send_buffer;
					s[2].size = send_size;
					demo->send(s, 3, true);
				}
			}
			{
				unsigned char type = MSG_CREATED;
				int uid = root->uid;
				net_vec_t v[2] = { { &type, 1 }, { &uid, 4 } };
				demo->send(v, 2, true);
			}
			free_replication_list(l);
		}
	}
}

void server_t::kill(entity_t *e)
{
	unsigned char type = MSG_KILL;

	if (!e->pending_signal) {
		if (is_server && demo && e->srv_replicated) {
			int uid = e->uid;
			net_vec_t v[3];
			v[0].base = &type;
			v[0].size = 1;
			v[1].base = &uid;
			v[1].size = 4;
			demo->send(v, 2, true);
		}
		entity_proc_t::kill(e);
	}
}

// The entity and all its owners are stored in saved games.
static inline bool is_storeable(entity_t *e)
{
	for (; e; e = (entity_t *)e->owner) {
		if (!e->storeable_state)
			return false;
	}
	return true;
}

void server_t::gs_store(void *f)
{
	int tid = 0;
	int id, owner, uid;
	unsigned short len, n;
	vptrlist_t::node_t *node;
	entity_t *e;

	len = strlen(name);
	n = little_short(len);
	vfs_write(f, &n, 2);
	vfs_write(f, name, len);
	vfs_write(f, &loc_time, 8);
	vfs_write(f, &loc_ltime, 8);
	vfs_write(f, &loc_systime, 8);
	vfs_write(f, &loc_tdelta, 8);
	for (node = roots.get_first(); node; node = node->next) {
		e = (entity_t *)node->ptr;
		if (is_storeable(e)) {
			for (e = e->make_llist(); e; e = e->llist)
				e->tid = tid++;
		}
	}
	id = little_long(world->tid);
	vfs_write(f, &id, 4);
	for (node = roots.get_first(); node; node = node->next) {
		e = (entity_t *)node->ptr;
		if (is_storeable(e)) {
			for (e = e->make_llist(); e; e = e->llist) {
				bool iter;

				uid = little_long(e->uid);
				id = little_long(e->tid);
				owner = little_long(e->owner ? ((entity_t *)e->owner)->tid : -1);
				vfs_write(f, &id, 4);
				vfs_write(f, &owner, 4);
				vfs_write(f, &uid, 4);
				const char *cls = e->get_classname();
				unsigned char cls_len = strlen(cls);
				vfs_write(f, &cls_len, 1);
				vfs_write(f, cls, cls_len);
				e->store_state(f);
				for (pin_t *pin = e->next_pin(0, &iter); pin; pin = e->next_pin(pin, &iter)) {
					int value = little_long(pin->value);
					vfs_write(f, &value, 4);
					int changed = little_long(pin->changed);
					vfs_write(f, &changed, 4);
					switch (pin->assignment) {
					case PA_input:
						continue;
					case PA_output:
						unsigned short dest_n;
						for (wire_t *w = pin->wires; w; w = w->next) {
							unsigned short dest_len = strlen(w->dest_name);
							dest_n = little_short(dest_len);
							vfs_write(f, &dest_n, 2);
							vfs_write(f, w->dest_name, dest_len);
						}
						dest_n = 0;
						vfs_write(f, &dest_n, 2);
						break;
					}
				}
			}
			uid = -1;
			vfs_write(f, &uid, 4);
		}
	}
	uid = -1;
	vfs_write(f, &uid, 4);
	for (node = roots.get_first(); node; node = node->next) {
		e = (entity_t *)node->ptr;
		if (is_storeable(e)) {
			for (e = e->make_llist(); e; e = e->llist) {
				id = little_long(e->tid);
				vfs_write(f, &id, 4);
				e->store_user_state(f);
			}
		}
	}
	uid = -1;
	vfs_write(f, &uid, 4);
}

static inline entity_t *find_tid(int sid, int tid)
{
	entity_t *e;

	spawn_search("s=%d", sid);
	for (e = spawn_search_get(); e; e = spawn_search_get()) {
		if (e->tid == tid)
			break;
	}
	spawn_search_stop();
	return e;
}

void server_t::gs_restore(void *f)
{
	int v, tid, world_tid;
	unsigned short file_len, len;
	unsigned char cls_len;
	vptrlist_t::node_t *node;

	lock();
	vfs_read(f, &file_len, 2);
	len = little_short(file_len);
	vfs_read(f, name, len);
	name[len] = '\0';
	vfs_read(f, &loc_time, 8);
	vfs_read(f, &loc_ltime, 8);
	vfs_read(f, &loc_systime, 8);
	vfs_read(f, &loc_tdelta, 8);
	vfs_read(f, &v, 4);
	world_tid = little_long(v);
	vfs_read(f, &v, 4);
	tid = little_long(v);
	while (tid != -1) {
		bool root = true;

		while (tid != -1) {
			char cls[256];
			bool iter;
			int file_owner, file_uid, owner, uid;

			vfs_read(f, &file_owner, 4);
			owner = little_long(file_owner);
			vfs_read(f, &file_uid, 4);
			uid = little_long(file_uid);
			vfs_read(f, &cls_len, 1);
			vfs_read(f, cls, cls_len);
			cls[cls_len] = '\0';
			entity_t *e = ent_spawn(cls);
			if (uid >= 0)
				entity_register(e, uid);
			e->tid = tid;
			entity_enter(e);
			e->post_construct();
			if (root) {
				make_root(e, 0);
				if (owner != -1)
					find_tid(sid, owner)->possess(e);
			} else
				find_tid(sid, owner)->add_child(e);
			e->restore_state(f);
			for (pin_t *pin = e->next_pin(0, &iter); pin; pin = e->next_pin(pin, &iter)) {
				int value, changed;

				vfs_read(f, &value, 4);
				vfs_read(f, &changed, 4);
				pin->value = little_short(value);
				pin->changed = little_short(changed);
				switch (pin->assignment) {
				case PA_input:
					continue;
				case PA_output:
					unsigned short n;
					vfs_read(f, &n, 2);
					while (n) {
						char dest[256];
						unsigned short dest_len = little_short(n);
						vfs_read(f, dest, dest_len);
						dest[dest_len] = '\0';
						pin->connect(dest);
						vfs_read(f, &n, 2);
					}
					break;
				}
			}
			vfs_read(f, &v, 4);
			tid = little_long(v);
			root = false;
		}
		vfs_read(f, &v, 4);
		tid = little_long(v);
	}
	entity_t **list = (entity_t **)_alloca(roots.get_count() * sizeof(entity_t *));
	unsigned int count = 0, i;
	for (node = roots.get_first(); node; node = node->next)
		list[count++] = (entity_t *)node->ptr;
	entity_t **p = list;
	for (i = 0; i < count; i++) {
		entity_t *e = *p++;
		entity_base_t *owner = e->owner;

		e->owner = 0;
		e->do_init();
		e->owner = owner;
		for (e = e->make_llist(); e; e = e->llist)
			e->client_init();
	}
	spawn_search("s=%d", sid);
	for (world = (world_e *)spawn_search_get(); world; world = (world_e *)spawn_search_get()) {
		if (world->tid == world_tid)
			break;
	}
	spawn_search_stop();
	world->refs++;
	vfs_read(f, &v, 4);
	tid = little_long(v);
	while (tid != -1) {
		find_tid(sid, tid)->restore_user_state(f);
		vfs_read(f, &v, 4);
		tid = little_long(v);
	}
	flag_1 = 1;
	strcpy(map, name);
}
