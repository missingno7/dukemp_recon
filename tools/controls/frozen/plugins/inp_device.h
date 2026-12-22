// inp_device_t with the vtable order that input.dll proves: slot 12 of its device imports inp_device_t::joy_switch, slots 10, 11
// and 15 call IDirectInputEffect::Stop, Start and test the force feedback capability. p3_device.h has four of them permuted.
#ifndef INP_DEVICE_H
#define INP_DEVICE_H
#define inp_device_t inp_device_unordered_t
#include "p3/p3_device.h"
#undef inp_device_t

class inp_device_t : public hw_device_t {  // size 0x14
public:
	P3_API virtual void set_active(bool);  // vslot 7
	P3_API virtual void process_input();  // vslot 8
	P3_API virtual void change_force(int, int, int);  // vslot 9
	P3_API virtual bool stop_force(int);  // vslot 10
	P3_API virtual bool start_force(int);  // vslot 11
	P3_API virtual bool joy_switch(int);  // vslot 12
	P3_API virtual bool joy_get_name(int, char *, int);  // vslot 13
	P3_API virtual int joy_get_count();  // vslot 14
	P3_API virtual bool joy_force_cap(int);  // vslot 15
	P3_API inp_device_t();
	P3_API virtual ~inp_device_t();
};

#endif
