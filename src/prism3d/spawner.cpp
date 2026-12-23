// Spawn process (0xbde0-0xd23c): servers, worlds, connections, search for entities. File name: ours.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include <string.h>
#include "prism3d/spawn.h"
#include "prism3d/cmd.h"
#include "prism3d/new.h"
#include "prism3d/process.h"
#include "prism3d/srv.h"
#include "prism3d/sys.h"
#include "p3/p3_asm.h"
#include "p3/p3_system.h"

void wm_init();
void wm_process_input();

// First byte of a packet between computers that look for each other. Names: ours.
enum {
	MASTER_CONNECT,        // -> server
	MASTER_CONNECT_ACK,
	MASTER_GET_LIST,       // -> server
	MASTER_LIST
};

// Search for entities. The pattern consists of parts "letter=value" with '?' between them.
struct search_t {  // size 0x64
	bool by_uid;
	bool by_type;              // 0x1
	bool by_type_user;         // 0x2
	bool by_name;              // 0x3
	int uid;                   // 0x4
	unsigned int type;         // 0x8
	unsigned int type_user;    // 0xc
	entity_proc_t *world;      // 0x10
	int type_user_mode;        // 0x14
	char name[64];             // 0x18
	unsigned int name_hash;    // 0x58
	vptrlist_t *list;          // 0x5c
	vptrlist_t::node_t *node;  // 0x60
};

#define SEARCHES 8

static cvar_t net_ping_interval = { "net_ping_interval", "1" };
static cvar_t net_tick = { "net_tick", "0.03", 1, 0, true };

static search_t searches[SEARCHES];
static int search_count;

spawner_t::spawner_t()
{
	net_if_t *n;

	set_name("spawner");
	priority = 0;
	listener = 0;
	master = 0;
	time = 0.0f;
	servers = 0;
	game_proc = 0;
	is_connected = 0;
	is_updated = 0;
	memset(ifs, 0, sizeof(ifs));
	cvar_register_variable(&net_ping_interval, false);
	cvar_register_variable(&net_tick, false);
	wm_init();
	vdatalist_t::init_mm_only(sizeof(master_entry_t), 16, &master_mm);
	master_list.init_mm(&master_mm);
	n = net_if_create(NET_LOOP);
	ifs[NET_LOOP] = n;
	if (n) {
		n->open();
		net_addr_t *a = n->addr_alloc();
		n->set_addr(a, "any", 0);
		n->bind(a);
		net_if_attach(n);
		a->release();
	}
	ifs[NET_FILE] = net_if_create(NET_FILE);
	net_if_attach(ifs[NET_FILE]);
	net_port_reserve(NET_FILE_PORT, true);
	listener = net_socket_alloc();
	listener->open(0);
}

spawner_t::~spawner_t()
{
	net_if_t *n;

	master_list.remove_all();
	if (listener)
		net_socket_free(listener);
	if (master)
		net_socket_free(master);
	n = ifs[NET_LOOP];
	if (n) {
		net_if_detach(n);
		n->close();
		net_if_destroy(n);
	}
	n = ifs[NET_FILE];
	if (n) {
		net_if_detach(n);
		net_if_destroy(n);
	}
}

void spawner_t::answer_searches()
{
	bool reliable = true;
	int n;

	for (;;) {
		while ((n = listener->pending(reliable) > 0) != 0) {
			char buf[0x10000];
			unsigned short port;
			net_addr_t *from;
			int i;
			net_vec_t v[16];

			listener->receive(buf, n, &port, &from, reliable);
			const char *p = buf;
			for (i = 0; i < n; i = p - buf) {
				unsigned char type = *p++;
				switch (type) {
				case MASTER_GET_LIST: {
					unsigned char lens[256];
					unsigned short ports[256];
					const char *names[256];
					unsigned char count = 0;
					unsigned int j;

					for (entity_proc_t *w = servers; w; w = w->next) {
						if (!w->pending_signal && w->sid >= 0 && ((server_t *)w)->announced) {
							const char *map = ((server_t *)w)->map;
							lens[count] = strlen(map);
							names[count] = map;
							ports[count] = ((server_t *)w)->listener->id;
							count++;
						}
					}
					type = MASTER_LIST;
					v[0].base = &type;
					v[0].size = 1;
					v[1].base = &count;
					v[1].size = 1;
					v[2].base = lens;
					v[2].size = count;
					v[3].base = ports;
					v[3].size = count * 2;
					for (j = 0; j < count; j++) {
						v[j + 4].base = names[j];
						v[j + 4].size = lens[j];
					}
					listener->send(v, count + 4, false, port, from);
					break;
				}
				case MASTER_CONNECT: {
					unsigned char lens[256];
					unsigned short ports[256];
					const char *names[256];
					unsigned char count = 0;
					unsigned int j;

					for (entity_proc_t *w = servers; w; w = w->next) {
						if (!w->pending_signal && w->sid >= 0 && ((server_t *)w)->announced) {
							const char *map = ((server_t *)w)->map;
							lens[count] = strlen(map);
							names[count] = map;
							ports[count] = ((server_t *)w)->listener->id;
							count++;
						}
					}
					type = MASTER_CONNECT_ACK;
					v[0].base = &type;
					v[0].size = 1;
					v[1].base = &count;
					v[1].size = 1;
					v[2].base = lens;
					v[2].size = count;
					v[3].base = ports;
					v[3].size = count * 2;
					for (j = 0; j < count; j++) {
						v[j + 4].base = names[j];
						v[j + 4].size = lens[j];
					}
					listener->send(v, count + 4, false, port, from);
					break;
				}
				}
			}
			from->release();
		}
		if (!reliable)
			break;
		reliable = false;
	}
}

void spawner_t::read_master()
{
	bool reliable = true;
	int n;

	for (;;) {
		while ((n = master->pending(reliable)) > 0) {
			char buf[0x10000];
			unsigned short port;
			net_addr_t *from;
			const char *p;

			master->receive(buf, n, &port, &from, reliable);
			p = buf;
			while (p - buf < n) {
				unsigned char type = *p++;
				switch (type) {
				case MASTER_LIST: {
					unsigned char lens[256];
					unsigned short ports[256];
					unsigned int count, i;

					master_list.remove_all();
					unsigned char num = *p++;
					count = num;
					memcpy(lens, p, count);
					p += count;
					memcpy(ports, p, count * 2);
					p += count * 2;
					for (i = 0; i < count; i++) {
						master_entry_t *e = (master_entry_t *)vdatalist_t::get_data(master_list.append());
						memcpy(e->name, p, lens[i]);
						p += lens[i];
						e->name[lens[i]] = '\0';
						e->port = ports[i];
					}
					is_updated = 1;
					break;
				}
				case MASTER_CONNECT_ACK:
					is_connected = 1;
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

void spawner_t::process_net()
{
	net_poll();
	if (listener)
		answer_searches();
	if (master)
		read_master();
	net_flush();
}

bool spawner_t::connected()
{
	return is_connected;
}

vdatalist_t *spawner_t::get_master_list()
{
	if (!is_connected)
		return 0;
	return &master_list;
}

bool spawner_t::updated()
{
	return is_updated;
}

void spawner_t::update_master_list()
{
	unsigned char type;

	is_updated = 0;
	type = MASTER_GET_LIST;
	net_vec_t v = { &type, 1 };
	master->send(&v, 1, true);
}

// The address has the form "interface:host:port".
int spawner_t::try_connect(const char *address)
{
	const char *first = strchr(address, ':');
	const char *last = strrchr(address, ':');
	char if_name[128];
	char host[8];
	net_if_t *n = 0;
	unsigned char type;

	if (first && last && first != last) {
		v_strncpy(if_name, address, first - address);
		if_name[first - address] = '\0';
		v_strncpy(host, first + 1, last - first - 1);
		host[last - first - 1] = '\0';
		int port = v_atoi(last + 1);
		if (!strcmp(if_name, "loop"))
			n = ifs[NET_LOOP];
		else if (!strcmp(if_name, "udp"))
			n = ifs[NET_UDP];
		if (!n) {
			error("net device (%s) does not exist", if_name);
			return -1;
		}
		net_addr_t *a = n->addr_alloc();
		n->set_addr(a, host, port);
		master = net_socket_alloc();
		master->open(NET_ANY);
		master->connect(0);
		type = MASTER_CONNECT;
		net_vec_t v = { &type, 1 };
		master->set_addr(a);
		master->send(&v, 1, false);
		a->release();
		return 0;
	}
	error("try_connect: bad_address (%s)", address);
	return -1;
}

// Debug check of the original, compiled out: the alignment of an empty do-while(0) is left. Name ours.
#define SPAWN_CHECK() do { } while (0)


server_t *spawner_t::try_connect_world(const char *name)
{
	vdatalist_t::node_t *n;
	master_entry_t *e;

	for (n = master_list.get_first(); n; n = master_list.get_next(n)) {
		e = (master_entry_t *)vdatalist_t::get_data(n);
		if (!strcmp(e->name, name))
			break;
	}
	if (!n)
		return 0;
	server_t *world = get_server_n(name);
	if (world)
		world->connect(master->addr, e->port);
	SPAWN_CHECK();
	return world;
}

// Empty in this version. Name ours.
void spawner_t::disconnect()
{
}

void spawner_t::disconnect_world(server_t *world)
{
	world->disconnect();
}

void spawner_t::process_windows()
{
	process_input();
}

void spawner_t::handler()
{
	vprocess_t::handler();
	time -= sys_get_lastdelta();
	process_windows();
	process_net();
}

void spawner_t::draw_server(server_t *server, const vec3_t *eye)
{
	if (!server) {
		error("<sys> draw_server : NULL argument");
		return;
	}
	server->draw(eye, eye);
}

server_t *spawner_t::allocate_server()
{
	server_t *server = new server_t;

	process_add(server, 10, 0, 0);
	return server;
}

server_t *spawner_t::allocate_world(const char *name)
{
	server_t *server = get_server_n(name);

	if (server && !server->pending_signal)
		return server;
	server_t *world = allocate_server();
	if (!world->spawn_world(name)) {
		remove_server(world);
		return 0;
	}
	world->lock();
	return world;
}

void spawner_t::deallocate_world(server_t *world)
{
	world->unlock();
	world->set_sid(-world->sid);
	world->signal(GSIG_term);
}

void spawner_t::remove_server(entity_proc_t *world)
{
	if (servers == world) {
		servers = world->next;
		return;
	}
	for (entity_proc_t *w = servers; w->next; w = w->next) {
		if (w->next == world) {
			w->next = world->next;
			return;
		}
	}
}

void spawner_t::server_delete(entity_proc_t *world)
{
	remove_server(world);
	unlock();
}

void spawner_t::process_input()
{
	wm_process_input();
}

void spawner_t::server_add(entity_proc_t *world)
{
	lock();
	world->next = servers;
	servers = world;
}

server_t *spawner_t::get_server_n(const char *name)
{
	for (entity_proc_t *w = servers; w; w = w->next) {
		if (w->sid >= 0 && !w->pending_signal && !strcmp(((server_t *)w)->map, name))
			return (server_t *)w;
	}
	return 0;
}

int spawner_t::get_sid(const char *name)
{
	server_t *server = get_server_n(name);

	if (!server && allocate_world(name))
		return get_server_n(name)->sid;
	return server->sid;
}

entity_proc_t *spawner_t::get_server(int sid)
{
	entity_proc_t *w;

	for (w = servers; w; w = w->next) {
		if (w->sid == sid)
			return w;
	}
	return 0;
}

entity_proc_t *spawner_t::find_server(const char *name)
{
	for (entity_proc_t *w = servers; w; w = w->next) {
		if (w->sid >= 0 && !strcmp(((server_t *)w)->map, name))
			return w;
		if (w->sid < 0 && !strcmp(w->name, name))
			return w;
	}
	return 0;
}

// Name: [server.]entity.value
bool spawner_t::set_value(const char *name, const char *value)
{
	arg_t args;
	entity_proc_t *w;
	const char *ent_name, *value_name;
	entity_t *e;

	args.separate(name, '.', -1, true, false);
	if (args.argc < 2 || args.argc > 3) {
		error("<%s> destination mismatch", name);
		return false;
	}
	if (args.argc == 2) {
		w = servers;
		ent_name = args.argv[0];
		value_name = args.argv[1];
	} else {
		w = get_server_n(args.argv[0]);
		if (!w) {
			error("<%s> server name doesn't exist", name);
			return false;
		}
		ent_name = args.argv[1];
		value_name = args.argv[2];
	}
	spawn_search("s=%d", w->sid);
	for (e = search_get(); e; e = search_get()) {
		if (!strcmp(e->name, ent_name)) {
			spawn_search_stop();
			return e->set_value(value_name, value);
		}
	}
	spawn_search_stop();
	return false;
}

// Name: [server.]entity.pin
bool spawner_t::set_pin(const char *name, unsigned long sid, unsigned long uid, long value)
{
	arg_t args;
	char ent_name[64];
	char pin_name[64];
	entity_proc_t *w;
	entity_t *e;

	args.separate(name, '.', -1, true, false);
	if (args.argc < 2 || args.argc > 3) {
		spawn_search("s=%d?u=%d", sid, uid);
		e = spawn_search_get();
		if (e) {
			error("<%s> destination mismatch [from <%s>]", name, e->name);
			spawn_search_stop();
			return false;
		}
		error("<%s> destination mismatch [from <?>]", name);
		spawn_search_stop();
		return false;
	}
	if (args.argc == 2) {
		w = get_server(sid);
		if (!w) {
			error("<%s> server name doesn't exist", name);
			return false;
		}
		strcpy(ent_name, args.argv[0]);
		strcpy(pin_name, args.argv[1]);
	} else {
		w = find_server(args.argv[0]);
		if (!w) {
			error("<%s> server name doesn't exist", name);
			return false;
		}
		strcpy(ent_name, args.argv[1]);
		strcpy(pin_name, args.argv[2]);
	}
	spawn_search("s=%d", w->sid);
	for (e = search_get(); e; e = search_get()) {
		if (!strcmp(e->name, ent_name)) {
			spawn_search_stop();
			return e->set_pin(pin_name, sid, uid, value);
		}
	}
	spawn_search_stop();
	return false;
}

void spawner_t::set_game_proc(game_proc_t *proc)
{
	if (proc)
		lock();
	else
		unlock();
	game_proc = proc;
}

server_t *spawner_t::game_world_alloc(const char *name)
{
	server_t *server = game_proc->world_alloc(name);

	if (server)
		server->flag_4 = 1;
	return server;
}

void spawner_t::game_world_free(server_t *world)
{
	if (game_proc)
		game_proc->world_free(world);
	else
		error("<spawner_t> game_proc NULL when trying to free a server!");
}

// Letters: s server, u uid, t type, n name; y, Y, g, G type of the user with the modes 0-3 of match_type_user().
void spawner_t::search(const char *pattern)
{
	search_t *s = &searches[++search_count];
	arg_t args;
	int i;

	args.separate(pattern, '?', -1, true, false);
	s->by_type = false;
	s->by_type_user = false;
	s->by_name = false;
	s->by_uid = false;
	s->list = 0;
	s->node = 0;
	for (i = 0; i < args.argc; i++) {
		switch (args.argv[i][0]) {
		case 's':
			s->world = get_server(v_atoi(args.argv[i] + 2));
			break;
		case 'u':
			s->uid = v_atoi(args.argv[i] + 2);
			s->by_uid = true;
			break;
		case 't':
			s->type = v_atoi(args.argv[i] + 2);
			s->by_type = true;
			break;
		case 'g':
			s->type_user = v_atoi(args.argv[i] + 2);
			s->type_user_mode = 2;
			s->by_type_user = true;
			break;
		case 'G':
			s->type_user = v_atoi(args.argv[i] + 2);
			s->type_user_mode = 3;
			s->by_type_user = true;
			break;
		case 'y':
			s->type_user = v_atoi(args.argv[i] + 2);
			s->type_user_mode = 0;
			s->by_type_user = true;
			break;
		case 'Y':
			s->type_user = v_atoi(args.argv[i] + 2);
			s->type_user_mode = 1;
			s->by_type_user = true;
			break;
		case 'n':
			v_strncpy0(s->name, args.argv[i] + 2, sizeof(s->name));
			s->name_hash = v_strhash(s->name);
			s->by_name = true;
			break;
		default:
			error("<spawner> illegal search tag encountered [%s]", args.argv[i]);
			break;
		}
	}
	s->list = !s->by_type ? &s->world->entities : &s->world->types[lowest_bit(s->type)];
}

void spawner_t::search_stop()
{
	search_count--;
}

entity_t *spawner_t::search_get()
{
	search_t *s = &searches[search_count];

	for (s->node = s->node ? s->node->next : s->list->get_first(); s->node; s->node = s->node->next) {
		entity_t *e = (entity_t *)s->node->ptr;
		if (e->alive() && (!s->by_uid || s->uid == e->uid)
			&& (!s->by_type_user || e->match_type_user(s->type_user, s->type_user_mode))
			&& (!s->by_name || (e->name_hash == s->name_hash && !strcmp(e->name, s->name))))
			return e;
	}
	return 0;
}
