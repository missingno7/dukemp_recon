#ifndef P3_PROCESS_H
#define P3_PROCESS_H
#include "p3_types.h"
#include "p3_containers.h"

class vprocess_t {  // size 0xc8, CV 0x1839
    // vfptr introduced here
public:
    P3_API vprocess_t();
    vprocess_t(const vprocess_t &);
    P3_API virtual ~vprocess_t();  // vslot 0
    int refs;  // 0x8
    int sys_refs;  // 0xc
    void (*deallocator)(vprocess_t *);  // 0x10
    proc_state_t state;  // 0x14
    proc_signal_t pending_signal;  // 0x18
    int id;  // 0x1c
    unsigned int pid;  // 0x20
    unsigned int priority;  // 0x24
    double loc_systime;  // 0x28
    double loc_ltime;  // 0x30
    double loc_tdelta;  // 0x38
    double loc_time;  // 0x40
    char name[128];  // 0x48
    P3_API void lock();
    P3_API void unlock();
    P3_API void update(double);
    P3_API void set_name(const char *);
    P3_API virtual void handler();  // vslot 1
    P3_API virtual void system();  // vslot 2
    P3_API virtual void signal(proc_signal_t);  // vslot 3
    P3_API void message(const char *, ...);
    P3_API void warning(const char *, ...);
    P3_API void error(const char *, ...);
    P3_API void verbose(const char *, ...);
    P3_API void vmessage(const char *, char *);
    P3_API void vwarning(const char *, char *);
    P3_API void verror(const char *, char *);
    P3_API void vverbose(const char *, char *);
    // compiler generated: operator=, __local_vftable_ctor_closure, __vecDelDtor (vslot 0)
};

class dlguard_proc_t : public vprocess_t {  // size 0xd0, CV 0x1882
public:
    void *dll_handle;  // 0xc8
    P3_API static void *operator new(unsigned int);
    P3_API static void operator delete(void *);
    P3_API dlguard_proc_t(void *);
    dlguard_proc_t(const dlguard_proc_t &);
    P3_API virtual ~dlguard_proc_t();
    P3_API virtual void dll_finish();  // vslot 4
    // compiler generated: operator=, __vecDelDtor (vslot 0)
};

class pmd_dlguard_t : public dlguard_proc_t {  // size 0xd0, CV 0x1891
public:
    pmd_dlguard_t(void *);
    pmd_dlguard_t(const pmd_dlguard_t &);
    virtual void system(void);
    virtual void dll_finish(void);
    // compiler generated: operator=, ~pmd_dlguard_t, __vecDelDtor (vslot 0)
};

class game_proc_t : public vprocess_t {  // layout unknown; class key unknown; base: ctor_call
public:
    P3_API virtual server_t *world_alloc(const char *);  // vslot 4
    P3_API virtual void world_free(server_t *);  // vslot 5
    P3_API game_proc_t();
};

// Layout: member code; names inferred. Times are processor clocks.
class vtimer_t {
public:
    unsigned __int64 last;  // 0x0
    bool running;  // 0x8
    vdatalist_t::node_t *node;  // 0xc
    unsigned __int64 total;  // 0x10
    unsigned __int64 delta;  // 0x18
    vtimer_t();
    P3_API void start();
    P3_API void stop();
    P3_API void update();
    P3_API void update(unsigned __int64);
};

P3_API void vtmr_delete(vtimer_t *);
P3_API void vtmr_init();
P3_API vtimer_t *vtmr_new();
P3_API void vtmr_shutdown();
P3_API void vtmr_update(unsigned __int64);
#endif
