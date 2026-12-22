#ifndef PRISM3D_INP_PROC_H
#define PRISM3D_INP_PROC_H
// Process of the input front end. The class name is ours; the process calls itself "__inp_proc".
#include "prism3d/prism3d.h"
#include "p3/p3_process.h"

class inp_proc_t : public vprocess_t {
public:
	void *operator new(unsigned int size) { return mem_sys_alloc(size); }
	void operator delete(void *p) { mem_sys_free(p); }
	inp_proc_t();
	virtual void handler();
	virtual void system();
};

#endif
