// Handlers that open data of one format, and the proxies that ask a list of them. Class names: RTTI. Method and member names are ours.
#ifndef GRANNY_HANDLERS_H
#define GRANNY_HANDLERS_H
#include "granny/granny_types.h"
#include "granny/list.h"

struct image_layout;
struct texture_data;

namespace cas {

class motion;

class motion_handler {                                           // vtable 0x5f55c
public:
	virtual motion_handler *Find(uint32 Kind) = 0;                         // returns itself if it knows the kind, or 0; 0: frames, 1: curves
	virtual motion *Open(uint32 Kind, uint32 Size, void const *Data) = 0;
	virtual ~motion_handler() {}
};

class motion_handler_proxy : public motion_handler {             // 0x14 bytes, vtable 0x5f790
public:
	motion_handler *Find(uint32 Kind);
	motion *Open(uint32 Kind, uint32 Size, void const *Data);
	bool Register(motion_handler *Handler);
	motion_handler_proxy();
	~motion_handler_proxy();

private:
	list<motion_handler *> Handlers;                             // 0x04
};

class texture_handler {                                          // vtable 0x5fcf4
public:
	virtual texture_handler *Find(texture_data const &Source) = 0;        // each method returns the object that did it, or 0
	virtual texture_handler *GetLayout(texture_data const &Source, void const *Data, image_layout &Layout) = 0;
	virtual texture_handler *GetLayoutAs(texture_data const &Source, void const *Data, image_layout const &Wanted, image_layout &Layout);
	virtual texture_handler *Convert(texture_data const &Source, void const *Data, image_layout const &Wanted, void *To) = 0;
	virtual ~texture_handler() {}
};

class texture_handler_proxy : public texture_handler {           // 0x14 bytes, vtable 0x5fcdc
public:
	texture_handler *Find(texture_data const &Source);
	texture_handler *GetLayout(texture_data const &Source, void const *Data, image_layout &Layout);
	texture_handler *GetLayoutAs(texture_data const &Source, void const *Data, image_layout const &Wanted, image_layout &Layout);
	texture_handler *Convert(texture_data const &Source, void const *Data, image_layout const &Wanted, void *To);
	bool Register(texture_handler *Handler);
	texture_handler_proxy();
	~texture_handler_proxy();

private:
	list<texture_handler *> Handlers;                            // 0x04
};

class raw_texture_handler : public texture_handler {             // 4 bytes, vtable 0x5ff0c
public:
	texture_handler *Find(texture_data const &Source);
	texture_handler *GetLayout(texture_data const &Source, void const *Data, image_layout &Layout);
	texture_handler *Convert(texture_data const &Source, void const *Data, image_layout const &Wanted, void *To);
	raw_texture_handler();
	~raw_texture_handler();
};

class s3_texture_handler : public texture_handler {              // 4 bytes, vtable 0x5fe18
public:
	texture_handler *Find(texture_data const &Source);
	texture_handler *GetLayout(texture_data const &Source, void const *Data, image_layout &Layout);
	texture_handler *GetLayoutAs(texture_data const &Source, void const *Data, image_layout const &Wanted, image_layout &Layout);
	texture_handler *Convert(texture_data const &Source, void const *Data, image_layout const &Wanted, void *To);
	s3_texture_handler();
	~s3_texture_handler();
};

class texture_converter {                                        // vtable 0x5f620
public:
	virtual texture_converter *Find(image_layout const &From, image_layout const &To) = 0;
	virtual texture_converter *Convert(image_layout const &From, uint8 const *FromPixels, image_layout const &To, uint8 *ToPixels) = 0;
	virtual ~texture_converter() {}
};

class arbitrary_texture_converter : public texture_converter {   // 4 bytes, vtable 0x5f610
public:
	texture_converter *Find(image_layout const &From, image_layout const &To);
	texture_converter *Convert(image_layout const &From, uint8 const *FromPixels, image_layout const &To, uint8 *ToPixels);
	arbitrary_texture_converter();
	~arbitrary_texture_converter();
};

class texture_converter_proxy : public texture_converter {       // 0x14 bytes, vtable 0x5fd54
public:
	texture_converter *Find(image_layout const &From, image_layout const &To);
	texture_converter *Convert(image_layout const &From, uint8 const *FromPixels, image_layout const &To, uint8 *ToPixels);
	bool Register(texture_converter *Converter);
	texture_converter_proxy();
	~texture_converter_proxy();

private:
	list<texture_converter *> Converters;                        // 0x04
};

}
#endif
