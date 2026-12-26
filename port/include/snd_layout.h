// snd_element_t is declared three times: in the engine (prism3d/snd.h), in its device class (p3shared/snd_device.cpp) and in the device of the port
// (platform/sound.cpp). All three look at the same memory, which the engine allocates. The build stops when they disagree about a member that more than one of them has,
// or when the device takes more than the end that belongs to it. All targets of the port have pointers of 8 bytes.
#ifndef PORT_SND_LAYOUT_H
#define PORT_SND_LAYOUT_H
#include <stddef.h>

#define PORT_SND_AT(member, place) _Static_assert(offsetof(snd_element_t, member) == place, "snd_element_t::" #member " is not where the other modules look for it")
#define PORT_SND_LAYOUT(priority) \
	PORT_SND_AT(flags, 0); PORT_SND_AT(node, 8); PORT_SND_AT(item, 16); PORT_SND_AT(user, 24); \
	PORT_SND_AT(position, 32); PORT_SND_AT(velocity, 44); PORT_SND_AT(direction, 56); \
	PORT_SND_AT(volume, 68); PORT_SND_AT(min_distance, 72); PORT_SND_AT(max_distance, 76); PORT_SND_AT(rate, 80); \
	PORT_SND_AT(occlusion, 84); PORT_SND_AT(obstruction, 88); PORT_SND_AT(room_type, 96); \
	PORT_SND_AT(tag, 104); PORT_SND_AT(priority, 112); \
	_Static_assert(sizeof(((snd_element_t *)0)->tag) == sizeof(void *), "the tag of a sound is an address")
enum { PORT_SND_DEVICE_PART = 120, PORT_SND_SIZE = 152 };  // the 32 bytes of the device; the whole element, as the engine allocates it

#endif
