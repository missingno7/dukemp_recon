// Console variables. Addresses 0x6510-0x68ba.
#include "prism3d/cmd.h"
#include "prism3d/vfs.h"
#include "p3/p3_system.h"
#include <string.h>

static cvar_t *cvar_list;

P3_EXPORT cvar_t *cvar_get(const char *name)
{
	int hash = name_hash(name);

	for (cvar_t *v = cvar_list; v; v = v->next)
		if (hash == v->hash && !strcmp(name, v->name))
			return v;
	return 0;
}

int name_hash(const char *s)
{
	int hash = 0;

	while (*s)
		hash += *s++;
	return hash;
}

P3_EXPORT cvar_t *cvar_get_list()
{
	return cvar_list;
}

void cvar_add(cvar_t *v)
{
	if (cvar_list) {
		cvar_list->prev = v;
		v->next = cvar_list;
	}
	cvar_list = v;
	v->hash = name_hash(v->name);
}

void cvar_remove(cvar_t *v)
{
	if (v->prev)
		v->prev->next = v->next;
	if (v->next)
		v->next->prev = v->prev;
	if (v->linked_by)
		v->linked_by->unlink();
	if (v->linked)
		v->unlink();
}

P3_EXPORT void cvar_register_variable(cvar_t *v, bool shadow)
{
	cvar_t *old;

	v->shadow = shadow;
	v->value = v->text;
	v->ext_value = v->def_text;
	if (!v->direct)
		v_strncpy0(v->text, v->def_text, 64);
	old = cvar_get(v->name);
	if (shadow) {
		if (old) {
			error("<cvar> error registering shadow variable '%s'", v->name);
			return;
		}
	} else if (old) {
		if (old->shadow) {
			if (v->is_read_only()) {
				error("<cvar> read only variable '%s'", v->name);
				return;
			}
			v->set(old->get_string());
			cvar_remove(old);
			mem_sys_free(old);
		} else {
			cvar_link(old, v);
			return;
		}
	}
	cvar_add(v);
}

bool cvar_command(const char *line)
{
	arg_t args;
	cvar_t *v;

	args.separate(line, ' ', -1, true, false);
	v = cvar_get(args.argv[0]);
	if (v) {
		if (args.argc == 1)
			v->print();
		else
			v->set(args.argv[1]);
		return true;
	}
	return false;
}

// An array: the text stands in front of all string constants of the file (0x3ce9c). Name ours.
static char config_header[] = "# prism3d variable config data\r\n\r\n";

void cvar_store(const char *path)
{
	void *f = vfs_open(path, _O_WRONLY | _O_APPEND, 0666);

	if (!f)
		return;
	verbose("storing cvars");
	vfs_write(f, config_header, strlen(config_header));
	for (cvar_t *v = cvar_list; v; v = v->next)
		if (v->archive && !v->shadow)
			v->store(f);
	vfs_close(f);
}

void cvar_free_shadows()
{
	cvar_t *v = cvar_list;

	while (v) {
		cvar_t *next = v->next;
		if (v->shadow)
			mem_sys_free(v);
		v = next;
	}
}

P3_EXPORT void cvar_link(cvar_t *v, cvar_t *to)
{
	if (v) {
		if (v->linked)
			v->unlink();
		v->link(to);
	}
}
