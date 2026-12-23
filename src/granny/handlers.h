// Handlers that open data of one format, and the proxies that ask a list of them. Class names: RTTI. Method and member names are ours.
#ifndef GRANNY_HANDLERS_H
#define GRANNY_HANDLERS_H
#include "granny/granny_types.h"
#include "granny/list.h"

namespace cas {

class motion;
class texture;
class texture_image;

class motion_handler {                                           // vtable 0x5f55c
public:
	virtual motion *Create(void *Source) = 0;
	virtual motion *Open(void *Source, void *Block, void *Context) = 0;
	virtual ~motion_handler() {}
};

class motion_handler_proxy : public motion_handler {             // 0x14 bytes, vtable 0x5f790
public:
	motion *Create(void *Source);
	motion *Open(void *Source, void *Block, void *Context);
	bool Register(motion_handler *Handler);
	motion_handler_proxy();
	~motion_handler_proxy();

private:
	list<motion_handler *> Handlers;                             // 0x04
};

class texture_handler {                                          // vtable 0x5fcf4
public:
	virtual texture *Create(void *Source) = 0;
	virtual texture *Open(void *Source, void *Block, void *Context) = 0;
	virtual texture *OpenAs(void *Source, void *Block, void *Format, void *Context);
	virtual texture *Convert(void *Source, void *Block, void *Format, void *Context) = 0;
	virtual ~texture_handler() {}
};

class texture_handler_proxy : public texture_handler {           // 0x14 bytes, vtable 0x5fcdc
public:
	texture *Create(void *Source);
	texture *Open(void *Source, void *Block, void *Context);
	texture *OpenAs(void *Source, void *Block, void *Format, void *Context);
	texture *Convert(void *Source, void *Block, void *Format, void *Context);
	bool Register(texture_handler *Handler);
	texture_handler_proxy();
	~texture_handler_proxy();

private:
	list<texture_handler *> Handlers;                            // 0x04
};

class texture_converter {                                        // vtable 0x5f620
public:
	virtual texture_image *Find(void *From, void *To) = 0;
	virtual texture_image *Convert(void *From, void *To, void *Source, void *Context) = 0;
	virtual ~texture_converter() {}
};

class texture_converter_proxy : public texture_converter {       // 0x14 bytes, vtable 0x5fd54
public:
	texture_image *Find(void *From, void *To);
	texture_image *Convert(void *From, void *To, void *Source, void *Context);
	bool Register(texture_converter *Converter);
	texture_converter_proxy();
	~texture_converter_proxy();

private:
	list<texture_converter *> Converters;                        // 0x04
};

}
#endif
