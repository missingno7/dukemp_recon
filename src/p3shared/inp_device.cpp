// Base of the input devices.
#define P3_API __declspec(dllexport)
#include "p3/p3_device.h"
#include "heap.h"

inp_device_t::inp_device_t()
{
	type = HT_input;
}

inp_device_t::~inp_device_t()
{
}

void inp_device_t::change_force(int, int, int)
{
}

bool inp_device_t::joy_get_name(int, char *, int)
{
	return false;
}

int inp_device_t::joy_get_count()
{
	return 0;
}

bool inp_device_t::joy_force_cap(int)
{
	return false;
}

bool inp_device_t::joy_switch(int)
{
	return false;
}

bool inp_device_t::start_force(int)
{
	return false;
}

bool inp_device_t::stop_force(int)
{
	return false;
}

void inp_device_t::set_active(bool)
{
}

void inp_device_t::process_input()
{
}
