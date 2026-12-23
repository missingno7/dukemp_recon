// granny.dll 0x2f770-0x2f880: the number of the current frame. A unit of its own: it has the initialisers of the common header and one of its
// own, and no other function. The file name is ours.
#include "granny/granny_types.h"
#include "granny/controller.h"

inline uint32 FirstFrame() { return 1; }                         // hypothesis: any initialiser that is not a constant gives 0x2f870

uint32 FrameNumber = FirstFrame();                               // 0x75ee4
bool field_75ee8;                                                // 0x75ee8
