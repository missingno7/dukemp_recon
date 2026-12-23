// C interface of the entity process. File name: ours.
#include "prism3d/srv.h"

P3_EXPORT void srv_register_var_ptr(entity_proc_t *w, const char *name, void *p)
{
	w->register_var_ptr(name, p);
}

P3_EXPORT void srv_register_var_data(entity_proc_t *w, const char *name, void *p, int size)
{
	w->register_var_data(name, p, size);
}

P3_EXPORT void srv_unregister_var(entity_proc_t *w, const char *name)
{
	w->unregister_var(name);
}

P3_EXPORT void *srv_get_var(entity_proc_t *w, const char *name, void *def, int *size)
{
	return w->get_var(name, def, size);
}

P3_EXPORT void srv_entity_register(entity_proc_t *w, entity_t *e)
{
	w->entity_register(e, -1);
	w->entity_enter(e);
}

P3_EXPORT void srv_entity_remove(entity_proc_t *w, entity_t *e)
{
	w->entity_remove(e);
}

entity_t *srv_spawn_script(entity_proc_t *w, const char *script, const char *name)
{
	return srv_spawn_child_script(w, script, name, 1);
}

entity_t *srv_spawn_script_ex(entity_proc_t *w, const char *script, const char *name, ent_role_t s_role, ent_role_t c_role)
{
	entity_t *root = srv_spawn_child_script(w, script, name, 1);

	if (root) {
		for (entity_t *e = root->make_llist(); e; e = e->llist) {
			if (c_role > NET_dumb && s_role > NET_dumb) {
				if (e->uid < 0)
					e->uid = w->uids->get(-1);
			} else {
				if (e->uid >= 0)
					w->uids->release(e->uid);
			}
		}
	}
	return root;
}

entity_t *srv_spawn_entity_ex(entity_proc_t *w, const char *cls, const char *name, ent_role_t s_role, ent_role_t c_role)
{
	entity_t *e = srv_entity(w, cls, name, 1);

	if (e) {
		if (c_role > NET_dumb && s_role > NET_dumb) {
			if (e->uid < 0)
				e->uid = w->uids->get(-1);
		} else {
			if (e->uid >= 0)
				w->uids->release(e->uid);
		}
		e->s_role = s_role;
		e->c_role = c_role;
	}
	return e;
}

entity_t *srv_spawn_string(entity_proc_t *w, const char *text, const char *name)
{
	return srv_spawn_child_string(w, text, name, 1);
}

entity_t *srv_spawn_child_script(entity_proc_t *w, const char *script, const char *name, bool init)
{
	entity_t *root = ent_script_spawn(script, false);

	if (root) {
		if (name)
			root->set_name(name);
		w->entity_insert(root, init);
		root->do_init();
		for (entity_t *e = root->make_llist(); e; e = e->llist)
			e->client_init();
	}
	return root;
}

entity_t *srv_spawn_child_string(entity_proc_t *w, const char *text, const char *name, bool init)
{
	entity_t *root = ent_string_spawn(text);

	if (root) {
		if (name)
			root->set_name(name);
		w->entity_insert(root, init);
		root->do_init();
		for (entity_t *e = root->make_llist(); e; e = e->llist)
			e->client_init();
	}
	return root;
}

entity_t *srv_spawn_entity(entity_proc_t *w, const char *cls, const char *name)
{
	return srv_entity(w, cls, name, 1);
}

entity_t *srv_entity(entity_proc_t *w, const char *cls, const char *name, bool init)
{
	entity_t *e = ent_spawn(cls);

	if (e) {
		if (name)
			e->set_name(name);
		w->entity_insert(e, init);
	}
	return e;
}

void srv_kill(entity_proc_t *w, entity_t *e)
{
	w->kill(e);
}

P3_EXPORT void srv_remove(entity_proc_t *w, entity_t *e)
{
	w->remove(e);
}

P3_EXPORT void srv_insert(entity_proc_t *w, entity_t *e)
{
	w->insert(e);
}

void srv_make_root(entity_proc_t *w, entity_t *e)
{
	w->make_root(e, 0);
}

P3_EXPORT void srv_vis_insert(entity_proc_t *w, entity_t *e)
{
	((server_t *)w)->vis_insert(e);
}

P3_EXPORT void srv_vis_remove(entity_proc_t *w, entity_t *e)
{
	((server_t *)w)->vis_remove(e);
}

P3_EXPORT void srv_vis_update(entity_proc_t *w, entity_t *e)
{
	((server_t *)w)->vis_update(e);
}

P3_EXPORT void srv_gs_store(entity_proc_t *w, void *stream)
{
	((server_t *)w)->gs_store(stream);
}

P3_EXPORT void srv_gs_restore(entity_proc_t *w, void *stream)
{
	((server_t *)w)->gs_restore(stream);
}

P3_EXPORT int srv_net_receive(entity_proc_t *w, void *data, int size)
{
	return ((server_t *)w)->net_receive(data, size);
}

P3_EXPORT void *srv_spawn_request(entity_proc_t *w, const char *script, const char *name)
{
	return ((server_t *)w)->spawn_request(script, name);
}

P3_EXPORT entity_t *srv_spawn_confirm(entity_proc_t *w, void *request)
{
	return ((server_t *)w)->spawn_confirm(request);
}

P3_EXPORT void srv_dm_store_sethandle(entity_proc_t *w, void *h)
{
	((server_t *)w)->dm_store_sethandle(h);
}

P3_EXPORT void srv_dm_play_sethandle(entity_proc_t *w, void *h)
{
	((server_t *)w)->dm_play_sethandle(h);
}

P3_EXPORT void *srv_dm_play_gethandle(entity_proc_t *w)
{
	return ((server_t *)w)->dm_gethandle();
}

P3_EXPORT void *srv_dm_store_gethandle(entity_proc_t *w)
{
	return ((server_t *)w)->dm_gethandle();
}

P3_EXPORT void srv_replicate(entity_proc_t *w, entity_t *e)
{
	((server_t *)w)->replicate(e);
}

P3_EXPORT const char *srv_world_name(entity_proc_t *w)
{
	return ((server_t *)w)->map;
}

P3_EXPORT void srv_sleep_entity(entity_proc_t *w, entity_t *e)
{
	w->sleep_entity(e);
}

P3_EXPORT void srv_wakeup_entity(entity_proc_t *w, entity_t *e)
{
	w->wakeup_entity(e);
}
