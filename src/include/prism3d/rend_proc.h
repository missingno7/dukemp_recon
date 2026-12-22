#ifndef REND_PROC_H
#define REND_PROC_H
#include "p3/p3_process.h"

// The process that closes the display device at the end of the program. Its own name for itself is "__rend_proc"; the class name is ours.
class rend_proc_t : public vprocess_t {
public:
	rend_proc_t();
	virtual void system();
};

#endif
