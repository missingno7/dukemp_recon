// granny.dll 0x14c0-0xebc0: the exported functions. The file name is ours; names of functions and argument types are original (exports, error log).
#include "granny/geometry_constants.h"
#include "granny/session.h"

enum {                                                           // numbers: table of texts at 0x5f1c8, "GrannyInvalidPointer: A bad pointer was encountered"
	GrannyOK = 0,
	GrannyUnknownError = 1,
	GrannyInvalidPointer = 5,
	GrannyInvalidHandle = 6
};

class entrance_counter {
public:
	entrance_counter() : Count(0) {}
	~entrance_counter() {}
	void Increment();
	void Decrement();
	long volatile Count;
};

inline void entrance_counter::Increment()
{
	long volatile *Address = &Count;
	__asm {
		mov eax, Address
		lock inc [eax]
	}
}

inline void entrance_counter::Decrement()
{
	long volatile *Address = &Count;
	__asm {
		mov eax, Address
		lock dec [eax]
	}
}

class entrance {
public:
	entrance(entrance_counter &NewCounter) : Counter(NewCounter)
	{
		Counter.Increment();
		while (Counter.Count != 1) {                             // the compiler leaves only the test and a jump to the next instruction of this loop
		}
	}
	~entrance() { Counter.Decrement(); }

private:
	entrance_counter &Counter;
};

extern char const *const ResultTexts[];

static call_log Log(GrannyOK, 19, ResultTexts);
static entrance_counter Entrances;
static splay_tree<uint32, session *> Sessions;

static bool IsPointer(void const *Pointer) { return Pointer != 0; }

#define GRANNY_EXPORT extern "C" __declspec(dllexport) granny_result __stdcall

GRANNY_EXPORT GrannyOpenInvisibleSequence(granny Granny, granny_sequence *Sequence)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyOpenInvisibleSequence");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_sequence", sizeof(*Sequence), Sequence, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session))
			return Call.End(GrannyInvalidHandle);
		if (!IsPointer(Sequence))
			return Call.End(GrannyInvalidPointer);
		Sequence->Granny = Granny;
		return Session->OpenInvisibleSequence(Sequence, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetCurrentTime(granny Granny, real64 *Time)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetCurrentTime");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_real64", sizeof(*Time), Time, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session))
			return Call.End(GrannyInvalidHandle);
		if (!IsPointer(Time))
			return Call.End(GrannyInvalidPointer);
		return Session->GetCurrentTime(Time, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetLastResult()
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetLastResult");
	try {
		return Log.LastResult;
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetLastError()
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetLastError");
	try {
		return Log.LastError;
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}
