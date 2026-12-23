// Entity classes and scripts (0x1770-0x21c6). Function names: export table; type, member and other names: inferred.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include <string.h>
#include "prism3d/srv.h"
#include "prism3d/cmd.h"
#include "prism3d/sys.h"
#include "p3/p3_memory.h"
#include "p3/if_mm.h"
#include "p3/if_ci.h"
#include "plugins/p3_inl.h"

class pin_t {
public:
	P3_API void connect(const char *);
};

struct ent_class_t {  // size 0x98
	entity_t *(*spawn)(const char *name, void *user);
	void (*kill)(entity_t *e);
	char name[64];            // 0x8
	char lib[64];             // 0x48
	unsigned char replicable; // 0x88
	unsigned char unk_89;
	ent_class_t *next;        // 0x8c
	void *user;               // 0x90
	unsigned short hash;      // 0x94
};

inline void *operator new(size_t size)
{
	return mem_sys_alloc(size);
}


// The lists of an entity get their node memory from these two.
static bmem_manager *ptr_node_mm;
static bmem_manager *latch_node_mm;
static text_parser_t parser;
static ent_class_t *class_list;

P3_EXPORT void script_init()
{
	message("<cor> scriptman initialized");
	class_list = 0;
	ptr_node_mm = new bmem_manager;
	ptr_node_mm->set_pars(vptrlist_t::get_node_size(), 256);
	latch_node_mm = new bmem_manager;
	latch_node_mm->set_pars(vdatalist_t::get_node_size(sizeof(latch_t)), 256);
}

P3_EXPORT void script_link_dlls(const char *dir, bool client)
{
	text_parser_t p;
	char file[256];
	char line[256];
	int system, minor, major;

	message("<sys> loading game libraries");
	v_snprintf(file, sizeof(file), "%s/sys.ini", dir);
	_iobuf *f = v_fopen(file, "rb");
	if (!f) {
		error("<sys> unable to locate %s file", file);
		return;
	}
	unsigned int size = v_filesize(f);
	char *text = (char *)mem_sys_alloc(size);
	v_fread(text, 1, size, f);
	p.set_buffer(text, size);
	while (!p.finished_reading()) {
		if (p.read_line(line, sizeof(line))) {
			if (!strstr(line, "dx8") && !strstr(line, "ds8"))
				sys_library(line, client);
			else {
				sys_version(&system, &minor, &major);
				if (system != 5 || major >= 5)
					sys_library(line, client);
			}
		}
	}
	mem_sys_free(text);
	v_fclose(f);
}

P3_EXPORT void script_link_client(const char *name)
{
	sys_library(name, true);
}

P3_EXPORT unsigned short script_register(const char *name, const char *lib, bool replicable, bool a4,
	entity_t *(*spawn)(const char *, void *), void (*kill)(entity_t *), void *user)
{
	unsigned int hash = v_strhash(name);
	bool found = false;
	ent_class_t *c;

	message("<cor> class %s", name);
	for (c = class_list; c; c = c->next)
		if ((unsigned short)hash == c->hash && !_stricmp(c->name, name) && !_stricmp(c->lib, lib)) {
			found = true;
			break;
		}
	if (!found)
		c = (ent_class_t *)mem_sys_alloc(sizeof(ent_class_t));
	strcpy(c->name, name);
	strcpy(c->lib, lib);
	c->spawn = spawn;
	c->kill = kill;
	c->unk_89 = a4;
	c->replicable = replicable;
	c->user = user;
	c->hash = hash;
	if (!found) {
		c->next = class_list;
		class_list = c;
	}
	return c->hash;
}

P3_EXPORT void script_delete_db()
{
	ent_class_t *c, *next;

	for (c = class_list; c; c = next) {
		next = c->next;
		mem_sys_free(c);
	}
	delete ptr_node_mm;
	delete latch_node_mm;
}

bool read_entity(entity_t *e, entity_t **last);
void connect_pins(entity_t **e);

entity_t *spawn_text(const char *text, unsigned int size);

// Spawns the entities of a script file. destroy: the text is not kept in the cache.
P3_EXPORT entity_t *ent_script_spawn(const char *script, bool destroy)
{
	c_item_t *item = mm_precache(script);
	const char *text = (const char *)ci_get_mem_fix(item);

	if (!text) {
		item->flags |= CIF_MEM_READY;
		ci_dec_refs(item);
		return 0;
	}
	entity_t *e = spawn_text(text, item->size);
	if (destroy)
		item->flags |= CIF_MEM_READY;
	ci_unfix(item);
	ci_dec_refs(item);
	return e;
}

entity_t *spawn_text(const char *text, unsigned int size)
{
	arg_t args;
	char line[256];
	entity_t *root = 0;
	entity_t *last = 0;

	if (!text)
		return 0;
	parser.set_buffer(text, size);
	while (!parser.finished_reading()) {
		if (parser.read_line(line, sizeof(line))) {
			args.separate(line, ' ', -1, true, false);
			if (args.argv[0][0] == '}')
				break;
			if (!strcmp(args.argv[0], "spawn") && args.argv[2][0] == '{') {
				last = root = ent_spawn(args.argv[1]);
				if (!read_entity(root, &last)) {
					root->signal((ent_signal_t)2);
					return root;
				}
			}
		}
	}
	parser.reset();
	if (root) {
		last = root;
		while (!parser.finished_reading()) {
			if (parser.read_line(line, sizeof(line))) {
				args.separate(line, ' ', -1, true, false);
				if (args.argv[0][0] == '}')
					break;
				if (!strcmp(args.argv[0], "spawn") && args.argv[2][0] == '{')
					connect_pins(&last);
			}
		}
	}
	return root;
}

bool read_entity(entity_t *e, entity_t **last)
{
	arg_t args;
	char line[1024];

	e->spawn = false;
	while (!parser.finished_reading()) {
		if (parser.read_line(line, sizeof(line))) {
			args.separate(line, ' ', -1, true, false);
			if (args.argv[0][0] == '}')
				return true;
			if (!strcmp(args.argv[0], "spawn") && args.argv[2][0] == '{') {
				entity_t *child = ent_spawn(args.argv[1]);
				if (!child)
					return false;
				e->add_child(child);
				child->owner = e;
				(*last)->link = child;
				*last = child;
				read_entity(child, last);
			} else if (strcmp(args.argv[0], "connect")) {
				args.separate(line, ':', -1, true, false);
				if (e->set_value_table(args.argv[0], args.argv[1]) < 0
					&& !e->set_pin(args.argv[0], 0xffff, 0xffff, v_atoi(args.argv[1])))
					error("<%s> token '%s' error !", e->name, args.argv[0]);
			}
		}
	}
	warning("read_entity_content:: end of script achieved without meeting end mark");
	return true;
}

void connect_pins(entity_t **e)
{
	arg_t args;
	char line[1024];

	while (!parser.finished_reading()) {
		if (parser.read_line(line, sizeof(line))) {
			args.separate(line, ' ', -1, true, false);
			if (args.argv[0][0] == '}')
				return;
			if (!strcmp(args.argv[0], "spawn") && args.argv[2][0] == '{') {
				*e = (entity_t *)(*e)->link;
				connect_pins(e);
			} else if (!strcmp(args.argv[0], "connect")) {
				args.separate(args.argv[1], ':', -1, true, false);
				pin_t *p = (*e)->get_pin(args.argv[0]);
				if (p)
					p->connect(args.argv[1]);
				else
					error("<%s> pin '%s' not found !", args.argv[0], args.argv[1]);
			}
		}
	}
	warning("connect pins:: end of script achieved without meeting end mark");
}

entity_t *ent_string_spawn(const char *text)
{
	if (!text)
		return 0;
	return spawn_text(text, strlen(text));
}

entity_t *ent_spawn(const char *name)
{
	unsigned int hash = v_strhash(name);
	entity_t *e = 0;

	for (ent_class_t *c = class_list; c; c = c->next)
		if (c->hash == (unsigned short)hash && !strcmp(name, c->name)) {
			e = c->spawn(name, c->user);
			if (!e) {
				error("scriptman: unable to spawn '%s' name", name);
				return 0;
			}
			e->replicable = c->replicable;
			e->inventory.init_mm(ptr_node_mm);
			e->reliable_latch.init_mm(latch_node_mm);
			e->unreliable_latch.init_mm(latch_node_mm);
			e->kill_fn = c->kill;
			break;
		}
	if (!e)
		error("unable to spawn '%s'", name);
	return e;
}

void ent_kill(entity_t *e)
{
	e->pre_destructor();
	((void (*)(entity_t *))e->kill_fn)(e);
}

P3_EXPORT ent_class_t *script_get_list()
{
	return class_list;
}
