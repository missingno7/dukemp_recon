// granny.dll 0x3ae10: the entry point refuses to run from the Windows directories. In the original it is the last function of the unit of the session
// class (no initialisers of its own): move it to the end of that file when it exists. The file name is ours.
#include <windows.h>
#include <stdlib.h>
#include "granny/granny_string.h"
#include "granny/text.h"

BOOL WINAPI DllMain(HINSTANCE Instance, DWORD Reason, LPVOID)
{
	BOOL Result = FALSE;
	switch (Reason) {
		case DLL_PROCESS_ATTACH: {
			char ModuleName[MAX_PATH];
			GetModuleFileName(Instance, ModuleName, sizeof(ModuleName));
			char Drive[_MAX_DRIVE];
			char Directory[_MAX_DIR];
			char Name[_MAX_FNAME];
			char Extension[_MAX_EXT];
			_splitpath(ModuleName, Drive, Directory, Name, Extension);
			string Path(Drive);
			Path += Directory;
			string File(Name);
			File += Extension;
			char WindowsDirectory[MAX_PATH];
			GetWindowsDirectory(WindowsDirectory, sizeof(WindowsDirectory));
			WindowsDirectory[TextLength(WindowsDirectory)] = '\\';
			WindowsDirectory[TextLength(WindowsDirectory)] = 0;
			char SystemDirectory[MAX_PATH];
			GetSystemDirectory(SystemDirectory, sizeof(SystemDirectory));
			if (!TextIsEqual(Path.GetText(), WindowsDirectory, false) && !TextStartsWith(Path.GetText(), SystemDirectory, false)) {
				Result = TRUE;
			} else {
				char Message[4096];
				FormatText(sizeof(Message), Message, "%s has been incorrectly installed in %s.  To avoid versioning problems, %s must always be installed in an application-specific directory, and never in a system directory.", File.GetText(), Path.GetText(), File.GetText());
				MessageBox(0, Message, "Granny Installation Alert", MB_ICONHAND);
			}
			break;
		}
		default:
			Result = TRUE;
	}
	return Result;
}
