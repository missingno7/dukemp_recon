// A texture as it was read from a file: its three texts, its layout and its pixels (methods: unit at 0x29b90). All names are ours.
#ifndef GRANNY_TEXTURE_H
#define GRANNY_TEXTURE_H
#include "granny/granny_string.h"
#include "granny/image_layout.h"
#include "granny/owned_pointer.h"

class texture {                                                  // 0x6c bytes
public:
	texture();                                                   // 0x29bd0, "<null texture>"
	texture(string const &NewName, string const &NewFileName, string const &NewDescription, image_layout const &NewLayout, texture_data const &NewData,
		owned_pointer<uint8> &NewPixels);                        // 0x29c40, takes the pixels over
	~texture();                                                  // 0x29ce0
	uint32 GetField64() const { return field_64; }
	bool GetField68() const { return field_68; }
	bool HasAlpha() const;                                       // 0x29b80
	void Unload();                                               // 0x29b90, gives up the pixels

	string Name;                                                 // 0x00
	string FileName;                                             // 0x04
	string Description;                                          // 0x08
	image_layout Layout;                                         // 0x0c
	texture_data Data;                                           // 0x44
	owned_pointer<uint8> Pixels;                                 // 0x60
	uint32 field_64;                                             // 0x64
	bool field_68;                                               // 0x68
	bool IsNull;                                                 // 0x69
};

#endif
