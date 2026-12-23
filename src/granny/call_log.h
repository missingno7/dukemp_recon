// The error log of the library: every exported function opens a call_log_entry, reports its arguments and ends it with a result.
// All names are ours, except the texts of the log.
#ifndef GRANNY_CALL_LOG_H
#define GRANNY_CALL_LOG_H
#include <stdio.h>
#include "granny/granny_types.h"
#include "granny/splay_tree.h"

typedef uint32 granny_result;                                    // name from the log (0x6ebac)

class call_log {                                                 // 0x34 bytes, one object at 0x73228
public:
	call_log(granny_result NewOkay, uint32 NewResultCount, char const *const *NewExplanations);
	~call_log();
	void Stop();
	void WriteTime(bool WithDate);
	uint32 WriteMemory(uint32 Size, void const *Memory);

	granny_result Okay;                                          // 0x00
	uint32 ResultCount;                                          // 0x04
	granny_result LastResult;                                    // 0x08
	granny_result LastError;                                     // 0x0c
	uint32 CallCount;                                            // 0x10
	uint32 ErrorCount;                                           // 0x14
	bool Detailed;                                               // 0x18
	char const *const *Explanations;                             // 0x1c
	FILE *File;                                                  // 0x20
	uint32 MemoryUsed;                                           // 0x24
	splay_tree<void const *, uint32> Memories;                   // 0x28, address of an argument -> place in the array "Memory"
};

class call_log_entry {                                           // 0xcc bytes
public:
	call_log_entry(call_log &NewLog, char const *NewName);
	~call_log_entry();
	bool IsDetailed() { return Log->Detailed; }
	void Argument(char const *Type, uint32 Size, void const *Memory, bool ByValue);
	granny_result End(granny_result Result);

private:
	enum { MaximumArguments = 16 };
	struct argument {
		char const *Type;
		uint32 Place;
		bool ByValue;
	};

	call_log *Log;                                               // 0x00
	char const *Name;                                            // 0x04
	uint32 ArgumentCount;                                        // 0x08
	argument Arguments[MaximumArguments];                        // 0x0c
};

#endif
