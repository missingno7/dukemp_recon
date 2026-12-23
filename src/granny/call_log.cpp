// granny.dll 0x31400-0x31ac0: the error log. The file name is ours.
#include <time.h>
#include "granny/call_log.h"

static char const *const MemoryName = "Memory";

call_log::~call_log()
{
	Stop();
}

void call_log::Stop()
{
	if (File) {
		fprintf(File, "\n");
		fprintf(File, "    int unsigned const NumberOfCalls = %u;\n", CallCount);
		fprintf(File, "    int unsigned const NumberOfErrors = %u;\n", ErrorCount);
		fprintf(File, "\n");
		fprintf(File, "    return(0);\n");
		fprintf(File, "}\n");
		fprintf(File, "\n");
		fprintf(File, "granny_uint8 *%s = new granny_uint8[%d];", MemoryName, MemoryUsed);
		fprintf(File, "\n");
		fprintf(File, "/* ========================================================================\n");
		fprintf(File, "   Granny Error Log stopped at ");
		WriteTime(true);
		fprintf(File, "\n   ======================================================================== */\n");
		fprintf(File, "\n");
		fclose(File);
	}
}

call_log::call_log(granny_result NewOkay, uint32 NewResultCount, char const *const *NewExplanations)
	: Okay(NewOkay), ResultCount(NewResultCount), LastResult(NewOkay), LastError(NewOkay), Detailed(false), Explanations(NewExplanations), File(0), MemoryUsed(0)
{
}

void call_log::WriteTime(bool WithDate)
{
	time_t Now;
	time(&Now);
	tm *Local = localtime(&Now);
	fprintf(File, "%02d:%02d:%02d", Local->tm_hour, Local->tm_min, Local->tm_sec);
	if (WithDate)
		fprintf(File, " %02d/%02d/%02d", Local->tm_mon, Local->tm_mday, Local->tm_year + 1900);
}

void call_log_entry::Argument(char const *Type, uint32 Size, void const *Memory, bool ByValue)
{
	if (Log->Detailed && ArgumentCount < MaximumArguments) {
		argument &Argument = Arguments[ArgumentCount++];
		Argument.Type = Type;
		Argument.Place = Log->WriteMemory(Size, Memory);
		Argument.ByValue = ByValue;
	}
}

granny_result call_log_entry::End(granny_result Result)
{
	char const *Prefix = "";
	Log->LastResult = Result;
	if (Result != Log->Okay) {
		++Log->ErrorCount;
		Prefix = "ERROR ";
		Log->LastError = Result;
	}
	if (Log->File && Log->Detailed) {
		fprintf(Log->File, "/* %s", Prefix);
		Log->WriteTime(false);
		fprintf(Log->File, " */    Result = %s(", Name);
		bool First = true;
		for (uint32 Index = 0; Index < ArgumentCount; ++Index) {
			if (!First)
				fprintf(Log->File, ", ");
			fprintf(Log->File, "%s(%s *)&%s[%d]", Arguments[Index].ByValue ? "*" : "", Arguments[Index].Type, MemoryName, Arguments[Index].Place);
			First = false;
		}
		fprintf(Log->File, ");\n");
		fprintf(Log->File, "                  assert(Result == %u); /* %s */\n", Result, Log->Explanations[Result]);
		fprintf(Log->File, "\n");
	}
	return Result;
}

call_log_entry::call_log_entry(call_log &NewLog, char const *NewName) : Log(&NewLog), Name(NewName), ArgumentCount(0)
{
	if (Log->File && Log->Detailed)
		fprintf(Log->File, "                  BeginCall(\"%s\", %d, %d);\n", Name, 0, 0);
	++Log->CallCount;
}

call_log_entry::~call_log_entry() {}

// The place of a block in the array "Memory" of the log; a block that is new gets the next place. The bytes are written each time.
// Near: the original calls splay_node::Splay in the search and expands the rest of it, ours calls the whole search.
uint32 call_log::WriteMemory(uint32 Size, void const *Memory)
{
	splay_tree<void const *, uint32>::iterator Known = Memories.FindNode(Memory);
	if (Known == Memories.End()) {
		Known = Memories.Set(Memory, MemoryUsed);
		MemoryUsed += Size;
	}
	uint32 Place = Known->Pair.Value;
	if (File && Detailed) {
		for (uint32 Index = 0; Index < Size; ++Index) {
			fprintf(File, "                  %s[%d] = 0x%x;\n", MemoryName, Place + Index, ((uint8 const *)Memory)[Index]);
		}
	}
	return Place;
}
