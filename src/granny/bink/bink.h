/* The Bink decoder linked into granny.dll, as far as the texture handler and the units of the decoder share it. All names are ours. */
#ifndef GRANNY_BINK_H
#define GRANNY_BINK_H

#ifdef __cplusplus
extern "C" {
#endif

struct bink;

struct bink *__stdcall bink_open(void const *source, unsigned int flags);                                    /* 0x3c7f0 */
void __stdcall bink_set_sound_track(int track);                                                               /* 0x3c7e0 */
int __stdcall bink_copy_to_buffer(struct bink *bink, void *to, int stride, unsigned int height, unsigned int x, unsigned int y,
	unsigned int flags);                                                                                  /* 0x3d940 */
int __stdcall bink_do_frame(struct bink *bink);                                                               /* 0x3def0 */
void __stdcall bink_close(struct bink *bink);                                                                 /* 0x3e420 */

#ifdef __cplusplus
}
#endif
#endif
