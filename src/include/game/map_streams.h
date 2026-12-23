// Vertex streams of the packets of a map whose vertices or colors change in every frame: the table is the same in the data
// of fader_entity, water and wave_effector (0x16d7e0, 0x16f23c, 0x16f3ec), so the original had it in a header. Names are ours.
#ifndef GAME_MAP_STREAMS_H
#define GAME_MAP_STREAMS_H
#include "p3/p3_render.h"

// type, flags (1: changes), size, stride, channel
static sdesc_t map_sdesc[] = {
	{ 1, 0, 12, 0, 0 },
	{ 2, 0, 12, 0, 0 },
	{ 3, 0, 4, 0, 0 },
	{ 4, 0, 8, 0, 0 },
	{ 4, 0, 8, 0, 1 },
	{ 0, 0, 2, 0, 0 },
	{ 3, 1, 4, 0, 0 },
	{ 1, 1, 12, 0, 0 },
};

static sdesc_t *map_vertex[] = { &map_sdesc[0] };
static sdesc_t *map_moving_vertex[] = { &map_sdesc[7] };
static sdesc_t *map_normal[] = { &map_sdesc[1] };
static sdesc_t *map_color[] = { &map_sdesc[2] };
static sdesc_t *map_light_color[] = { &map_sdesc[6] };
static sdesc_t *map_coord[] = { &map_sdesc[3], &map_sdesc[4] };
static sdesc_t *map_index[] = { &map_sdesc[5] };

static const pdesc_t color_desc = { { { 1, map_index }, { 1, map_vertex }, { 1, map_normal }, { 1, map_light_color }, { 1, map_coord } } };	// the colors change
static const pdesc_t color_lmap_desc = { { { 1, map_index }, { 1, map_vertex }, { 1, map_normal }, { 1, map_light_color }, { 2, map_coord } } };
static const pdesc_t vertex_desc = { { { 1, map_index }, { 1, map_moving_vertex }, { 1, map_normal }, { 1, map_color }, { 1, map_coord } } };	// the vertices change
static const pdesc_t vertex_lmap_desc = { { { 1, map_index }, { 1, map_moving_vertex }, { 1, map_normal }, { 1, map_color }, { 2, map_coord } } };

#endif
