// The process that owns entities (0x1b110-0x1bd3d). File name: ours.
#include <string.h>
#include "prism3d/prism3d.h"
#include "p3/p3_system.h"
#include "prism3d/new.h"
#include "prism3d/entity_proc.h"
#include "prism3d/spawn.h"
#include "prism3d/srv.h"

entity_proc_t::entity_proc_t()
{
	uids = new uid_sys_t;
	uids->set_fifo(true);
	unk_d0 = 0;
	sid = -1;
	priority = 10;
	count = 0;
	flag_2 = 0;
	is_server = 0;
	vars = (sys_var_t **)mem_sys_alloc(VAR_BLOCK * sizeof(sys_var_t *));
	vars[0] = 0;
	flag_0 = 0;
	flag_4 = 0;
	vdatalist_t::init_mm_only(sizeof(vptrlist_t), 32, &data_mm);
	data_list.init_mm(&data_mm);
	vptrlist_t::init_mm_only(128, &list_mm);
	roots.init_mm(&list_mm);
	entities.init_mm(&list_mm);
	active.init_mm(&list_mm);
	for (int i = 0; i < 32; i++)
		types[i].init_mm(&list_mm);
	spawn_server_add(this);
}

entity_proc_t::~entity_proc_t()
{
	delete uids;
	while (vars[0])
		unregister_var(vars[0]->name);
	mem_sys_free(vars);
	spawn_server_delete(this);
}

void entity_proc_t::list_insert(entity_t *e)
{
	if (e->state == 0)
		active.append(e);
	entities.append(e);
	for (unsigned int i = 0; i < 32; i++) {
		if (((1 << i) & e->type) && !(e->parent_type(0x40) && (1 << i) == 1))
			types[i].insert(e);
	}
}

void entity_proc_t::list_remove(entity_t *e)
{
	for (unsigned int i = 0; i < 32; i++) {
		if (((1 << i) & e->type) && !(e->parent_type(0x40) && (1 << i) == 1))
			types[i].remove_pos(types[i].find_ptr(e, 0));
	}
	if (e->state == 0) {
		vptrlist_t::node_t *node = active.find_ptr_try(e, 0);
		if (node)
			active.remove_pos(node);
	}
	entities.remove_pos(entities.find_ptr(e, 0));
}

void entity_proc_t::sleep_entity(entity_t *root)
{
	for (entity_t *e = root->make_llist(); e; e = e->llist) {
		if (e->state == 0) {
			vptrlist_t::node_t *node = active.find_ptr_try(e, 0);
			if (node)
				active.remove_pos(node);
			e->state = (ent_state_t)1;
		}
	}
}

void entity_proc_t::wakeup_entity(entity_t *root)
{
	for (entity_t *e = root->make_llist(); e; e = e->llist) {
		if (e->state == 1) {
			active.append(e);
			e->state = (ent_state_t)0;
		}
	}
}

void entity_proc_t::entity_register(entity_t *e, int uid)
{
	if (e->c_role > 1 && e->s_role > 1) {
		if (uid >= 0)
			e->uid = uids->get(uid);
		else
			e->uid = uids->get(-1);
		uids->set_data(e->uid, e);
	} else
		e->uid = -1;
}

void entity_proc_t::entity_enter(entity_t *e)
{
	lock();
	e->server = this;
	e->sid = sid;
	list_insert(e);
	e->proc_insert();
}

void entity_proc_t::entity_remove(entity_t *e)
{
	e->proc_remove();
	list_remove(e);
	unlock();
}

void entity_proc_t::handler()
{
	vprocess_t::handler();
	if (pending_signal)
		return;
	for (vptrlist_t::node_t *node = active.get_first(); node; node = node->next) {
		entity_t *e = (entity_t *)node->ptr;
		if (e->alive()) {
			e->handler();
			if (is_server)
				e->s_handler();
			e->pin_io();
		}
	}
}

void entity_proc_t::draw(const vec3_t *, const vec3_t *)
{
}

void entity_proc_t::entity_insert(entity_t *root, bool init)
{
	for (entity_t *e = root->make_llist(); e; e = e->llist) {
		entity_register(e, -1);
		entity_enter(e);
		e->post_construct();
	}
	if (init)
		make_root(root, 0);
}

void entity_proc_t::make_root(entity_t *e, int)
{
	roots.append(e);
	e->is_root = 1;
	lock();
}

void entity_proc_t::kill(entity_t *root)
{
	if (root->pending_signal)
		return;
	if (root->owner && !root->is_root) {
		root->owner->remove_child(root);
		make_root(root, 0);
	}
	vptrlist_t::node_t *node = roots.find_ptr_try(root, 0);
	if (node)
		roots.remove_pos(node);
	unlock();
	wakeup_entity(root);
	for (entity_t *e = root->make_llist(); e; e = e->llist) {
		if (e->uid >= 0)
			uids->release(e->uid);
		e->client_destroy();
		e->signal(SIG_term);
	}
	root->do_destroy();
}

void entity_proc_t::remove(entity_t *root)
{
	roots.remove_pos(roots.find_ptr(root, 0));
	unlock();
	for (entity_t *e = root->make_llist(); e; e = e->llist) {
		for (vptrlist_t::node_t *node = e->inventory.get_first(); node; node = node->next)
			remove((entity_t *)node->ptr);
		entity_remove(e);
	}
}

void entity_proc_t::insert(entity_t *root)
{
	roots.append(root);
	lock();
	for (entity_t *e = root->make_llist(); e; e = e->llist) {
		entity_register(e, -1);
		entity_enter(e);
		for (vptrlist_t::node_t *node = e->inventory.get_first(); node; node = node->next)
			insert((entity_t *)node->ptr);
	}
}

void entity_proc_t::check_kill(entity_t *e)
{
	if (e->pending_signal == SIG_kill) {
		entity_remove(e);
		if (e->owner)
			e->owner->remove_child(e);
		ent_kill(e);
	}
}

void entity_proc_t::system()
{
	vprocess_t::system();
	if (pending_signal == GSIG_term) {
		vptrlist_t::node_t *node = roots.get_first();

		while (node) {
			entity_t *e = (entity_t *)node->ptr;
			node = node->next;
			kill(e);
		}
	}
	vptrlist_t::node_t *next;
	for (vptrlist_t::node_t *node = active.get_first(); node; node = next) {
		entity_t *e = (entity_t *)node->ptr;
		next = node->next;
		if (e->pending_signal == SIG_term && e->tc_handler)
			e->handler();
		e->system();
		check_kill(e);
	}
}

void entity_proc_t::set_sid(int id)
{
	for (vptrlist_t::node_t *node = entities.get_first(); node; node = node->next)
		((entity_t *)node->ptr)->sid = id;
	sid = id;
}

void entity_proc_t::register_var_ptr(const char *name, void *ptr)
{
	unsigned char hash = var_hash(name);
	int n;

	for (n = 0; vars[n]; n++)
		;
	n++;
	if (n % VAR_BLOCK == 0)
		vars = (sys_var_t **)mem_sys_realloc(vars, (n + VAR_BLOCK) * sizeof(sys_var_t *));
	vars[n] = 0;
	n--;
	vars[n] = (sys_var_t *)mem_sys_alloc(sizeof(sys_var_t) + strlen(name) + 1);
	vars[n]->ptr = ptr;
	vars[n]->size = -1;
	vars[n]->hash = hash;
	v_stpcpy(vars[n]->name, name);
}

unsigned char var_hash(const char *name)
{
	unsigned char hash = 0;

	for (; *name; name++)
		hash += *name;
	return hash;
}

void entity_proc_t::register_var_data(const char *name, const void *data, int size)
{
	unsigned char hash = var_hash(name);
	int n;

	for (n = 0; vars[n]; n++)
		;
	n++;
	if (n % VAR_BLOCK == 0)
		vars = (sys_var_t **)mem_sys_realloc(vars, (n + VAR_BLOCK) * sizeof(sys_var_t *));
	vars[n] = 0;
	n--;
	vars[n] = (sys_var_t *)mem_sys_alloc(VAR_ALIGN(sizeof(sys_var_t) + strlen(name) + 1) + size);
	vars[n]->ptr = (char *)vars[n] + VAR_ALIGN(sizeof(sys_var_t) + strlen(name) + 1);
	vars[n]->size = size;
	vars[n]->hash = hash;
	v_stpcpy(vars[n]->name, name);
	memcpy(vars[n]->ptr, data, size);
}

void entity_proc_t::unregister_var(const char *name)
{
	unsigned char hash = var_hash(name);
	int i;

	for (i = 0; vars[i]; i++)
		if (vars[i]->hash == hash && !strcmp(vars[i]->name, name)) {
			mem_sys_free(vars[i]);
			vars[i] = vars[i + 1];
			while (vars[i]) {
				i++;
				vars[i] = vars[i + 1];
			}
			break;
		}
	v_assert(vars[i]);
}

void *entity_proc_t::get_var(const char *name, void *def, int *size)
{
	unsigned char hash = var_hash(name);
	int i;

	for (i = 0; vars[i]; i++)
		if (vars[i]->hash == hash && !strcmp(vars[i]->name, name)) {
			if (size)
				*size = vars[i]->size;
			return vars[i]->ptr;
		}
	if (size)
		*size = -2;
	return def;
}
