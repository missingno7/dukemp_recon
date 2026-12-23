// NOT the Windows API: what prism3d/hw.cpp names. The network is started by nobody, see docs/ARCHITECTURE.md.
#ifndef PORT_WINSOCK_H
#define PORT_WINSOCK_H
#include <windows.h>
struct WSADATA { int unused; };
inline int WSAStartup(int, WSADATA *) { return 0; }
inline int WSACleanup() { return 0; }
#endif
