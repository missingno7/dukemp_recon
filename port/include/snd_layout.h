// snd_element_t is declared three times: in the engine (prism3d/snd.h), in its device class (p3shared/snd_device.cpp) and in the device of the port
// (platform/sound.cpp). All three look at the same memory, which the engine allocates. The build stops when they disagree about a member that more than one of them has,
// or when the device takes more than the end that belongs to it. With pointers of 4 bytes the places are those of the original.
#ifndef PORT_SND_LAYOUT_H
#define PORT_SND_LAYOUT_H
#include <stddef.h>

#define PORT_SND_AT(member, place) _Static_assert(offsetof(snd_element_t, member) == place, "snd_element_t::" #member " is not where the other modules look for it")
#define PORT_SND_LAYOUT(priority) \
	PORT_SND_AT(flags, 0); PORT_SND_AT(node, PORT_P); PORT_SND_AT(item, 2 * PORT_P); PORT_SND_AT(user, 3 * PORT_P); \
	PORT_SND_AT(position, 4 * PORT_P); PORT_SND_AT(velocity, 4 * PORT_P + 0xc); PORT_SND_AT(direction, 4 * PORT_P + 0x18); \
	PORT_SND_AT(volume, 4 * PORT_P + 0x24); PORT_SND_AT(min_distance, 4 * PORT_P + 0x28); PORT_SND_AT(max_distance, 4 * PORT_P + 0x2c); PORT_SND_AT(rate, 4 * PORT_P + 0x30); \
	PORT_SND_AT(occlusion, 4 * PORT_P + 0x34); PORT_SND_AT(obstruction, 4 * PORT_P + 0x38); PORT_SND_AT(room_type, 4 * PORT_P + 0x40); \
	PORT_SND_AT(tag, PORT_SND_TAG); PORT_SND_AT(priority, PORT_SND_TAG + PORT_P); \
	_Static_assert(sizeof(((snd_element_t *)0)->tag) == sizeof(void *), "the tag of a sound is an address")
enum { PORT_P = sizeof(void *), PORT_SND_TAG = PORT_P == 8 ? 104 : 0x54, PORT_SND_DEVICE_PART = PORT_P == 8 ? 120 : 0x60, PORT_SND_SIZE = PORT_SND_DEVICE_PART + 0x20 };  // the 32 bytes of the device; the whole element, as the engine allocates it

#endif
