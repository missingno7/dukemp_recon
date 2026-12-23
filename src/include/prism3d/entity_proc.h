#ifndef PRISM3D_ENTITY_PROC_H
#define PRISM3D_ENTITY_PROC_H
// The process that owns entities: base of the world of the server and of the user interface manager. The class name comes from the
// debug information of pmd.dll (entity_t::server); its members are named after the exported functions that call them, the rest is ours.
#include "p3/p3_process.h"
#include "p3/p3_entity.h"
#include "p3/p3_containers.h"
#include "prism3d/sys.h"

// The numbers of the entities. The code of the constructor shows a derived class without members of its own; its name is ours.
class uid_sys_t : public id_sys_t {
};

class entity_proc_t : public vprocess_t {  // size 0x3d8
public:
	entity_proc_t();
	virtual ~entity_proc_t();
	virtual void handler();
	virtual void system();
	virtual int *vf_4() { return &count; }
	virtual int vf_5() { return ++count; }
	virtual int vf_6() { return --count; }
	virtual void vf_7(int n) { count = n; }
	virtual void check_kill(entity_t *e);             // vslot 8
	virtual void sleep_entity(entity_t *e);           // vslot 9
	virtual void wakeup_entity(entity_t *e);          // vslot 10
	virtual void entity_register(entity_t *e, int uid);  // vslot 11
	virtual void entity_enter(entity_t *e);           // vslot 12
	virtual void entity_remove(entity_t *e);          // vslot 13
	virtual void entity_insert(entity_t *e, bool init);  // vslot 14
	virtual void kill(entity_t *e);                   // vslot 15
	virtual void remove(entity_t *e);                 // vslot 16
	virtual void insert(entity_t *e);                 // vslot 17
	virtual void make_root(entity_t *e, int);         // vslot 18
	virtual void draw(const vec3_t *eye, const vec3_t *);  // vslot 19
	virtual void list_insert(entity_t *e);            // vslot 20
	virtual void list_remove(entity_t *e);            // vslot 21
	void set_sid(int id);
	void register_var_ptr(const char *name, void *p);
	void register_var_data(const char *name, const void *p, int size);
	void unregister_var(const char *name);
	void *get_var(const char *name, void *def, int *size);

	unsigned char flag_0 : 1;   // 0xc8
	unsigned char flag_1 : 1;
	unsigned char flag_2 : 1;
	unsigned char is_server : 1;  // the handler runs entity_t::s_handler too; duke_base.dll tests it for the connection to other computers
	unsigned char flag_4 : 1;
	int count;                  // 0xcc
	int unk_d0;
	int sid;                    // 0xd4
	uid_sys_t *uids;            // 0xd8
	sys_var_t **vars;           // 0xdc, null-terminated
	entity_proc_t *next;         // 0xe0, list of the spawner
	vptrlist_t types[32];       // 0xe4, by bit of entity_base_t::type
	vptrlist_t entities;        // 0x364
	bmem_manager data_mm;       // 0x378
	vdatalist_t data_list;      // 0x38c
	bmem_manager list_mm;       // 0x39c
	vptrlist_t roots;           // 0x3b0
	vptrlist_t active;          // 0x3c4
};

#endif
