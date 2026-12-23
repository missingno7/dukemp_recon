// On the PC only, for work on the port: a crash writes the addresses of the calls to stderr; port/tools/trace.py makes names of them.
#ifdef _WIN32
#include <windows.h>
#include <stdio.h>

static LONG WINAPI crashed(EXCEPTION_POINTERS *e)
{
	char *base = (char *)GetModuleHandle(0);
	CONTEXT c = *e->ContextRecord;

	fprintf(stderr, "crash %08lx access %p\n", e->ExceptionRecord->ExceptionCode, (void *)(e->ExceptionRecord->NumberParameters > 1 ? e->ExceptionRecord->ExceptionInformation[1] : 0));
	for (int i = 0; i < 40 && c.Rip; i++) {
		fprintf(stderr, "at %llx\n", (unsigned long long)(c.Rip - (DWORD64)base));
		DWORD64 image, frame;
		void *data;
		PRUNTIME_FUNCTION f = RtlLookupFunctionEntry(c.Rip, &image, 0);
		if (f)
			RtlVirtualUnwind(UNW_FLAG_NHANDLER, image, c.Rip, f, &c, &data, &frame, 0);
		else {
			if (IsBadReadPtr((void *)c.Rsp, 8))
				break;
			c.Rip = *(DWORD64 *)c.Rsp;  // a call of a wrong address
			c.Rsp += 8;
		}
	}
	fflush(stderr);
	TerminateProcess(GetCurrentProcess(), 3);
	return EXCEPTION_EXECUTE_HANDLER;
}

extern "C" void port_crash_log() { SetUnhandledExceptionFilter(crashed); }
#else
extern "C" void port_crash_log() {}
#endif
