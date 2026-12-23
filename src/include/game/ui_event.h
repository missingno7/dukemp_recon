// Input event handed to ui_view_e::vf_78; layout from the ui handlers, names ours.
#ifndef GAME_UI_EVENT_H
#define GAME_UI_EVENT_H

struct ui_event_t {	// size 0x14
	int type;	// 0x0: 2 = key; set to 0 once handled
	int field_4;	// 0x4
	bool down;	// 0x8
	char unk_9[3];
	unsigned short key;	// 0xc: DirectInput key code
	unsigned char ch;	// 0xe
	int field_10;	// 0x10
};

#endif
