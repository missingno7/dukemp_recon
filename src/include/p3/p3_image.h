#ifndef P3_IMAGE_H
#define P3_IMAGE_H
#include "p3_types.h"

struct png_conv_struct_t {  // size 0x20; names ours
    unsigned int width;  // 0x0
    unsigned int height;  // 0x4
    unsigned int row_size;  // 0x8  bytes of a row of the result
    unsigned int image_size;  // 0xc
    unsigned int temp_size;  // 0x10  unpacked data, with one filter byte for each row
    hbmp_type type;  // 0x14
    unsigned char bit_depth;  // 0x18
    unsigned char color_type;  // 0x19  2 RGB, 3 palette, 6 RGBA
    unsigned char out_bytes;  // 0x1a  bytes of a pixel of the result
    unsigned char in_bytes;  // 0x1b  bytes of a pixel in the file
    int header_size;  // 0x1c  offset of the chunk behind IHDR
};

P3_API bool decompress_jpeg(const unsigned char *, int, unsigned char *);
P3_API void default_map_add_map_scaled_patch(unsigned char *, const unsigned char *, const unsigned char *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
P3_API void default_map_add_patch(unsigned char *, const unsigned char *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
P3_API void default_map_add_scaled_patch(unsigned char *, const unsigned char *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned char);
P3_API void default_map_sub_patch(unsigned char *, const unsigned char *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
P3_API void __fastcall default_rgb_stream_add(unsigned long *, const unsigned long *, const unsigned long *, unsigned int);
P3_API void __fastcall default_rgb_stream_add_noalpha(unsigned long *, const unsigned long *, const unsigned long *, unsigned int);
P3_API void __fastcall default_rgb_stream_scale(unsigned long *, const unsigned long *, const unsigned long *, unsigned int);
P3_API void __fastcall default_rgb_stream_scale_const(unsigned long *, const unsigned long *, unsigned long, unsigned int);
P3_API void __fastcall default_rgb_stream_scaled_add(unsigned long *, const unsigned long *, const unsigned long *, unsigned int, unsigned int);
P3_API void __fastcall default_rgb_stream_scaled_add_noalpha(unsigned long *, const unsigned long *, const unsigned long *, unsigned int, unsigned int);
P3_API bool detect_jpeg(const unsigned char *);
P3_API void get_jpeg_size(unsigned int *, unsigned int *);
P3_API void hbmp_build_change(unsigned char *, hbmp_t *, unsigned int, unsigned int);
P3_API bool hbmp_build_compatible(hbmp_t *, hbmp_t *, bool);
P3_API void hbmp_build_mips(void *, hbmp_type, unsigned int, unsigned int);
P3_API void hbmp_convert(void *, void *, hbmp_type, hbmp_type, unsigned int, unsigned int, unsigned int, unsigned int);
P3_API void hbmp_copy(void *, void *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
P3_API void hbmp_fill(void *, void *, hbmp_type, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
P3_API void hbmp_flip(hbmp_type, unsigned int, unsigned int, void *);
P3_API unsigned int hbmp_mem_size(unsigned int, unsigned int, unsigned int, hbmp_type);
P3_API unsigned int hbmp_mip_count(unsigned int);
P3_API unsigned int hbmp_mip_count(unsigned int, unsigned int);
P3_API unsigned int hbmp_pixel_count(unsigned int, unsigned int, unsigned int);
P3_API unsigned int hbmp_pixel_size(hbmp_type);
P3_API void hbmp_resample(hbmp_t *, const hbmp_t *);
P3_API void jpeg_free();
P3_API void jpeg_init();
P3_API void map_extract_patch(unsigned char *, const unsigned char *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
P3_API void map_mov_patch(unsigned char *, const unsigned char *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
P3_API void map_mov_scaled_patch(unsigned char *, const unsigned char *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned char);
P3_API void map_sub_scaled_patch(unsigned char *, const unsigned char *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned char);
P3_API void pcx_decode24(void *, void *, unsigned int);
P3_API void pcx_decode24_24(void *);
P3_API void pcx_decode24_24(void *, unsigned int);
P3_API void pcx_decode24_32(void *);
P3_API void pcx_decode24_32(void *, unsigned int);
P3_API void pcx_decode256(void *);
P3_API void pcx_decode256(void *, unsigned int);
P3_API void pcx_decode256_24(void *);
P3_API void pcx_decode256_24(void *, unsigned int);
P3_API void pcx_decode256_32(void *);
P3_API void pcx_decode256_32(void *, unsigned int);
P3_API void pcx_decode32(void *, void *, unsigned int);
P3_API void pcx_decode(void *, void *, unsigned int);
P3_API void pcx_decode_amount24(unsigned int *, unsigned int);
P3_API void pcx_decode_amount32(void *, unsigned int);
P3_API void pcx_decode_amount(unsigned int *, unsigned int);
P3_API unsigned int pcx_decode_line(void *);
P3_API void pcx_encode_image(void *, unsigned int, unsigned int);
P3_API void pcx_end_row(unsigned char *);
P3_API void pcx_flush(unsigned char *);
P3_API void pcx_get_data(void *, unsigned int);
P3_API unsigned int pcx_get_size(void *);
P3_API void pcx_init_header(pcx_header_t *, unsigned int, unsigned int, unsigned int);
P3_API void pcx_prepare_decoding(void *, unsigned int);
P3_API void pcx_resolve_name(char *);
P3_API void pcx_store_buffer(void *);
P3_API bool pcx_store_image(char *, void *, unsigned int, unsigned int, unsigned int);
P3_API bool pcx_store_image(void *, unsigned int, unsigned int, unsigned int);
P3_API unsigned int pcx_x_size(void *);
P3_API unsigned int pcx_y_size(void *);
P3_API int png_compress(png_conv_struct_t *, long (__cdecl *)(void *, const void *, unsigned int), void *, const void *);
P3_API int png_decompress(png_conv_struct_t *, void *, void *, void *, long);
P3_API int png_init_conv_struct(png_conv_struct_t *, void *, unsigned int);
P3_API bool read_jpeg_header(const unsigned char *, int);
P3_API unsigned long rgb_add(unsigned long, unsigned long);
P3_API void rgb_bgr(unsigned char *, const unsigned char *, unsigned int);
P3_API void rgb_bgra(unsigned char *, const unsigned char *, unsigned int);
P3_API unsigned int rgb_bilinear1(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
P3_API unsigned long rgb_bilinear(unsigned long, unsigned long, unsigned long, unsigned long, unsigned int, unsigned int);
P3_API void rgb_init();
P3_API unsigned long rgb_linear(unsigned long, unsigned long, unsigned int);
P3_API void rgb_rgba(unsigned char *, const unsigned char *, unsigned int);
P3_API unsigned long rgb_scale1(unsigned long, unsigned int);
P3_API unsigned long rgb_scale(unsigned long, unsigned long);
P3_API unsigned long rgb_scaled_add(unsigned long, unsigned long, unsigned int);
P3_API unsigned long rgb_scaled_sub(unsigned long, unsigned long, unsigned int);
P3_API unsigned long rgb_sub(unsigned long, unsigned long);
P3_API void rgba_bgra(unsigned char *, const unsigned char *, unsigned int);
P3_API void rgba_rgb(unsigned char *, const unsigned char *, unsigned int);
P3_API void scheise_diese();
P3_API void store_palette(void *);
P3_API int tga_compress(void *, void *, int, int, hbmp_type);
P3_API int tga_decompress(void *, void *);
P3_API hbmp_type tga_type(void *);
P3_API int tga_write(void *, void *, int, int, hbmp_type);
P3_API unsigned int tga_x_size(void *);
P3_API unsigned int tga_y_size(void *);
extern "C" P3_API void (__cdecl *map_add_map_scaled_patch)(unsigned char *, const unsigned char *, const unsigned char *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);  // mangled_target
extern "C" P3_API void (__cdecl *map_add_patch)(unsigned char *, const unsigned char *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);  // mangled_target
extern "C" P3_API void (__cdecl *map_add_scaled_patch)(unsigned char *, const unsigned char *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned char);  // mangled_target
extern "C" P3_API unsigned char rgb_add_table[0x10000];  // [a << 8 | b]: sum, saturated
extern "C" P3_API unsigned char rgb_mul_table[0x10000];
extern "C" P3_API void (__fastcall *rgb_stream_add)(unsigned long *, const unsigned long *, const unsigned long *, unsigned int);  // mangled_target
extern "C" P3_API void (__fastcall *rgb_stream_add_noalpha)(unsigned long *, const unsigned long *, const unsigned long *, unsigned int);  // mangled_target
extern "C" P3_API void (__fastcall *rgb_stream_scale)(unsigned long *, const unsigned long *, const unsigned long *, unsigned int);  // mangled_target
extern "C" P3_API void (__fastcall *rgb_stream_scale_const)(unsigned long *, const unsigned long *, unsigned long, unsigned int);  // mangled_target
extern "C" P3_API void (__fastcall *rgb_stream_scaled_add)(unsigned long *, const unsigned long *, const unsigned long *, unsigned int, unsigned int);  // mangled_target
extern "C" P3_API void (__fastcall *rgb_stream_scaled_add_noalpha)(unsigned long *, const unsigned long *, const unsigned long *, unsigned int, unsigned int);  // mangled_target
extern "C" P3_API unsigned char rgb_sub_table[0x10000];
#endif
