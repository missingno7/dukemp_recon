// NOT the Windows API. The few types and functions that units of the engine use beside their own logic; list with the units: docs/ARCHITECTURE.md.
// What is declared here is implemented in port/platform on SDL3 or the C library. Do not add to it to make a device driver compile: write a new one.
#ifndef PORT_WINDOWS_H
#define PORT_WINDOWS_H
#include <malloc.h>
#include <stdint.h>

#define WINAPI
#define APIENTRY
#define CALLBACK
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
typedef int BOOL;
typedef unsigned int DWORD;
typedef void *LPVOID;
typedef void *HANDLE;
typedef struct HINSTANCE__ *HINSTANCE;
typedef HINSTANCE HMODULE;
typedef struct HWND__ *HWND;

#ifdef __cplusplus  // the units of the Bink decoder are C; what they use is at the end
// Modules (vexgen/*.cpp): the table of names of a module that is linked into the program. port/engine/modules.cpp
void *GetProcAddress(HMODULE module, const char *name);

// The memory pool of core.cpp
#define MEM_COMMIT 0x1000
#define MEM_RELEASE 0x8000
#define PAGE_READWRITE 4
inline void *VirtualAlloc(void *, unsigned int size, int, int) { return calloc(1, size); }
inline void VirtualFree(void *p, unsigned int, int) { free(p); }
inline int GetLastError() { return errno; }

// vfs_zip.cpp: one lock per archive
struct CRITICAL_SECTION { void *mutex; };
void InitializeCriticalSection(CRITICAL_SECTION *);
void DeleteCriticalSection(CRITICAL_SECTION *);
void EnterCriticalSection(CRITICAL_SECTION *);
void LeaveCriticalSection(CRITICAL_SECTION *);

// The pointer: prism3d/input.cpp
struct tagPOINT { int x, y; };
typedef tagPOINT POINT;
void GetCursorPos(POINT *);
void SetCursorPos(int x, int y);
void ShowCursor(BOOL);
inline void SetCursor(void *) {}
void SetCapture(HWND);
void ReleaseCapture();

// The message loop: PeekMessage hands the events of SDL to the engine and never gives a message. port/engine/window.cpp
struct MSG { unsigned int message; };
#define PM_REMOVE 1
#define WM_QUIT 0x12
BOOL PeekMessage(MSG *, HWND, unsigned int, unsigned int, unsigned int);
inline void TranslateMessage(const MSG *) {}
inline void DispatchMessage(const MSG *) {}

// rend_if.cpp: size of the screen; the repainting is a matter of the system
struct RECT { int left, top, right, bottom; };
enum { RDW_INVALIDATE = 1, RDW_ERASE = 4, RDW_ALLCHILDREN = 0x80, RDW_UPDATENOW = 0x100, RDW_ERASENOW = 0x200, RDW_FRAME = 0x400 };
void GetWindowRect(HWND, RECT *);
inline HWND GetDesktopWindow() { return 0; }
inline void RedrawWindow(HWND, const RECT *, void *, unsigned int) {}

// sys.cpp: types of a structure that modules get and none reads
typedef void *WNDPROC;
typedef long LRESULT;
typedef unsigned int UINT;
typedef size_t WPARAM, LPARAM;

// Drives: duke_base/game_module.cpp looks for the CD
enum { DRIVE_UNKNOWN, DRIVE_NO_ROOT_DIR, DRIVE_REMOVABLE, DRIVE_FIXED, DRIVE_REMOTE, DRIVE_CDROM };
inline int GetDriveType(const char *) { return DRIVE_NO_ROOT_DIR; }
inline unsigned int GetLogicalDriveStrings(unsigned int size, char *names) { if (size) *names = 0; return 1; }  // an empty list ends with a zero, too
inline BOOL GetVolumeInformation(const char *, char *, unsigned int, unsigned int *, unsigned int *, unsigned int *, char *, unsigned int) { return FALSE; }

// duke_base/bitmap_file.cpp: head of a .bmp file
#pragma pack(push, 2)
struct BITMAPFILEHEADER { unsigned short bfType; unsigned int bfSize; unsigned short bfReserved1, bfReserved2; unsigned int bfOffBits; };
#pragma pack(pop)
struct BITMAPINFOHEADER { unsigned int biSize; int biWidth, biHeight; unsigned short biPlanes, biBitCount; unsigned int biCompression, biSizeImage; int biXPelsPerMeter, biYPelsPerMeter; unsigned int biClrUsed, biClrImportant; };
struct BITMAPINFO { BITMAPINFOHEADER bmiHeader; unsigned int bmiColors[1]; };

typedef int INT32;  // p3shared/jpeg.cpp
#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif

#define RGB(r, g, b) 0  // the units take it away again with #undef
#endif

// Granny (src/granny, port/granny/win32.cpp): files that are only read, clocks. Its game never starts the thread that reads ahead in a movie.
#ifdef __cplusplus
extern "C" {
#endif
typedef union { int64_t QuadPart; } LARGE_INTEGER;
BOOL QueryPerformanceFrequency(LARGE_INTEGER *per_second);
BOOL QueryPerformanceCounter(LARGE_INTEGER *now);
unsigned int timeGetTime(void);
void Sleep(unsigned int ms);
#define INVALID_HANDLE_VALUE ((HANDLE)(size_t)-1)
enum { GENERIC_READ = 1, FILE_SHARE_READ = 1, FILE_SHARE_WRITE = 2, OPEN_EXISTING = 3, FILE_ATTRIBUTE_NORMAL = 0x80, FILE_FLAG_SEQUENTIAL_SCAN = 0x8000000, FILE_BEGIN = 0, FILE_CURRENT = 1 };
HANDLE CreateFileA(const char *name, unsigned int access, unsigned int share, void *security, unsigned int how, unsigned int flags, HANDLE like);
BOOL ReadFile(HANDLE file, void *to, unsigned int size, DWORD *read, void *);
DWORD SetFilePointer(HANDLE file, int position, int *high, unsigned int from);
BOOL CloseHandle(HANDLE file);
typedef unsigned int (*LPTHREAD_START_ROUTINE)(void *);
static inline HANDLE CreateThread(void *security, unsigned int stack, LPTHREAD_START_ROUTINE start, void *user, unsigned int flags, DWORD *id) { return 0; }
typedef struct { unsigned short wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; } SYSTEMTIME;
void GetLocalTime(SYSTEMTIME *);
void GetSystemTime(SYSTEMTIME *);
#ifdef __cplusplus
}
#endif
#endif
