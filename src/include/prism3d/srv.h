#ifndef PRISM3D_SRV_H
#define PRISM3D_SRV_H
// Entity process ("world") and the srv_ interface. Function names: export table; the class name comes from the debug information of
// pmd.dll (entity_t::server); its members are named after the only exported function that calls them.
#include "prism3d/prism3d.h"
#include "p3/p3_entity.h"
#include "p3/p3_containers.h"
#include "prism3d/entity_proc.h"

// The world of the server; the original name is not known.
class srv_proc_t : public entity_proc_t {  // size 0x4c0
public:
	virtual void spawn_request(void *, void *);       // vslot 22
	virtual void spawn_confirm(void *);               // vslot 23
	virtual void replicate(entity_t *e);              // vslot 24
	virtual void vis_insert(entity_t *e);             // vslot 25
	virtual void vis_remove(entity_t *e);             // vslot 26
	virtual void vis_update(entity_t *e);             // vslot 27
	void gs_store(void *);
	void gs_restore(void *);
	int net_receive(void *, int);
	int net_send(const void *, int);
	void dm_store_sethandle(void *);
	void dm_play_sethandle(void *);
	void *dm_gethandle();

	char unk_3d8[0x20];
	char name[64];      // 0x3f8, size unknown
	char unk_438[0x88];
};

P3_EXPORT entity_t *srv_spawn_script(entity_proc_t *w, const char *script, const char *name);
P3_EXPORT entity_t *srv_spawn_script_ex(entity_proc_t *w, const char *script, const char *name, ent_role_t s_role, ent_role_t c_role);
P3_EXPORT entity_t *srv_spawn_entity_ex(entity_proc_t *w, const char *cls, const char *name, ent_role_t s_role, ent_role_t c_role);
P3_EXPORT entity_t *srv_spawn_string(entity_proc_t *w, const char *text, const char *name);
P3_EXPORT entity_t *srv_spawn_child_script(entity_proc_t *w, const char *script, const char *name, bool init);
P3_EXPORT entity_t *srv_spawn_child_string(entity_proc_t *w, const char *text, const char *name, bool init);
P3_EXPORT entity_t *srv_spawn_entity(entity_proc_t *w, const char *cls, const char *name);
P3_EXPORT entity_t *srv_entity(entity_proc_t *w, const char *cls, const char *name, bool init);
P3_EXPORT void srv_kill(entity_proc_t *w, entity_t *e);
P3_EXPORT void srv_make_root(entity_proc_t *w, entity_t *e);

// script.cpp
P3_EXPORT entity_t *ent_script_spawn(const char *script, bool destroy);
P3_EXPORT entity_t *ent_string_spawn(const char *text);
P3_EXPORT entity_t *ent_spawn(const char *cls);
P3_EXPORT void ent_kill(entity_t *e);

#endif
