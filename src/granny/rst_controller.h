// cas::rst_controller: what a controlled motion is read into. Class name: RTTI. Method and member names are ours.
#ifndef GRANNY_RST_CONTROLLER_H
#define GRANNY_RST_CONTROLLER_H
#include "granny/granny_types.h"

namespace cas {

class rst_controller {                                           // 0x60 bytes, vtable 0x5fe84
public:
	rst_controller();                                            // 0x2c2e0
	virtual ~rst_controller();
	void Unload();                                               // empty

private:
	char field_4[0x5c];                                          // 0x04
};

}

#endif
