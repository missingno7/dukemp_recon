// ui_hdl_hud: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_HUD_E_H
#define GAME_UI_HDL_HUD_E_H
#include "game/gen/ui_handler_default_e.h"
#include "game/player_stats.h"

class ui_hdl_hud_e : public ui_handler_default_e {	// size 0x1968
public:
	player_stats_t shown;	// 0x1d4: the values on the screen
	float field_330;	// 0x330
	float boss_bar;	// 0x334: 0 hidden, 1 visible
	float shown_boss_bar;	// 0x338
	dstring_t texts[256];	// 0x33c: by identifier
	rect_t places[256];	// 0x73c: by identifier
	rect_t frame_places[32];	// 0x173c: identifiers from 300
	struct {
		int unk_0;
		int unk_4;
		bool unk_8;
	} field_193c[3];
	int ammo_width;	// 0x1960
	int power_width;	// 0x1964
	ui_hdl_hud_e();
	virtual ~ui_hdl_hud_e();
	virtual void handler();
	virtual void vf_68();
	virtual void vf_70();
	void sub_a12e0(const char *text, int line);	// line of the map information
	void sub_a1350();	// clear the map information
	void sub_a2840(bool on);	// show all views
	bool sub_a2890(int ammo);	// has the player a weapon with this ammunition?
	unsigned int sub_a28d0(unsigned int from, unsigned int to, float t);	// colour between two others
};

#endif
