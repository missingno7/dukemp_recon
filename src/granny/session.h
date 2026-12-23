// The object behind a "granny" handle. No original name survives; names are ours.
#ifndef GRANNY_SESSION_H
#define GRANNY_SESSION_H
#include "granny/call_log.h"

typedef uint32 granny;                                           // type name from the log (0x6e03c)
struct granny_sequence {                                         // 8 bytes (GrannyOpenSequence reports the size to the log)
	granny Granny;
	uint32 Sequence;
};

class session {
public:
	granny_result OpenInvisibleSequence(granny_sequence *Sequence, call_log_entry &Call);   // 0x328f0
	granny_result GetCurrentTime(real64 *Time, call_log_entry &Call);              // 0x35520
};

#endif
