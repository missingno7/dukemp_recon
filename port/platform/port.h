// The border between the engine and the system: everything the port needs from SDL3 goes through these functions. The side of the engine
// (src/, port/engine, port/functions) sees no header of SDL, the side of SDL (port/platform/sdl_*.cpp) none of the game.
#ifndef PORT_H
#define PORT_H
#include <stddef.h>

// Files (sdl_files.cpp). The game names its files relative to its folder. The port has two: the current folder, where it writes, and the
// folder with the data of the game (environment variable DUKEMP_DATA), which it only reads.
enum { PORT_READ, PORT_REPLACE, PORT_CHANGE };                                // CHANGE: a file of the data folder is copied first
const char *port_path(char *buf, size_t size, const char *name, int use);     // gives name itself or buf
bool port_list(const char *dir, void (*each)(void *user, const char *name), void *user);  // names of both folders, sorted; false: no such folder
void port_set_data(const char *dir);

// Clock and computer (sdl_system.cpp)
unsigned long long port_us();                                                  // the time an Android app spends in the background is left out
unsigned int port_ms();
unsigned long long port_frame_us();                                            // at the beginning of a frame: port_us(), but even while the frames keep step with the screen
unsigned long long port_counter();
unsigned int port_counts_per_us();
const char *port_platform();
int port_ram_mb();
size_t port_block_size(void *p);                                              // of malloc

// Modules (modules.cpp). A handle is what HINSTANCE is in the original.
struct HINSTANCE__ *port_open_module(const char *name);                       // runs its static constructors once; 0: not in this program
extern "C" int port_main(int argc, char **argv);                              // WinMain, port/functions/winmain.cpp; called through GetProcAddress

// Window and events (sdl_window.cpp). Coordinates are pixels of the window, which are those of the picture that the engine draws.
enum port_event_type_t { PE_KEY_DOWN, PE_KEY_UP, PE_BUTTON_DOWN, PE_BUTTON_UP, PE_POINTER, PE_WHEEL, PE_FOCUS, PE_BLUR, PE_RECT, PE_CLOSE,
	PE_FINGER_DOWN, PE_FINGER_MOVE, PE_FINGER_UP, PE_RESTORE };
struct port_event_t {
	port_event_type_t type;
	int code;          // key: number of the PC keyboard (set 1, 0x80 added for the second block), as in DirectInput; button 0-2 left, middle, right; wheel 1 or -1;
	                   // finger from 0 to PORT_FINGERS - 1
	int repeat;
	int shift, ctrl, alt;
	char text[3];      // characters of the key
	int x, y;          // pointer, finger
	int dx, dy;        // pointer: way since the last event; PE_RECT: size
};
enum { PORT_FINGERS = 10 };
bool port_next_event(port_event_t *e);                                        // PE_RESTORE: the GL context was lost, there is a new one without contents
extern void (*port_on_hide)();                                                // called before an Android app stops in the background; it may be killed there
struct HWND__ *port_window_open(const char *title);
void port_window_close();
void port_window_mode(int width, int height, bool fullscreen);                // fullscreen: covers the screen as it is, without a change of its mode
void port_window_resize(int width, int height);                                // tests: as if the player had done it
void port_screen_size(int *width, int *height);
void port_pointer_grab(bool on);                                              // hidden and without borders
void port_window_size(int *width, int *height);                               // in pixels

// Other screens than 4:3, for which the game was made. The world is framed as in the original: the angle is that of the longer side. The 2D layer (menus, displays, text) is not stretched, it stands in the middle.
void port_view_size(int width, int height);                                   // size of the picture the engine draws
void port_edges(float *x, float *y);                                          // edges of the picture when those of its 4:3 part are at 1; one of them is 1
int port_next_scale(int percent);                                             // the choices of the menu for r_scale
int port_next_rate(int rate);                                                 // the choices of the menu for r_maxfps
extern float port_widescreen;                                                 // r_widescreen, 0 to 1
extern float port_widescreen_try;                                             // the same while the menu tries another one, which is not kept yet; -1: none
float port_camera_angle(float fov);                                           // of the longer side, for the world: more than fov on a wide screen if port_widescreen is not 0; degrees
float port_menu_angle(float fov);                                             // of the longer side, for models that belong to the 2D layer: they keep their place in its 4:3 part; degrees
class vec3_t;
extern void (*port_reach)(const vec3_t &pos, float *right, float *left);                            // tests: how far a shot flies to the sides; set by game_module.cpp, see overlay.json
bool port_gl_open(int *width, int *height);
void port_gl_close();
void port_gl_swap(bool sync, float max_rate);                                 // sync: waits for the screen; max_rate: frames in a second, 0: as the screen
extern void (*port_on_swap)();                                                // tests: called when a picture is complete
void *port_gl_proc(const char *name);

// Controls on the screen for fingers: engine/touch.cpp works them, render.cpp draws them over the finished picture
struct port_control_t {
	float x, y, r;               // circle in pixels of the window
	const float (*lines)[4];     // picture: x, y, x, y from -1 to 1, up positive
	int line_count;              // up to PORT_LINES
	bool down;
	float alpha;                 // 0: is not there
	float shade;                 // not 0: no control, but a dark ground of this strength
};
enum { PORT_CONTROLS = 21, PORT_LINES = 12 };
extern port_control_t port_controls[PORT_CONTROLS];
extern bool port_controls_shown;
extern bool port_controls_in_shot;                                            // tests: port_on_swap sees them, too
bool port_wants_controls();                                                   // a screen for fingers and no gamepad
void port_finger_area(int *x, int *y, int *width, int *height);               // of the window, without the holes for cameras

// What the player can do now: include/touch_situation.h asks the game once in a frame, engine/touch.cpp shows the controls for it
enum port_offer_t { PO_PAD = 1, PO_JUMP = 2, PO_FIRE = 4, PO_KICK = 8, PO_USE = 0x10, PO_BOMB = 0x20, PO_WEAPON = 0x40, PO_LOOK = 0x80, PO_GO = 0x100, PO_MENU = 0x200 };
enum port_use_t { PU_HAND, PU_WAY, PU_LADDER_UP, PU_LADDER_DOWN };             // the last one is the impulse down, the others are up
struct port_situation_t {
	unsigned int frame;          // counts the frames of the game
	int offer;                   // port_offer_t
	port_use_t use;
	bool skip;                   // PO_GO: skips a film; otherwise it ends the view of a camera
	bool jetpack;                // PO_JUMP throws it away
	bool menu;                   // the menu is open
	const void *group;           // the line of the main menu that is open under the pointer, as NEW GAME with EASY, NORMAL, HARD in its place; 0: none
	int weapon, weapons;         // number in the hand, and a bit for each that can be chosen
	int state;                   // of the player, -1: there is none; for the tests
};
extern port_situation_t port_situation;

// Tests (talk.cpp): port/tests/play.py works the program through its standard input and output, see talk() in engine/check.cpp
bool port_talking();                                                          // the environment variable DUKEMP_TALK is set
bool port_talk_read(char *line, int size);                                    // waits for a line; false: there will be none
void port_say(const char *format, ...);                                       // a line of an answer
void port_note(const char *format, ...);                                      // a line that is kept until port_say_notes
void port_say_notes();
extern void (*port_ask)(const char *what);                                    // a question to the game; include/play_report.h

// Sound (sdl_sound.cpp): voices with a volume for each side, mixed on a thread of SDL. Samples have 16 bits; a frame has one of each channel.
struct port_voice_t;
const char *port_sound_open(int rate);                                        // 0, or the error
void port_sound_close();                                                      // deletes the voices
void port_sound_silence(bool on);                                             // from any thread; the voices go on unheard
const char *port_sound_driver();
port_voice_t *port_voice_new(const short *samples, int frames, int channels, int rate);  // copies the samples
port_voice_t *port_voice_stream(const void *file, int size);                  // Ogg Vorbis, decoded while it plays; copies the file; 0: not such a file
void port_voice_delete(port_voice_t *v);
void port_voice_play(port_voice_t *v, bool on, bool loop);                    // off and on again goes on at the same place
bool port_voice_playing(port_voice_t *v);
void port_voice_gain(port_voice_t *v, float left, float right);
void port_voice_rate(port_voice_t *v, float rate);                            // frames per second
void port_voice_seek(port_voice_t *v, int position);
void port_voice_info(port_voice_t *v, int *rate, int *frames, int *position);
struct port_ogg_t { void *ogg; int channels, rate, frames; };
bool port_ogg_open(port_ogg_t *o, const void *file, int size);
int port_ogg_read(port_ogg_t *o, short *samples);                             // all frames; closes o; gives the number of frames

// Gamepads (sdl_gamepad.cpp)
enum { PORT_PADS = 10 };
struct port_pad_t { float x, y, z, rx, ry; int right, down; unsigned int buttons; };  // -1 to 1, down and right positive; z: triggers, left - right
void port_pads_open();
int port_pads_count();                                                        // changes when one comes or goes
void port_pads_close();
const char *port_pad_name(int i);
void port_pad_read(int i, port_pad_t *p);
bool port_pad_can_rumble(int i);
void port_pad_rumble(int i, float strength);
void port_pad_test(float x, float y, int buttons);                            // tests, with DUKEMP_TEST_PAD

#endif
