#ifndef PRISM3D_MSJEXHND_H
#define PRISM3D_MSJEXHND_H
// Crash log. The class is the exception handler that Matt Pietrek published in Microsoft Systems Journal, April/May 1997 ("Under the
// Hood", MSJEXHND.H). Its names come from there (community); the program adds the date and the file name "prism3d.crash".
#include <windows.h>
#include <imagehlp.h>

class MSJExceptionHandler {
public:
	MSJExceptionHandler();
	~MSJExceptionHandler();

	void SetLogFileName(PTSTR pszLogFileName);

private:
	// entry point where control comes on an unhandled exception
	static LONG WINAPI MSJUnhandledExceptionFilter(PEXCEPTION_POINTERS pExceptionInfo);

	// where report info is extracted and generated
	static void GenerateExceptionReport(PEXCEPTION_POINTERS pExceptionInfo);

	// helper functions
	static LPTSTR GetExceptionString(DWORD dwCode);
	static BOOL GetLogicalAddress(PVOID addr, PTSTR szModule, DWORD len, DWORD &section, DWORD &offset);
	static void IntelStackWalk(PCONTEXT pContext);
	static void ImagehlpStackWalk(PCONTEXT pContext);
	static int __cdecl _tprintf(const TCHAR *format, ...);

	static BOOL InitImagehlpFunctions();

	// variables used by the class
	static TCHAR m_szLogFileName[MAX_PATH];
	static LPTOP_LEVEL_EXCEPTION_FILTER m_previousFilter;
	static HANDLE m_hReportFile;

	// typedefs for IMAGEHLP.DLL functions
	typedef BOOL (__stdcall *SYMINITIALIZEPROC)(HANDLE, LPSTR, BOOL);
	typedef BOOL (__stdcall *SYMCLEANUPPROC)(HANDLE);
	typedef BOOL (__stdcall *STACKWALKPROC)(DWORD, HANDLE, HANDLE, LPSTACKFRAME, LPVOID, PREAD_PROCESS_MEMORY_ROUTINE,
		PFUNCTION_TABLE_ACCESS_ROUTINE, PGET_MODULE_BASE_ROUTINE, PTRANSLATE_ADDRESS_ROUTINE);
	typedef LPVOID (__stdcall *SYMFUNCTIONTABLEACCESSPROC)(HANDLE, DWORD);
	typedef DWORD (__stdcall *SYMGETMODULEBASEPROC)(HANDLE, DWORD);
	typedef BOOL (__stdcall *SYMGETSYMFROMADDRPROC)(HANDLE, DWORD, PDWORD, PIMAGEHLP_SYMBOL);

	static SYMINITIALIZEPROC _SymInitialize;
	static SYMCLEANUPPROC _SymCleanup;
	static STACKWALKPROC _StackWalk;
	static SYMFUNCTIONTABLEACCESSPROC _SymFunctionTableAccess;
	static SYMGETMODULEBASEPROC _SymGetModuleBase;
	static SYMGETSYMFROMADDRPROC _SymGetSymFromAddr;
};

extern MSJExceptionHandler g_MSJExceptionHandler;

#endif
