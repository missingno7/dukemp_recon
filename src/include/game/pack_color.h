// Packs four components of 0 to 255, alpha in the high byte. Name ours; every argument is evaluated once per use.
#ifndef GAME_PACK_COLOR_H
#define GAME_PACK_COLOR_H

#define PACK_COLOR(r, g, b, a) (((((((a) << 8) | (r)) << 8) | (g)) << 8) | (b))

#endif
