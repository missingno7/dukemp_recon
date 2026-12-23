// granny.dll 0x17f60-0x182d0: cas::callback_read_stream, a stream on functions of the application. The file name is inferred from the class (RTTI).
#include "granny/streams.h"

namespace cas {

int64 callback_read_stream::GetPosition() { return Position - Origin; }

void callback_read_stream::SetOrigin(int64 NewOrigin) { Origin = NewOrigin; }

bool callback_read_stream::Seek(int64 NewPosition)
{
	bool Result = false;
	try {
		Result = SeekFile(Context, File, (uint32)(Origin + NewPosition)) == 0;
		if (Result)
			Position = Origin + NewPosition;
	} catch (...) {
	}
	return Result;
}

bool callback_read_stream::Read(int64 Size, void *Buffer)
{
	bool Result = false;
	try {
		Result = ReadFile(Context, File, (uint32)Size, Buffer) == 0;
		if (Result)
			Position += Size;
	} catch (...) {
	}
	return Result;
}

bool callback_read_stream::vf_4(int64 Size, void *Buffer) { return Read(Size, Buffer); }

callback_read_stream::callback_read_stream(void *&NewContext, void *NewFile, close_callback NewClose, seek_callback NewSeek, read_callback NewRead)
	: Context(NewContext), File(NewFile), CloseFile(NewClose), SeekFile(NewSeek), ReadFile(NewRead), Origin(0), Position(0)
{
}

callback_read_stream::~callback_read_stream()
{
	try {
		CloseFile(Context, File);
	} catch (...) {
	}
}

}
