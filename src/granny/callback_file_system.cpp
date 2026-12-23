// granny.dll 0x182d0-0x18640: cas::callback_file_system. The file name is inferred from the class (RTTI).
#include "granny/streams.h"

namespace cas {

owned_pointer<read_stream> callback_file_system::Open(char const *Name)
{
	owned_pointer<read_stream> Result;
	try {
		void *File = 0;
		if (OpenFile(Context, Name, &File) == 0)
			Result.Exchange(new callback_read_stream(Context, File, CloseFile, SeekFile, ReadFile), false);
	} catch (...) {
	}
	return Result;
}

callback_file_system::callback_file_system(void *&NewContext, open_callback NewOpen, close_callback NewClose, seek_callback NewSeek, read_callback NewRead)
	: Context(NewContext), OpenFile(NewOpen), CloseFile(NewClose), SeekFile(NewSeek), ReadFile(NewRead)
{
}

callback_file_system::~callback_file_system() {}

}
