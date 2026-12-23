// granny.dll 0x14c0-0xebc0: the exported functions. The file name is ours; names of functions and argument types are original (exports, error log).
#include "granny/lock_counter.h"
#include "granny/geometry_constants.h"
#include "granny/session.h"
#include "granny/text.h"

class entrance_counter {
public:
	entrance_counter() : Count(0) {}
	~entrance_counter() {}
	void Increment() { lock_increment(&Count); }
	void Decrement() { lock_decrement(&Count); }
	long volatile Count;
};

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
char const *const ResultTexts[] = {                              // 0x5f1c8, one for each result
	"GrannyOK: No errors",
	"GrannyUnknownError: The error state is indeterminate",
	"GrannyOutOfHandles: No handle values left for an Open operation",
	"GrannyOutOfMemory: No memory left for an operation",
	"GrannyInvalidCall: A function was called at an illegal time",
	"GrannyInvalidPointer: A bad pointer was encountered",
	"GrannyInvalidHandle: A bad handle was encountered",
	"GrannyInvalidIndex: An out-of-range index was encountered",
	"GrannyInvalidFlags: An illegal flag was encountered",
	"GrannyInvalidString: An illegal string was encountered",
	"GrannyMismatchedHandles: Handles that should have matched didn't",
	"GrannyMismatchedVersions: The .h file used doesn't match the .dll",
	"GrannyNoTextureFormats: No texture formats were allowed",
	"GrannyUnableToReadFromFile: A required file could not be read from",
	"GrannyUnableToParseFile: A required file had bad data",
	"GrannyUnableToFindData: A required file was missing requested data",
	"GrannyUnableToWriteToFile: A required file could not be written to",
	"GrannyOperationNotSupported: An internal operation is not supported",
	"GrannyOperationFailure: An internal operation failed unexpectedly",
	"GrannyEntered: A diagnostic API-entrance message",
};

// The open sessions by their numbers. The constructor and the destructor are not inline: the initialiser 0x1770 and the exit function 0x1790 call them,
// and the constructor is the first function of the file (STRONG). That the class is derived from the tree is a HYPOTHESIS.
class session_table : public splay_tree<uint32, session *> {
public:
	session_table();                                             // 0x17a0
	~session_table();                                            // 0x38a50, the same code as ~splay_tree
};

static call_log Log(GrannyOK, 19, ResultTexts);
static entrance_counter Entrances;
static session_table Sessions;

session_table::session_table()
{
}

session_table::~session_table()
{
}

static bool IsPointer(void const *Pointer) { return Pointer != 0; }

#define GRANNY_EXPORT extern "C" __declspec(dllexport) granny_result __stdcall

GRANNY_EXPORT GrannyOpenVersion(char const *Version, char const *Platform, char const *Date, char const *Copyright, granny *Granny)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyOpenVersion");
	if (Call.IsDetailed()) {
		Call.Argument("granny_string", Version ? TextLength(Version) + 1 : 0, Version, true);
		Call.Argument("granny_string", Platform ? TextLength(Platform) + 1 : 0, Platform, true);
		Call.Argument("granny_string", Date ? TextLength(Date) + 1 : 0, Date, true);
		Call.Argument("granny_string", Copyright ? TextLength(Copyright) + 1 : 0, Copyright, true);
		Call.Argument("granny", sizeof(*Granny), Granny, false);
	}
	try {
		if (!IsPointer(Version)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Platform)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Date)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Copyright)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!TextIsEqual(Version, "1.2b", true) || !TextIsEqual(Platform, "win32", true) || !TextIsEqual(Date, "10-4-2000", true)
			|| !TextIsEqual(Copyright, "(C) Copyright 1999-2000 RAD Game Tools, Inc.  All Rights Reserved.", true)) {
			return Call.End(11);                                 // GrannyMismatchedVersions
		}
		if (!IsPointer(Granny)) {
			return Call.End(GrannyInvalidPointer);
		}
		session *Session = new session(Call);
		if (!Session) {
			return Call.End(GrannyOutOfMemory);
		}
		if (!AddHandle(Sessions, *Granny, Session)) {
			delete Session;
			return Call.End(GrannyOutOfHandles);
		}
		if (!Session->ResetFileSystem((void *)*Granny)) {
			delete Session;
			Sessions.Take(*Granny, Session);
			return Call.End(GrannyOutOfMemory);
		}
		return Call.End(GrannyOK);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

// Near: the original calls splay_tree::Remove(iterator by reference) at 0xe9f0; our header only has Remove(node *).
GRANNY_EXPORT GrannyClose(granny Granny)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyClose");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Sessions.Take(Granny, Session)) {
			delete Session;
			return Call.End(GrannyOK);
		}
		return Call.End(GrannyInvalidHandle);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyOpenModel(granny Granny, char const *FileName, granny_model *Model)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyOpenModel");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_string", FileName ? TextLength(FileName) + 1 : 0, FileName, true);
		Call.Argument("granny_model", sizeof(*Model), Model, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(FileName)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Model)) {
			return Call.End(GrannyInvalidPointer);
		}
		Model->Granny = Granny;
		return Session->OpenModel(Model, FileName, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyCloseModel(granny_model Model)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyCloseModel");
	if (Call.IsDetailed()) {
		Call.Argument("granny_model", sizeof(Model), &Model, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Model.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->CloseModel(Model, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyOpenAnimation(granny Granny, char const *FileName, granny_animation *Animation)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyOpenAnimation");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_string", FileName ? TextLength(FileName) + 1 : 0, FileName, true);
		Call.Argument("granny_animation", sizeof(*Animation), Animation, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(FileName)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Animation)) {
			return Call.End(GrannyInvalidPointer);
		}
		Animation->Granny = Granny;
		return Session->OpenAnimation(Animation, FileName, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyCloseAnimation(granny_animation Animation)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyCloseAnimation");
	if (Call.IsDetailed()) {
		Call.Argument("granny_animation", sizeof(Animation), &Animation, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Animation.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->CloseAnimation(Animation, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyOpenSequence(granny_model Model, granny_sequence *Sequence)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyOpenSequence");
	if (Call.IsDetailed()) {
		Call.Argument("granny_model", sizeof(Model), &Model, true);
		Call.Argument("granny_sequence", sizeof(*Sequence), Sequence, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Model.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Sequence)) {
			return Call.End(GrannyInvalidPointer);
		}
		Sequence->Granny = Model.Granny;
		return Session->OpenSequence(Sequence, Model, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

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

GRANNY_EXPORT GrannyCloseSequence(granny_sequence Sequence)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyCloseSequence");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->CloseSequence(Sequence, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetFilesytem(granny Granny, open_callback Open, close_callback Close, seek_callback Seek, read_callback Read)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetFilesytem");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_open_file_callback", sizeof(Open), &Open, true);
		Call.Argument("granny_close_file_callback", sizeof(Close), &Close, true);
		Call.Argument("granny_seek_file_callback", sizeof(Seek), &Seek, true);
		Call.Argument("granny_read_file_callback", sizeof(Read), &Read, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Open)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Close)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Seek)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Read)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->SetFilesystem(Open, Close, Seek, Read, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyResetFilesystem(granny Granny)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyResetFilesystem");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->ResetFilesystem(Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyAllowTextureFormat(granny Granny, uint32 Format)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyAllowTextureFormat");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_texture_format", sizeof(Format), &Format, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Format >= 16) {
			return Call.End(GrannyInvalidIndex);
		}
		return Session->AllowTextureFormat(Format, 1, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyDisallowTextureFormat(granny Granny, uint32 Format)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyDisallowTextureFormat");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_texture_format", sizeof(Format), &Format, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Format >= 16) {
			return Call.End(GrannyInvalidIndex);
		}
		return Session->AllowTextureFormat(Format, 0, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetNewTexturesLeft(granny Granny, uint32 *Count)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetNewTexturesLeft");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_uint32", sizeof(*Count), Count, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Count)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetNewTexturesLeft(Count, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyLockNextNewTexture(granny Granny, granny_new_texture *Texture)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyLockNextNewTexture");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_new_texture", sizeof(*Texture), Texture, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Texture)) {
			return Call.End(GrannyInvalidPointer);
		}
		Texture->Granny = Granny;
		return Session->LockNextNewTexture(Texture, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyUnlockNewTexture(granny_new_texture const *Texture, uint32 Cookie)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyUnlockNewTexture");
	if (Call.IsDetailed()) {
		Call.Argument("granny_new_texture", sizeof(*Texture), Texture, false);
		Call.Argument("granny_uint32", sizeof(Cookie), &Cookie, true);
	}
	try {
		if (!IsPointer(Texture)) {
			return Call.End(GrannyInvalidPointer);
		}
		session *Session;
		if (!Sessions.Get(Texture->Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->UnlockNewTexture(Texture, Cookie, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetExpiredTexturesLeft(granny Granny, uint32 *Count)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetExpiredTexturesLeft");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_uint32", sizeof(*Count), Count, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Count)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetExpiredTexturesLeft(Count, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetNextExpiredTextureCookie(granny Granny, uint32 *Cookie)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetNextExpiredTextureCookie");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_uint32", sizeof(*Cookie), Cookie, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Cookie)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetNextExpiredTextureCookie(Cookie, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyRenewAllTextures(granny Granny)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyRenewAllTextures");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->RenewAllTextures(Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyLockSequenceForRendering(granny_sequence Sequence, uint32 Present, granny_sequence *Lock)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyLockSequenceForRendering");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_rendering_state_present", sizeof(Present), &Present, true);
		Call.Argument("granny_rendering_lock", sizeof(*Lock), Lock, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Present & 0xffffffc0) {
			return Call.End(8);
		}
		if (!IsPointer(Lock)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->LockSequenceForRendering(Sequence, Present, Lock, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetRenderingStatesLeft(granny_sequence Lock, uint32 *Count)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetRenderingStatesLeft");
	if (Call.IsDetailed()) {
		Call.Argument("granny_rendering_lock", sizeof(Lock), &Lock, true);
		Call.Argument("granny_uint32", sizeof(*Count), Count, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Lock.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Count)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetRenderingStatesLeft(Count, Lock, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyLockNextRenderingState(granny_sequence Lock, rendering_state *State)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyLockNextRenderingState");
	if (Call.IsDetailed()) {
		Call.Argument("granny_rendering_lock", sizeof(Lock), &Lock, true);
		Call.Argument("granny_rendering_state", sizeof(*State), State, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Lock.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(State)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->LockNextRenderingState(State, Lock, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyLockRenderingStateTexture(rendering_state *State, granny_new_texture *Texture)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyLockRenderingStateTexture");
	if (Call.IsDetailed()) {
		Call.Argument("granny_rendering_state", sizeof(*State), State, false);
		Call.Argument("granny_new_texture", sizeof(*Texture), Texture, false);
	}
	try {
		if (!IsPointer(State)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Texture)) {
			return Call.End(GrannyInvalidPointer);
		}
		session *Session;
		if (!Sessions.Get(State->Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		Texture->Granny = State->Sequence.Granny;
		return Session->LockRenderingStateTexture(Texture, State, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyUnlockRenderingStateTexture(rendering_state *State, granny_new_texture *Texture, uint32 Cookie)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyUnlockRenderingStateTexture");
	if (Call.IsDetailed()) {
		Call.Argument("granny_rendering_state", sizeof(*State), State, false);
		Call.Argument("granny_new_texture", sizeof(*Texture), Texture, false);
		Call.Argument("granny_uint32", sizeof(Cookie), &Cookie, true);
	}
	try {
		if (!IsPointer(State)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Texture)) {
			return Call.End(GrannyInvalidPointer);
		}
		session *Session;
		if (!Sessions.Get(State->Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->UnlockRenderingStateTexture(Texture, State, Cookie, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyUnlockRenderingState(rendering_state const *State)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyUnlockRenderingState");
	if (Call.IsDetailed()) {
		Call.Argument("granny_rendering_state", sizeof(*State), State, false);
	}
	try {
		if (!IsPointer(State)) {
			return Call.End(GrannyInvalidPointer);
		}
		session *Session;
		if (!Sessions.Get(State->Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->UnlockRenderingState(State, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyUnlockRendering(granny_sequence Lock)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyUnlockRendering");
	if (Call.IsDetailed()) {
		Call.Argument("granny_rendering_lock", sizeof(Lock), &Lock, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Lock.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->UnlockRendering(Lock, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetToolCoordinateSystemForModel(granny_model Model, real32 *Position, real32 *Orientation)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetToolCoordinateSystemForModel");
	if (Call.IsDetailed()) {
		Call.Argument("granny_model", sizeof(Model), &Model, true);
		Call.Argument("granny_real32", sizeof(*Position), Position, false);
		Call.Argument("granny_real32", sizeof(*Orientation), Orientation, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Model.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Position)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Orientation)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetToolCoordinateSystemForModel(Model, Position, Orientation, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetToolCoordinateSystemForAnimation(granny_animation Animation, real32 *Position, real32 *Orientation)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetToolCoordinateSystemForAnimation");
	if (Call.IsDetailed()) {
		Call.Argument("granny_animation", sizeof(Animation), &Animation, true);
		Call.Argument("granny_real32", sizeof(*Position), Position, false);
		Call.Argument("granny_real32", sizeof(*Orientation), Orientation, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Animation.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Position)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Orientation)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetToolCoordinateSystemForAnimation(Animation, Position, Orientation, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyTransformModel(granny_model Model, real32 const *Rotation, real32 const *Translation)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyTransformModel");
	if (Call.IsDetailed()) {
		Call.Argument("granny_model", sizeof(Model), &Model, true);
		Call.Argument("granny_real32_array", 0, &Rotation, true);
		Call.Argument("granny_real32_array", 0, &Translation, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Model.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Rotation)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Translation)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->TransformModel(Model, Rotation, Translation, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyTransformAnimation(granny_animation Animation, real32 const *Rotation, real32 const *Translation)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyTransformAnimation");
	if (Call.IsDetailed()) {
		Call.Argument("granny_animation", sizeof(Animation), &Animation, true);
		Call.Argument("granny_real32_array", 0, &Rotation, true);
		Call.Argument("granny_real32_array", 0, &Translation, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Animation.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Rotation)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Translation)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->TransformAnimation(Animation, Rotation, Translation, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyRecommendTransform(granny Granny, real32 const *First, real32 const *Second, real32 const *Third, real32 const *Fourth, real32 *Rotation, real32 *Translation)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyRecommendTransform");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_real32_array", 0, &First, true);
		Call.Argument("granny_real32_array", 0, &Second, true);
		Call.Argument("granny_real32_array", 0, &Third, true);
		Call.Argument("granny_real32_array", 0, &Fourth, true);
		Call.Argument("granny_real32", sizeof(*Rotation), Rotation, false);
		Call.Argument("granny_real32", sizeof(*Translation), Translation, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(First)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Second)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Third)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Fourth)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Rotation)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Translation)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->RecommendTransform(First, Second, Third, Fourth, Rotation, Translation, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetNewMeshesLeft(granny Granny, uint32 *Count)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetNewMeshesLeft");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_uint32", sizeof(*Count), Count, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Count)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetNewMeshesLeft(Count, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyLockNextNewMesh(granny Granny, uint32 Present, rendering_state *State)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyLockNextNewMesh");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_rendering_state_present", sizeof(Present), &Present, true);
		Call.Argument("granny_rendering_state", sizeof(*State), State, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Present & 0xffffffc0) {
			return Call.End(8);
		}
		if (!IsPointer(State)) {
			return Call.End(GrannyInvalidPointer);
		}
		State->Lock.Granny = Granny;
		return Session->LockNextNewMesh(Present, State, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyUnlockNewMesh(rendering_state const *State, uint32 Cookie)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyUnlockNewMesh");
	if (Call.IsDetailed()) {
		Call.Argument("granny_rendering_state", sizeof(*State), State, false);
		Call.Argument("granny_uint32", sizeof(Cookie), &Cookie, true);
	}
	try {
		if (!IsPointer(State)) {
			return Call.End(GrannyInvalidPointer);
		}
		session *Session;
		if (!Sessions.Get(State->Lock.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->UnlockNewMesh(State, Cookie, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetExpiredMeshesLeft(granny Granny, uint32 *Count)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetExpiredMeshesLeft");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_uint32", sizeof(*Count), Count, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Count)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetExpiredMeshesLeft(Count, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetNextExpiredMeshCookie(granny Granny, uint32 *Cookie)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetNextExpiredMeshCookie");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_uint32", sizeof(*Cookie), Cookie, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Cookie)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetNextExpiredMeshCookie(Cookie, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyRenewAllMeshes(granny Granny)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyRenewAllMeshes");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->RenewAllMeshes(Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyAddAnimation(granny_sequence Sequence, granny_animation Animation)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyAddAnimation");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_animation", sizeof(Animation), &Animation, true);
	}
	try {
		granny Granny = Sequence.Granny;
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Animation.Granny != Granny) {
			return Call.End(GrannyMismatchedHandles);
		}
		return Session->AddAnimation(Sequence, Animation, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyAddControlledAnimation(granny_sequence Sequence, granny_animation Animation, granny_control *Control)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyAddControlledAnimation");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_animation", sizeof(Animation), &Animation, true);
		Call.Argument("granny_control", sizeof(*Control), Control, false);
	}
	try {
		granny Granny = Sequence.Granny;
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Animation.Granny != Granny) {
			return Call.End(GrannyMismatchedHandles);
		}
		if (!IsPointer(Control)) {
			return Call.End(GrannyInvalidPointer);
		}
		Control->Granny = Sequence.Granny;
		return Session->AddControlledAnimation(Control, Sequence, Animation, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyAddControlledRebasedAnimation(granny_sequence Sequence, granny_animation Animation, granny_model From, granny_model To, granny_control *Control)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyAddControlledRebasedAnimation");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_animation", sizeof(Animation), &Animation, true);
		Call.Argument("granny_model", sizeof(From), &From, true);
		Call.Argument("granny_model", sizeof(To), &To, true);
		Call.Argument("granny_control", sizeof(*Control), Control, false);
	}
	try {
		granny Granny = Sequence.Granny;
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Animation.Granny != Granny) {
			return Call.End(GrannyMismatchedHandles);
		}
		if (From.Granny != Granny) {
			return Call.End(GrannyMismatchedHandles);
		}
		if (To.Granny != Granny) {
			return Call.End(GrannyMismatchedHandles);
		}
		if (!IsPointer(Control)) {
			return Call.End(GrannyInvalidPointer);
		}
		Control->Granny = Sequence.Granny;
		return Session->AddControlledRebasedAnimation(Control, Sequence, Animation, From, To, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyAddControlledIK(granny_sequence Sequence, uint32 FirstBone, uint32 LastBone, granny_sequence Target, uint32 TargetBone, real64 Duration, granny_control *Control)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyAddControlledIK");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_uint32", sizeof(FirstBone), &FirstBone, true);
		Call.Argument("granny_uint32", sizeof(LastBone), &LastBone, true);
		Call.Argument("granny_sequence", sizeof(Target), &Target, true);
		Call.Argument("granny_uint32", sizeof(TargetBone), &TargetBone, true);
		Call.Argument("granny_real64", sizeof(Duration), &Duration, true);
		Call.Argument("granny_control", sizeof(*Control), Control, false);
	}
	try {
		granny Granny = Sequence.Granny;
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Target.Granny != Granny) {
			return Call.End(GrannyMismatchedHandles);
		}
		if (!IsPointer(Control)) {
			return Call.End(GrannyInvalidPointer);
		}
		Control->Granny = Sequence.Granny;
		return Session->AddControlledIK(Control, Sequence, FirstBone, LastBone, Target, TargetBone, Duration, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyHasControlExpired(granny_control Control, uint32 *Expired)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyHasControlExpired");
	if (Call.IsDetailed()) {
		Call.Argument("granny_control", sizeof(Control), &Control, true);
		Call.Argument("granny_bool", sizeof(*Expired), Expired, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Control.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Expired)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->HasControlExpired(Expired, Control, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyReleaseControlledAnimation(granny_control Control)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyReleaseControlledAnimation");
	if (Call.IsDetailed()) {
		Call.Argument("granny_control", sizeof(Control), &Control, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Control.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->ReleaseControlledAnimation(Control, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyRemoveControlledAnimation(granny_control Control)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyRemoveControlledAnimation");
	if (Call.IsDetailed()) {
		Call.Argument("granny_control", sizeof(Control), &Control, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Control.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->RemoveControlledAnimation(Control, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyRemoveUncontrolledAnimations(granny_sequence Sequence)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyRemoveUncontrolledAnimations");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->RemoveUncontrolledAnimations(Sequence, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetAnimationParameter(granny_control Control, uint32 Parameter, real64 *Value)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetAnimationParameter");
	if (Call.IsDetailed()) {
		Call.Argument("granny_control", sizeof(Control), &Control, true);
		Call.Argument("granny_animation_parameter", sizeof(Parameter), &Parameter, true);
		Call.Argument("granny_real64", sizeof(*Value), Value, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Control.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Value)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetAnimationParameter(Value, Parameter, Control, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetAnimationParameter(granny_control Control, uint32 Parameter, real64 Value)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetAnimationParameter");
	if (Call.IsDetailed()) {
		Call.Argument("granny_control", sizeof(Control), &Control, true);
		Call.Argument("granny_animation_parameter", sizeof(Parameter), &Parameter, true);
		Call.Argument("granny_real64", sizeof(Value), &Value, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Control.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->SetAnimationParameter(Value, Parameter, Control, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetControlPriority(granny_control Control, real32 Priority)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetControlPriority");
	if (Call.IsDetailed()) {
		Call.Argument("granny_control", sizeof(Control), &Control, true);
		Call.Argument("granny_real32", sizeof(Priority), &Priority, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Control.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->SetControlPriority(Control, Priority, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetSequencePosition(granny_sequence Sequence, real32 const *Position)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetSequencePosition");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_real32_array", 0, &Position, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Position)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->SetSequencePosition(Sequence, Position, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetSequenceOrientationQ(granny_sequence Sequence, real32 const *Orientation)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetSequenceOrientationQ");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_real32_array", 0, &Orientation, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Orientation)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->SetSequenceOrientationQ(Sequence, Orientation, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetSequenceOrientationM(granny_sequence Sequence, real32 const *Orientation)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetSequenceOrientationM");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_real32_array", 0, &Orientation, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Orientation)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->SetSequenceOrientationM(Sequence, Orientation, Call);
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

GRANNY_EXPORT GrannyAdvanceTime(granny Granny, real64 Time)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyAdvanceTime");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_real64", sizeof(Time), &Time, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->AdvanceTime(Time, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyOpenPose(granny Granny, uint32 BoneCount, granny_pose *Pose)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyOpenPose");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_uint32", sizeof(BoneCount), &BoneCount, true);
		Call.Argument("granny_pose", sizeof(*Pose), Pose, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Pose)) {
			return Call.End(GrannyInvalidPointer);
		}
		Pose->Granny = Granny;
		return Session->OpenPose(Granny, BoneCount, Pose, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyClosePose(granny_pose Pose)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyClosePose");
	if (Call.IsDetailed()) {
		Call.Argument("granny_pose", sizeof(Pose), &Pose, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Pose.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->ClosePose(Pose, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetPoseRelative(granny_pose Pose, uint32 Relative)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetPoseRelative");
	if (Call.IsDetailed()) {
		Call.Argument("granny_pose", sizeof(Pose), &Pose, true);
		Call.Argument("granny_bool", sizeof(Relative), &Relative, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Pose.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->SetPoseRelative(Pose, Relative, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetPoseBoneName(granny_pose Pose, uint32 Bone, char const *Name)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetPoseBoneName");
	if (Call.IsDetailed()) {
		Call.Argument("granny_pose", sizeof(Pose), &Pose, true);
		Call.Argument("granny_uint32", sizeof(Bone), &Bone, true);
		Call.Argument("granny_string", Name ? TextLength(Name) + 1 : 0, Name, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Pose.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Name)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->SetPoseBoneName(Pose, Bone, Name, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetPoseBoneIndexFromName(granny_pose Pose, char const *Name, uint32 *Bone)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetPoseBoneIndexFromName");
	if (Call.IsDetailed()) {
		Call.Argument("granny_pose", sizeof(Pose), &Pose, true);
		Call.Argument("granny_string", Name ? TextLength(Name) + 1 : 0, Name, true);
		Call.Argument("granny_uint32", sizeof(*Bone), Bone, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Pose.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Name)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Bone)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetPoseBoneIndexFromName(Pose, Name, Bone, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyCopyPoseBoneFromSequence(granny_pose Pose, granny_sequence Sequence, uint32 Bone)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyCopyPoseBoneFromSequence");
	if (Call.IsDetailed()) {
		Call.Argument("granny_pose", sizeof(Pose), &Pose, true);
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_uint32", sizeof(Bone), &Bone, true);
	}
	try {
		granny Granny = Pose.Granny;
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Sequence.Granny != Granny) {
			return Call.End(GrannyMismatchedHandles);
		}
		return Session->CopyPoseBoneFromSequence(Pose, Sequence, Bone, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyCopyPoseBonesFromSequence(granny_pose Pose, granny_sequence Sequence)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyCopyPoseBonesFromSequence");
	if (Call.IsDetailed()) {
		Call.Argument("granny_pose", sizeof(Pose), &Pose, true);
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
	}
	try {
		granny Granny = Pose.Granny;
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Sequence.Granny != Granny) {
			return Call.End(GrannyMismatchedHandles);
		}
		return Session->CopyPoseBonesFromSequence(Pose, Sequence, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetPoseBonePosition(granny_pose Pose, uint32 Bone, real32 const *Position, uint32 Operation)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetPoseBonePosition");
	if (Call.IsDetailed()) {
		Call.Argument("granny_pose", sizeof(Pose), &Pose, true);
		Call.Argument("granny_uint32", sizeof(Bone), &Bone, true);
		Call.Argument("granny_real32_array", 0, &Position, true);
		Call.Argument("granny_transform_operation", sizeof(Operation), &Operation, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Pose.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Position)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (Operation >= 3) {
			return Call.End(GrannyInvalidIndex);
		}
		return Session->SetPoseBonePosition(Pose, Bone, Position, Operation, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetPoseBoneOrientationQ(granny_pose Pose, uint32 Bone, real32 const *Orientation, uint32 Operation)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetPoseBoneOrientationQ");
	if (Call.IsDetailed()) {
		Call.Argument("granny_pose", sizeof(Pose), &Pose, true);
		Call.Argument("granny_uint32", sizeof(Bone), &Bone, true);
		Call.Argument("granny_real32_array", 0, &Orientation, true);
		Call.Argument("granny_transform_operation", sizeof(Operation), &Operation, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Pose.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Orientation)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (Operation >= 3) {
			return Call.End(GrannyInvalidIndex);
		}
		return Session->SetPoseBoneOrientationQ(Pose, Bone, Orientation, Operation, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetPoseBoneOrientationM(granny_pose Pose, uint32 Bone, real32 const *Orientation, uint32 Operation)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetPoseBoneOrientationM");
	if (Call.IsDetailed()) {
		Call.Argument("granny_pose", sizeof(Pose), &Pose, true);
		Call.Argument("granny_uint32", sizeof(Bone), &Bone, true);
		Call.Argument("granny_real32_array", 0, &Orientation, true);
		Call.Argument("granny_transform_operation", sizeof(Operation), &Operation, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Pose.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Orientation)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (Operation >= 3) {
			return Call.End(GrannyInvalidIndex);
		}
		return Session->SetPoseBoneOrientationM(Pose, Bone, Orientation, Operation, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetPoseBoneScaleShearM(granny_pose Pose, uint32 Bone, real32 const *ScaleShear, uint32 Operation)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetPoseBoneScaleShearM");
	if (Call.IsDetailed()) {
		Call.Argument("granny_pose", sizeof(Pose), &Pose, true);
		Call.Argument("granny_uint32", sizeof(Bone), &Bone, true);
		Call.Argument("granny_real32_array", 0, &ScaleShear, true);
		Call.Argument("granny_transform_operation", sizeof(Operation), &Operation, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Pose.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(ScaleShear)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (Operation >= 3) {
			return Call.End(GrannyInvalidIndex);
		}
		return Session->SetPoseBoneScaleShearM(Pose, Bone, ScaleShear, Operation, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyAddControlledPose(granny_sequence Sequence, granny_pose Pose, real64 Duration, granny_control *Control)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyAddControlledPose");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_pose", sizeof(Pose), &Pose, true);
		Call.Argument("granny_real64", sizeof(Duration), &Duration, true);
		Call.Argument("granny_control", sizeof(*Control), Control, false);
	}
	try {
		granny Granny = Sequence.Granny;
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Pose.Granny != Granny) {
			return Call.End(GrannyMismatchedHandles);
		}
		if (!IsPointer(Control)) {
			return Call.End(GrannyInvalidPointer);
		}
		Control->Granny = Sequence.Granny;
		return Session->AddControlledPose(Sequence, Pose, Duration, Control, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyWearSequence(granny_sequence Wearer, granny_sequence Worn)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyWearSequence");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Wearer), &Wearer, true);
		Call.Argument("granny_sequence", sizeof(Worn), &Worn, true);
	}
	try {
		granny Granny = Wearer.Granny;
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Worn.Granny != Granny) {
			return Call.End(GrannyMismatchedHandles);
		}
		return Session->WearSequence(Wearer, Worn, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyStopWearingSequence(granny_sequence Sequence)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyStopWearingSequence");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->StopWearingSequence(Sequence, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyAttachSequence(granny_sequence Sequence, uint32 Bone, granny_sequence Other, uint32 OtherBone, uint32 Degrees, uint32 OtherDegrees)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyAttachSequence");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_uint32", sizeof(Bone), &Bone, true);
		Call.Argument("granny_sequence", sizeof(Other), &Other, true);
		Call.Argument("granny_uint32", sizeof(OtherBone), &OtherBone, true);
		Call.Argument("granny_degrees_of_freedom", sizeof(Degrees), &Degrees, true);
		Call.Argument("granny_degrees_of_freedom", sizeof(OtherDegrees), &OtherDegrees, true);
	}
	try {
		granny Granny = Sequence.Granny;
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Other.Granny != Granny) {
			return Call.End(GrannyMismatchedHandles);
		}
		if (Degrees & 0xfffffe00) {
			return Call.End(8);
		}
		if (OtherDegrees & 0xfffffe00) {
			return Call.End(8);
		}
		return Session->AttachSequence(Sequence, Bone, Other, OtherBone, Degrees, OtherDegrees, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyDetachSequence(granny_sequence Sequence)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyDetachSequence");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->DetachSequence(Sequence, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetSequenceEnabled(granny_sequence Sequence, uint32 *Enabled)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetSequenceEnabled");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_bool", sizeof(*Enabled), Enabled, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Enabled)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetSequenceEnabled(Enabled, Sequence, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetSequenceEnabled(granny_sequence Sequence, uint32 Enabled)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetSequenceEnabled");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_bool", sizeof(Enabled), &Enabled, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->SetSequenceEnabled(Enabled ? true : false, Sequence, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetSequenceAccumulating(granny_sequence Sequence, uint32 *Accumulating)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetSequenceAccumulating");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_bool", sizeof(*Accumulating), Accumulating, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Accumulating)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetSequenceAccumulating(Accumulating, Sequence, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetSequenceAccumulating(granny_sequence Sequence, uint32 Accumulating)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetSequenceAccumulating");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_bool", sizeof(Accumulating), &Accumulating, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->SetSequenceAccumulating(Accumulating ? true : false, Sequence, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySplitSequence(granny_sequence Sequence, uint32 Bone, granny_sequence *Result)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySplitSequence");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_uint32", sizeof(Bone), &Bone, true);
		Call.Argument("granny_sequence", sizeof(*Result), Result, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Result)) {
			return Call.End(GrannyInvalidPointer);
		}
		Result->Granny = Sequence.Granny;
		return Session->SplitSequence(Sequence, Bone, Result, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetBoneCount(granny_sequence Sequence, uint32 *Count)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetBoneCount");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_uint32", sizeof(*Count), Count, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Count)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetBoneCount(Count, Sequence, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetBoneIndexFromName(granny_sequence Sequence, char const *Name, uint32 *Index)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetBoneIndexFromName");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_string", Name ? TextLength(Name) + 1 : 0, Name, true);
		Call.Argument("granny_uint32", sizeof(*Index), Index, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Name)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Index)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetBoneIndexFromName(Index, Name, Sequence, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetBoneState(granny_sequence Sequence, uint32 Bone, uint32 Present, granny_transform_state *State)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetBoneState");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_uint32", sizeof(Bone), &Bone, true);
		Call.Argument("granny_transform_state_present", sizeof(Present), &Present, true);
		Call.Argument("granny_transform_state", sizeof(*State), State, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Present & 0xfffffe00) {
			return Call.End(8);
		}
		if (!IsPointer(State)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetBoneState(State, Sequence, Bone, Present, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetBoneTreeState(granny_sequence Sequence, uint32 Bone, uint32 Present, granny_transform_state *State)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetBoneTreeState");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_uint32", sizeof(Bone), &Bone, true);
		Call.Argument("granny_transform_state_present", sizeof(Present), &Present, true);
		Call.Argument("granny_transform_state", sizeof(*State), State, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Present & 0xfffffe00) {
			return Call.End(8);
		}
		if (!IsPointer(State)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetBoneTreeState(State, Sequence, Bone, Present, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyLockSequenceForRayIntersection(granny_sequence Sequence, real32 const *Origin, real32 const *Direction, granny_sequence *Lock)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyLockSequenceForRayIntersection");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_real32_array", 0, &Origin, true);
		Call.Argument("granny_real32_array", 0, &Direction, true);
		Call.Argument("granny_intersection_lock", sizeof(*Lock), Lock, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Origin)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Direction)) {
			return Call.End(GrannyInvalidPointer);
		}
		if (!IsPointer(Lock)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->LockSequenceForRayIntersection(Sequence, Origin, Direction, Lock, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetIntersectionsLeft(granny_sequence Lock, uint32 *Count)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetIntersectionsLeft");
	if (Call.IsDetailed()) {
		Call.Argument("granny_intersection_lock", sizeof(Lock), &Lock, true);
		Call.Argument("granny_uint32", sizeof(*Count), Count, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Lock.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Count)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetIntersectionsLeft(Lock, Count, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetNextIntersection(granny_sequence Lock, intersection_info *Result)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetNextIntersection");
	if (Call.IsDetailed()) {
		Call.Argument("granny_intersection_lock", sizeof(Lock), &Lock, true);
		Call.Argument("granny_intersection", sizeof(*Result), Result, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Lock.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Result)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetNextIntersection(Lock, Result, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyUnlockIntersection(granny_sequence Lock)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyUnlockIntersection");
	if (Call.IsDetailed()) {
		Call.Argument("granny_intersection_lock", sizeof(Lock), &Lock, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Lock.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		return Session->UnlockIntersection(Lock, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetPreference(granny Granny, uint32 Preference, uint32 *Value)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetPreference");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_preference", sizeof(Preference), &Preference, true);
		Call.Argument("granny_uint32", sizeof(*Value), Value, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Preference >= 4) {
			return Call.End(GrannyInvalidIndex);
		}
		if (!IsPointer(Value)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetPreference(Value, Preference, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetPreference(granny Granny, uint32 Preference, uint32 Value)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetPreference");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_preference", sizeof(Preference), &Preference, true);
		Call.Argument("granny_uint32", sizeof(Value), &Value, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Preference >= 4) {
			return Call.End(GrannyInvalidIndex);
		}
		return Session->SetPreference(Value, Preference, Call);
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

GRANNY_EXPORT GrannyExplainErrorCode(granny_result Result, char const **Explanation)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyExplainErrorCode");
	if (Call.IsDetailed()) {
		Call.Argument("granny_result", sizeof(Result), &Result, true);
		Call.Argument("granny_string", sizeof(*Explanation), Explanation, false);
	}
	try {
		if (Result >= 20) {
			return Call.End(GrannyInvalidIndex);
		}
		if (!IsPointer(Explanation)) {
			return Call.End(GrannyInvalidPointer);
		}
		*Explanation = ResultTexts[Result];
		if (!*Explanation) {
			return Call.End(GrannyOperationFailure);
		}
		return Call.End(GrannyOK);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetUserData(granny Granny, uint32 Index, uint32 *Data)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetUserData");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_user_data_index", sizeof(Index), &Index, true);
		Call.Argument("granny_uint32", sizeof(*Data), Data, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Index >= 8) {
			return Call.End(GrannyInvalidIndex);
		}
		if (!IsPointer(Data)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetUserData(Data, Index, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetUserData(granny Granny, uint32 Index, uint32 Data)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetUserData");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_user_data_index", sizeof(Index), &Index, true);
		Call.Argument("granny_uint32", sizeof(Data), &Data, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Index >= 8) {
			return Call.End(GrannyInvalidIndex);
		}
		return Session->SetUserData(Data, Index, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetModelUserData(granny_model Model, uint32 Index, uint32 *Data)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetModelUserData");
	if (Call.IsDetailed()) {
		Call.Argument("granny_model", sizeof(Model), &Model, true);
		Call.Argument("granny_user_data_index", sizeof(Index), &Index, true);
		Call.Argument("granny_uint32", sizeof(*Data), Data, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Model.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Index >= 8) {
			return Call.End(GrannyInvalidIndex);
		}
		if (!IsPointer(Data)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetModelUserData(Data, Index, Model, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetModelUserData(granny_model Model, uint32 Index, uint32 Data)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetModelUserData");
	if (Call.IsDetailed()) {
		Call.Argument("granny_model", sizeof(Model), &Model, true);
		Call.Argument("granny_user_data_index", sizeof(Index), &Index, true);
		Call.Argument("granny_uint32", sizeof(Data), &Data, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Model.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Index >= 8) {
			return Call.End(GrannyInvalidIndex);
		}
		return Session->SetModelUserData(Data, Index, Model, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetAnimationUserData(granny_animation Animation, uint32 Index, uint32 *Data)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetAnimationUserData");
	if (Call.IsDetailed()) {
		Call.Argument("granny_animation", sizeof(Animation), &Animation, true);
		Call.Argument("granny_user_data_index", sizeof(Index), &Index, true);
		Call.Argument("granny_uint32", sizeof(*Data), Data, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Animation.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Index >= 8) {
			return Call.End(GrannyInvalidIndex);
		}
		if (!IsPointer(Data)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetAnimationUserData(Data, Index, Animation, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetAnimationUserData(granny_animation Animation, uint32 Index, uint32 Data)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetAnimationUserData");
	if (Call.IsDetailed()) {
		Call.Argument("granny_animation", sizeof(Animation), &Animation, true);
		Call.Argument("granny_user_data_index", sizeof(Index), &Index, true);
		Call.Argument("granny_uint32", sizeof(Data), &Data, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Animation.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Index >= 8) {
			return Call.End(GrannyInvalidIndex);
		}
		return Session->SetAnimationUserData(Data, Index, Animation, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetSequenceUserData(granny_sequence Sequence, uint32 Index, uint32 *Data)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetSequenceUserData");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_user_data_index", sizeof(Index), &Index, true);
		Call.Argument("granny_uint32", sizeof(*Data), Data, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Index >= 8) {
			return Call.End(GrannyInvalidIndex);
		}
		if (!IsPointer(Data)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetSequenceUserData(Data, Index, Sequence, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannySetSequenceUserData(granny_sequence Sequence, uint32 Index, uint32 Data)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetSequenceUserData");
	if (Call.IsDetailed()) {
		Call.Argument("granny_sequence", sizeof(Sequence), &Sequence, true);
		Call.Argument("granny_user_data_index", sizeof(Index), &Index, true);
		Call.Argument("granny_uint32", sizeof(Data), &Data, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Sequence.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Index >= 8) {
			return Call.End(GrannyInvalidIndex);
		}
		return Session->SetSequenceUserData(Data, Index, Sequence, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetControlUserData(granny_control Control, uint32 Index, uint32 *Data)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetControlUserData");
	if (Call.IsDetailed()) {
		Call.Argument("granny_control", sizeof(Control), &Control, true);
		Call.Argument("granny_user_data_index", sizeof(Index), &Index, true);
		Call.Argument("granny_uint32", sizeof(*Data), Data, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Control.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Index >= 8) {
			return Call.End(GrannyInvalidIndex);
		}
		if (!IsPointer(Data)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetControlUserData(Data, Index, Control, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

// The setter calls the getter (as the original does): nothing is stored.
GRANNY_EXPORT GrannySetControlUserData(granny_control Control, uint32 Index, uint32 Data)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetControlUserData");
	if (Call.IsDetailed()) {
		Call.Argument("granny_control", sizeof(Control), &Control, true);
		Call.Argument("granny_user_data_index", sizeof(Index), &Index, true);
		Call.Argument("granny_uint32", sizeof(Data), &Data, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Control.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Index >= 8) {
			return Call.End(GrannyInvalidIndex);
		}
		return Session->GetControlUserData(&Data, Index, Control, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyGetPoseUserData(granny_pose Pose, uint32 Index, uint32 *Data)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyGetPoseUserData");
	if (Call.IsDetailed()) {
		Call.Argument("granny_pose", sizeof(Pose), &Pose, true);
		Call.Argument("granny_user_data_index", sizeof(Index), &Index, true);
		Call.Argument("granny_uint32", sizeof(*Data), Data, false);
	}
	try {
		session *Session;
		if (!Sessions.Get(Pose.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Index >= 8) {
			return Call.End(GrannyInvalidIndex);
		}
		if (!IsPointer(Data)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->GetPoseUserData(Pose, Data, Index, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

// The setter calls the getter (as the original does): nothing is stored.
GRANNY_EXPORT GrannySetPoseUserData(granny_pose Pose, uint32 Index, uint32 Data)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannySetPoseUserData");
	if (Call.IsDetailed()) {
		Call.Argument("granny_pose", sizeof(Pose), &Pose, true);
		Call.Argument("granny_user_data_index", sizeof(Index), &Index, true);
		Call.Argument("granny_uint32", sizeof(Data), &Data, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Pose.Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (Index >= 8) {
			return Call.End(GrannyInvalidIndex);
		}
		return Session->GetPoseUserData(Pose, &Data, Index, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyRegisterTextureHandler(granny Granny, cas::texture_handler *Handler)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyRegisterTextureHandler");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_extension_pointer", 0, &Handler, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Handler)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->RegisterTextureHandler(Handler, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}

GRANNY_EXPORT GrannyRegisterTextureConverter(granny Granny, cas::texture_converter *Converter)
{
	entrance Entrance(Entrances);
	call_log_entry Call(Log, "GrannyRegisterTextureConverter");
	if (Call.IsDetailed()) {
		Call.Argument("granny", sizeof(Granny), &Granny, true);
		Call.Argument("granny_extension_pointer", 0, &Converter, true);
	}
	try {
		session *Session;
		if (!Sessions.Get(Granny, Session)) {
			return Call.End(GrannyInvalidHandle);
		}
		if (!IsPointer(Converter)) {
			return Call.End(GrannyInvalidPointer);
		}
		return Session->RegisterTextureConverter(Converter, Call);
	} catch (...) {
		return Call.End(GrannyUnknownError);
	}
}
