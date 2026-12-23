/* granny.dll 0x3c6f0-0x3ff00: the Bink decoder linked into granny.dll (error texts "Not a Bink file." 0x603ac). Pilot: small functions only. All names are ours. */
#include <windows.h>
#include <string.h>

void *__stdcall rad_allocate(unsigned int size);
void __stdcall rad_release(void *memory);

struct bink {
	unsigned int unknown_00[3];
	unsigned int frame_number;                                       /* 0x0c */
	unsigned int unknown_10[119];
	int paused;                                                      /* 0x1ec */
	unsigned int unknown_1f0[7];
	unsigned int decode_start;                                       /* 0x20c */
	unsigned int unknown_210[3];
	unsigned int blit_start;                                         /* 0x21c */
	unsigned int slowest_time, slowest_frame;                        /* 0x220 */
	unsigned int second_slowest_time, second_slowest_frame;          /* 0x228 */
	unsigned int unknown_230[2];
	unsigned int memory_used;                                        /* 0x238 */
	unsigned int unknown_23c[2];
	unsigned int decode_time;                                        /* 0x244 */
};

struct sound_output {
	int (__stdcall *open)(unsigned int a, unsigned int b);
	unsigned int parameter_a, parameter_b;
};

struct bink_file {
	unsigned int unknown_00[3];
	HANDLE file;                                                     /* 0x0c */
};

static unsigned int push_size[128];
static unsigned int **push_pointer[128];
static char error_text[256];
static unsigned int push_total;
static unsigned int push_count;

void __stdcall push_allocation(void *pointer, unsigned int size)
{
	unsigned int now, wanted;

	size = (size + 15) & ~15;
	now = push_total >> 5;
	wanted = (size >> 5) & 31;
	size += ((now - wanted + 1) & 31) * 32;                      /* no two buffers at the same place of the 1 KB of a cache way */
	push_total += size;
	push_size[push_count] = size;
	push_pointer[push_count] = (unsigned int **)pointer;
	push_count++;
}

void *__stdcall allocate_pushed(unsigned int size)
{
	unsigned char *memory, *next;
	unsigned int i;

	size = (size + 15) & ~15;
	memory = (unsigned char *)rad_allocate(push_total + size);
	push_total = 0;
	if (memory) {
		next = memory + size;
		for (i = 0; i < push_count; i++) {
			*push_pointer[i] = (unsigned int *)next;
			next += push_size[i];
		}
		push_count = 0;
	}
	return memory;
}

void __stdcall set_error(char const *text) { strcpy(error_text, text); }

void *allocate_for(struct bink *bink, unsigned int size)
{
	bink->memory_used += push_total + size;
	return allocate_pushed(size);
}

void convert_16_to_8(unsigned char *to, short const *from, unsigned int size)
{
	short const *in = from;
	unsigned char *out = to;

	for (size >>= 1; size; size--)
		*out++ = (unsigned char)((*in++ >> 8) + 128);
}

void end_decode(struct bink *bink, unsigned int time)
{
	if (bink->decode_start) {
		bink->decode_time += time - bink->decode_start;
		bink->decode_start = 0;
	}
}

void end_blit(struct bink *bink, unsigned int time)
{
	if (bink->blit_start) {
		unsigned int taken = time - bink->blit_start;
		bink->blit_start = 0;
		if (taken > bink->slowest_time) {
			bink->second_slowest_time = bink->slowest_time;
			bink->second_slowest_frame = bink->slowest_frame;
			bink->slowest_time = taken;
			bink->slowest_frame = bink->frame_number;
		} else if (taken > bink->second_slowest_time) {
			bink->second_slowest_time = taken;
			bink->second_slowest_frame = bink->frame_number;
		}
	}
}

int __stdcall open_sound(struct sound_output *output)
{
	if (output->open)
		output->open(output->parameter_a, output->parameter_b);
	return 0;
}

void __stdcall close_file(struct bink_file *file)
{
	if (file) {
		CloseHandle(file->file);
		rad_release(file);
	}
}
