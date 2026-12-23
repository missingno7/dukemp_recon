// Pool of definition objects read from .def files.
#define P3_API __declspec(dllexport)
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "p3/if_message.h"
#include "p3/if_mm.h"
#include "p3/if_sys.h"
#include "p3/if_vfs.h"
#include "citem.h"
#include "def_name.h"
#include "heap.h"
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>

// A file may be enciphered: signature, key, text. Names are ours.
enum { CIPHER_INDEX, CIPHER_SWAP, CIPHER_COUNTER, NUM_CIPHERS };
static const char *const signatures[NUM_CIPHERS] = { "3nc", "xl4t", "3nK" };

static void cipher(void *data, int size, bool encrypt, int code, const char *key);
static void cipher_index(int key, char *data, int size);
static void cipher_counter(unsigned char key, unsigned char *data, unsigned int size);
static void cipher_swap(int key, char *data, int size);
static void cipher_key(int code, const char *stored, char *key, int *key_size);

inline float rnd() { return ((float (*)())sys_rand)(); }

def_pool_t::def_pool_t()
{
	init(NULL);
}

def_pool_t::def_pool_t(def_obj_t *parent)
{
	init(parent);
}

void def_pool_t::init(def_obj_t *parent)
{
	def_obj_t::init_mm_only(&mm_bases, &mm_entries);
	count = 0;
	ext_count = 0;
	name[0] = '\0';
	this->parent = parent;
}

def_pool_t::~def_pool_t()
{
	clear();
}

int def_pool_t::get_count()
{
	return objects.elements()->get_count();
}

bool def_pool_t::read_from(void *file)
{
	text_parser_t parser;
	bool ok = false;
	if (!file)
		return false;
	struct _stat st;
	vfs_fstat(file, &st);
	int size = st.st_size;
	char *data = (char *)operator new(size);
	vfs_read(file, data, size);
	for (int i = 0; !ok && i < NUM_CIPHERS; i++) {
		if (!memcmp(data, signatures[i], strlen(signatures[i]))) {
			char key[128];
			int key_size;
			char *p = data + strlen(signatures[i]);
			int n = size - strlen(signatures[i]);
			cipher_key(i, p, key, &key_size);
			p += key_size;
			n -= key_size;
			cipher(p, n, false, i, key);
			parser.set_buffer(p, n);
			ok = true;
		}
	}
	if (!ok)
		parser.set_buffer(data, size);
	ok = parse(&parser, false);
	operator delete(data);
	return ok;
}

// Does not match yet (0xc270, 1 byte).
bool def_pool_t::parse(text_parser_t *parser, bool nested)
{
	char line[256];
	arg_t arg;
	arg_t names;
	for (;;) {
		do {
			if (parser->finished_reading())
				return true;
		} while (!parser->read_line(line, sizeof(line)));
		arg.separate(line, ' ', -1, true, false);
		if (nested && arg.argc >= 1 && *arg.argv[0] == '}') {
			parser->undo_read();
			return true;
		}
		if (arg.argc == 3 && !stricmp(arg.argv[0], "def")) {
			bool found = true;
			names.separate(arg.argv[1], ':', -1, true, false);
			def_obj_t *obj = find(names.argv[0], -1);
			if (!obj) {
				obj = new_object(names.argv[0], -1);
				found = false;
			}
			if (names.argc != 1) {
				def_obj_t *base = find(names.argv[1], -1, true);
				if (!base) {
					message("<def_pool> [%s] line %d: inheritance from non-existing object '%s'", name, parser->report_current_line(), arg.argv[1]);
					delete obj;
					return false;
				}
				obj->inherit(base);
			}
			if (*arg.argv[2] != '{') {
				message("<def_pool> [%s] line %d: unexpected token '%s'", name, parser->report_current_line(), arg.argv[2]);
				delete obj;
				return false;
			}
			if (!obj->parse(parser)) {
				delete obj;
				return false;
			}
			if (!found)
				add_object(obj);
		} else if (arg.argc == 2 && !stricmp(arg.argv[0], "extdefs")) {
			const char *path = arg.argv[1];
			while (*path == '/')
				path++;
			if (!load_extdefs(path))
				message("<def_pool> [%s] line %d: error loading external definitions from '%s'", name, parser->report_current_line(), arg.argv[1]);
		} else {
			message("<def_pool> [%s] line %d: unexpected token '%s'", name, parser->report_current_line(), arg.argv[0]);
			return false;
		}
	}
}

void def_pool_t::write_to(void *file)
{
	for (const vptrlist_t::node_t *n = objects.elements()->get_first(); n; n = objects.elements()->get_next(n)) {
		def_obj_t *obj = (def_obj_t *)vptrlist_t::get_ptr(n);
		vfs_write(file, "def", strlen("def"));
		vfs_write(file, " ", 1);
		vfs_write(file, obj->name, strlen(obj->name));
		if (obj->get_base_count()) {
			const char *base = obj->get_first_base();
			vfs_write(file, ":", 1);
			vfs_write(file, base, strlen(base));
		}
		vfs_write(file, " {\n", 3);
		obj->write_to(file);
		vfs_write(file, "}\n\n", 3);
	}
}

def_obj_t *def_pool_t::new_object(const char *name, int i)
{
	char buf[256];
	def_obj_t *obj = new def_obj_t(&mm_bases, &mm_entries);
	v_strncpy0(obj->name, indexed_name(buf, sizeof(buf), name, i), sizeof(obj->name));
	obj->pool = this;
	count++;
	return obj;
}

void def_pool_t::add_object(def_obj_t *obj)
{
	obj->lock();
	objects.put(obj->name, strlen(obj->name), obj);
}

bool def_pool_t::remove_object(def_obj_t *obj)
{
	if (objects.remove_ptr(obj)) {
		obj->unlock();
		return true;
	}
	return false;
}

void def_pool_t::clear()
{
	const vptrlist_t::node_t *n;
	while ((n = objects.elements()->get_first()) != NULL)
		remove_object((def_obj_t *)vptrlist_t::get_ptr(n));
	while (ext_count) {
		ext_count--;
		ext_items[ext_count]->unfix(1);
		ci_dec_refs(ext_items[ext_count]);
	}
	ext_count = 0;
}

def_obj_t *def_pool_t::find(const char *name, int i)
{
	return *name ? find(name, i, false) : NULL;
}

def_obj_t *def_pool_t::find(const char *name, int i, bool external)
{
	if (*name == '/') {
		def_pool_t *root = this;
		while (root->parent)
			root = root->parent->pool;
		return root->find(name + 1, i, external);
	}
	char buf[256];
	arg_t path;
	path.separate(indexed_name(buf, sizeof(buf), name, i), '.', -1, true, false);
	return find(&path, 0, external);
}

def_obj_t *def_pool_t::find(const arg_t *path, int level, bool external)
{
	def_pool_t *pool = this;
	def_obj_t *obj;
	while ((obj = (def_obj_t *)pool->objects.find(path->argv[level], strlen(path->argv[level]))) != NULL) {
		if (path->argc <= ++level)
			break;
		pool = obj->get_children();
	}
	if (!obj && external && path->argc == level + 1)
		for (int i = pool->ext_count - 1; !obj && i >= 0; i--)
			obj = pool->ext_pools[i]->find(path->argv[level], -1, external);
	return obj;
}

const vptrlist_t *def_pool_t::get_list()
{
	return objects.elements();
}

void def_pool_t::list_by_class(const char *base, def_pool_t *list)
{
	for (const vptrlist_t::node_t *n = objects.elements()->get_first(); n; n = objects.elements()->get_next(n)) {
		def_obj_t *obj = (def_obj_t *)vptrlist_t::get_ptr(n);
		if (obj->based_on(base))
			list->add_object(obj);
	}
}

void def_pool_t::list_to(def_pool_t *list)
{
	for (const vptrlist_t::node_t *n = objects.elements()->get_first(); n; n = objects.elements()->get_next(n))
		list->add_object((def_obj_t *)vptrlist_t::get_ptr(n));
}

static void cipher(void *data, int size, bool encrypt, int code, const char *key)
{
	if (code == CIPHER_INDEX)
		cipher_index(0, (char *)data, size);
	else if (code == CIPHER_SWAP) {
		if (encrypt) {
			cipher_index(key[1], (char *)data, size);
			cipher_swap(key[0], (char *)data, size);
		} else {
			cipher_swap(key[0], (char *)data, size);
			cipher_index(key[1], (char *)data, size);
		}
	} else if (code == CIPHER_COUNTER)
		cipher_counter(*(const unsigned char *)key, (unsigned char *)data, size);
	else
		error("<def_pool> unsupported cipher with code %d", code);
}

static void cipher_index(int key, char *data, int size)
{
	for (int i = 0, k = key; i < size; i++, k++)
		data[i] ^= k;
}

static void cipher_counter(unsigned char key, unsigned char *data, unsigned int size)
{
	for (unsigned int i = 0; i < size; i++, key++)
		data[i] ^= (((key << 2) ^ ~key) << 3) ^ key;
}

static void cipher_swap(int key, char *data, int size)
{
	for (int i = 0, k = key; i < size - 4; i += 4) {
		char t;
		switch (k) {
		case 0:
			t = data[i];
			data[i] = data[i + 3];
			data[i + 3] = t;
			t = data[i + 1];
			data[i + 1] = data[i + 2];
			data[i + 2] = t;
			break;
		case 2:
			t = data[i];
			data[i] = data[i + 1];
			data[i + 1] = t;
			t = data[i + 2];
			data[i + 2] = data[i + 3];
			data[i + 3] = t;
			break;
		case 3:
			t = data[i];
			data[i] = data[i + 2];
			data[i + 2] = t;
			t = data[i + 1];
			data[i + 1] = data[i + 3];
			data[i + 3] = t;
			break;
		}
		k = (k + 1) % 3;
	}
}

// Takes the key stored in a file, or makes a random one.
static void cipher_key(int code, const char *stored, char *key, int *key_size)
{
	if (code == CIPHER_INDEX) {
		key[0] = '\0';
		*key_size = 0;
	} else if (code == CIPHER_SWAP) {
		if (!stored) {
			key[0] = (char)(rnd() * 3.0f) % 3;
			key[1] = (char)(rnd() * 256.0f);
			key[2] = '\0';
		} else {
			key[0] = stored[0];
			key[1] = stored[1];
			key[2] = '\0';
		}
		*key_size = 2;
	} else if (code == CIPHER_COUNTER) {
		if (stored)
			key[0] = stored[0];
		else
			key[0] = (char)(rnd() * 256.0f);
		*key_size = 1;
	} else
		error("<def_pool> unsupported cipher with code %d", code);
}

void def_pool_t::encrypt_file(const char *path, int code)
{
	void *file = vfs_open(path, _O_RDONLY, 0666);
	if (!file) {
		error("<def_pool> can't read file %s (%s)", path, strerror(errno));
		return;
	}
	struct _stat st;
	vfs_fstat(file, &st);
	int size = st.st_size;
	char *data = (char *)operator new(size);
	vfs_read(file, data, size);
	vfs_close(file);
	char key[128];
	int key_size;
	cipher_key(code, NULL, key, &key_size);
	cipher(data, size, true, code, key);
	file = vfs_open(path, _O_WRONLY | _O_CREAT | _O_TRUNC, 0666);
	if (!file) {
		error("<def_pool> can't write file %s (%s)", path, strerror(errno));
		operator delete(data);
		return;
	}
	vfs_write(file, signatures[code], strlen(signatures[code]));
	vfs_write(file, key, key_size);
	vfs_write(file, data, size);
	vfs_close(file);
	operator delete(data);
}

// Returns the number of external pools, 0 on failure.
int def_pool_t::load_extdefs(const char *path)
{
	if (ext_count == MAX_EXTDEFS)
		return 0;
	ext_items[ext_count] = mm_precache(path);
	ext_pools[ext_count] = (def_pool_t *)ext_items[ext_count]->get_mem_fix();
	if (!ext_pools[ext_count]) {
		ci_dec_refs(ext_items[ext_count]);
		return 0;
	}
	return ++ext_count;
}
