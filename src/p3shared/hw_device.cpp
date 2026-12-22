// Base of the video, sound and input devices.
#define P3_API __declspec(dllexport)
#include "p3/p3_device.h"
#include "heap.h"

hw_device_t::hw_device_t()
{
	state = HS_shutdown;
	type = HT_unknown;
	detected = false;
}

hw_device_t::~hw_device_t()
{
}

void hw_device_t::shutdown()
{
	state = HS_shutdown;
}

void hw_device_t::suspend()
{
	state = HS_suspended;
}

void hw_device_t::revive()
{
	state = HS_running;
}

bool hw_device_t::detect()
{
	return false;
}

bool hw_device_t::init()
{
	return false;
}

void hw_device_t::handler()
{
}
