#ifndef PRISM3D_SRV_H
#define PRISM3D_SRV_H
// Entity process ("world") and the srv_ interface. Function names: export table; the class name comes from the debug information of
// pmd.dll (entity_t::server); its members are named after the only exported function that calls them.
#include "prism3d/prism3d.h"
#include "p3/p3_entity.h"
#include "p3/p3_containers.h"

class entity_proc_t {  // size unknown
public:
	virtual void unk_v0();
	virtual void unk_v1();
	virtual void unk_v2();
	virtual void unk_v3();
	virtual void unk_v4();
	virtual void unk_v5();
	virtual void unk_v6();
	virtual void unk_v7();
	virtual void unk_v8();
	virtual void sleep_entity(entity_t *e);           // vslot 9
	virtual void wakeup_entity(entity_t *e);          // vslot 10
	virtual void entity_register(entity_t *e, int);   // vslot 11
	virtual void unk_v12(entity_t *e);                // vslot 12
	virtual void entity_remove(entity_t *e);          // vslot 13
	virtual void entity_insert(entity_t *e, int init);  // vslot 14
	virtual void kill(entity_t *e);                   // vslot 15
	virtual void remove(entity_t *e);                 // vslot 16
	virtual void insert(entity_t *e);                 // vslot 17
	virtual void make_root(entity_t *e, int);         // vslot 18
	virtual void unk_v19();
	virtual void unk_v20();
	virtual void unk_v21();
	virtual void spawn_request(void *, void *);       // vslot 22
	virtual void spawn_confirm(void *);               // vslot 23
	virtual void replicate(entity_t *e);              // vslot 24
	virtual void vis_insert(entity_t *e);             // vslot 25
	virtual void vis_remove(entity_t *e);             // vslot 26
	virtual void vis_update(entity_t *e);             // vslot 27
	void register_var_ptr(const char *name, void *p);
	void register_var_data(const char *name, void *p, int size);
	void unregister_var(const char *name);
	int get_var(const char *name, void *p, int size);
	void gs_store(void *);
	void gs_restore(void *);
	int net_receive(void *, int);
	int net_send(const void *, int);
	void dm_store_sethandle(void *);
	void dm_play_sethandle(void *);
	void *dm_gethandle();

	char unk_4[0xd4];
	id_sys_t *uids;     // 0xd8
	char unk_dc[0x31c];
	char name[64];      // 0x3f8, size unknown
};

P3_EXPORT entity_t *srv_spawn_script(entity_proc_t *w, const char *script, const char *name);
P3_EXPORT entity_t *srv_spawn_script_ex(entity_proc_t *w, const char *script, const char *name, ent_role_t s_role, ent_role_t c_role);
P3_EXPORT entity_t *srv_spawn_entity_ex(entity_proc_t *w, const char *cls, const char *name, ent_role_t s_role, ent_role_t c_role);
P3_EXPORT entity_t *srv_spawn_string(entity_proc_t *w, const char *text, const char *name);
P3_EXPORT entity_t *srv_spawn_child_script(entity_proc_t *w, const char *script, const char *name, int init);
P3_EXPORT entity_t *srv_spawn_child_string(entity_proc_t *w, const char *text, const char *name, int init);
P3_EXPORT entity_t *srv_spawn_entity(entity_proc_t *w, const char *cls, const char *name);
P3_EXPORT entity_t *srv_entity(entity_proc_t *w, const char *cls, const char *name, int init);
P3_EXPORT void srv_kill(entity_proc_t *w, entity_t *e);
P3_EXPORT void srv_make_root(entity_proc_t *w, entity_t *e);

// script.cpp
P3_EXPORT entity_t *ent_script_spawn(const char *script, bool destroy);
P3_EXPORT entity_t *ent_string_spawn(const char *text);
P3_EXPORT entity_t *ent_spawn(const char *cls);
P3_EXPORT void ent_kill(entity_t *e);

#endif
