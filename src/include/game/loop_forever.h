// Number of loops of an animation that never ends. The same double stands in .rdata of 18 objects of the original, once before the constants of
// player_stats.h (0x136500) and once behind them (0x131ed0): a constant in a header of its own. File and object names are ours.
#ifndef GAME_LOOP_FOREVER_H
#define GAME_LOOP_FOREVER_H
#include <float.h>

static const double loop_forever = FLT_MAX;

#endif
