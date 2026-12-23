// Input event handed to ui_view_e::vf_78. The program (prism3d/ui.h) has the same structure with its own message of the keyboard; names ours.
#ifndef GAME_UI_EVENT_H
#define GAME_UI_EVENT_H

enum { UIE_NONE, UIE_POINTER, UIE_KEY, UIE_JOY };

struct ui_event_t {	// size 0x14
	int type;	// 0x0: UIE_NONE when somebody has used it
	union {
		struct {
			float x, y;	// 0x4
			int button;	// 0xc, 0: only moved
			bool down;	// 0x10
		} pointer;
		struct {
			int field_4;	// 0x4
			bool down;	// 0x8
			char unk_9[3];
			unsigned short code;	// 0xc: DirectInput key code
			unsigned char ch;	// 0xe
			unsigned char flags;	// 0xf
		} key;
		struct {
			bool dir[4];	// 0x4: left, right, up, down
			bool down;	// 0x8
			int buttons;	// 0xc
		} joy;
	};
};

#endif
