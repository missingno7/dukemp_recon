// Streams and file systems. Class names: RTTI. Method, member and type names are ours.
#ifndef GRANNY_STREAMS_H
#define GRANNY_STREAMS_H
#include "granny/granny_types.h"
#include "granny/owned_pointer.h"

typedef __int64 int64;

// Functions the application hands in; 0 means success.
typedef uint32 (__stdcall *open_callback)(void *Context, char const *Name, void **File);
typedef uint32 (__stdcall *close_callback)(void *Context, void *File);
typedef uint32 (__stdcall *seek_callback)(void *Context, void *File, uint32 Position);
typedef uint32 (__stdcall *read_callback)(void *Context, void *File, uint32 Size, void *Buffer);

namespace cas {

class read_stream {                                              // vtable 0x5f424
public:
	virtual int64 GetPosition() = 0;
	virtual void SetOrigin(int64 NewOrigin) = 0;
	virtual bool Seek(int64 NewPosition) = 0;
	virtual bool Read(int64 Size, void *Buffer) = 0;
	virtual bool vf_4(int64 Size, void *Buffer) = 0;
	virtual ~read_stream() {}
};

class callback_read_stream : public read_stream {                // 0x28 bytes, vtable 0x5f408
public:
	int64 GetPosition();
	void SetOrigin(int64 NewOrigin);
	bool Seek(int64 NewPosition);
	bool Read(int64 Size, void *Buffer);
	bool vf_4(int64 Size, void *Buffer);
	callback_read_stream(void *&NewContext, void *NewFile, close_callback NewClose, seek_callback NewSeek, read_callback NewRead);   // 0x181d0
	~callback_read_stream();                                     // 0x18230

private:
	void *&Context;                                              // 0x04
	void *File;                                                  // 0x08
	close_callback CloseFile;                                    // 0x0c
	seek_callback SeekFile;                                      // 0x10
	read_callback ReadFile;                                      // 0x14
	int64 Origin;                                                // 0x18
	int64 Position;                                              // 0x20
};

class file_system {                                              // 4 bytes, vtable 0x5fa28
public:
	file_system();                                               // 0x21e90
	virtual owned_pointer<read_stream> Open(char const *Name) = 0;
	virtual ~file_system();                                      // 0x21ec0
};

class callback_file_system : public file_system {                // 0x18 bytes, vtable 0x5f464
public:
	owned_pointer<read_stream> Open(char const *Name);
	callback_file_system(void *&NewContext, open_callback NewOpen, close_callback NewClose, seek_callback NewSeek, read_callback NewRead);   // 0x18500
	~callback_file_system();                                     // 0x18560
	void SetCallbacks(open_callback NewOpen, close_callback NewClose, seek_callback NewSeek, read_callback NewRead)
	{
		OpenFile = NewOpen;
		CloseFile = NewClose;
		SeekFile = NewSeek;
		ReadFile = NewRead;
	}

private:
	void *&Context;                                              // 0x04
	open_callback OpenFile;                                      // 0x08
	close_callback CloseFile;                                    // 0x0c
	seek_callback SeekFile;                                      // 0x10
	read_callback ReadFile;                                      // 0x14
};

}
#endif
