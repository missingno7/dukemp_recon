// Records and helper objects of the monsters (class_12b838 and its children). Layouts from the code of duke_base; all names are ours.
#ifndef GAME_MONST_TYPES_H
#define GAME_MONST_TYPES_H
#include "game/game.h"
#include "game/game_types.h"
#include "game/anim_set.h"

class particle_system_t;
class free_light_e;
class actor_model_e;
class model_effect_t;

// State bits of a monster. Bit fields: `turn_clear = vf_162()` compiles to the original mask, shift and xor only in this form.
struct monst_flags_t {	// size 0x4
	unsigned int bumped : 1;	// 0x1, turned round at an obstacle
	unsigned int want_turn : 1;	// 0x2
	unsigned int turn_clear : 1;	// 0x4
	unsigned int sees_player : 1;	// 0x8
	unsigned int bit_4 : 1;	// 0x10
	unsigned int alert : 1;	// 0x20
	unsigned int idle_pending : 1;	// 0x40
	unsigned int hurt : 1;	// 0x80
	unsigned int gibbed : 1;	// 0x100
	unsigned int dead : 1;	// 0x200
	unsigned int face_attacker : 1;	// 0x400
	unsigned int explodes : 1;	// 0x800, no gibs: vf_188 instead
	unsigned int shrunk : 1;	// 0x1000
	unsigned int stomped : 1;	// 0x2000
	unsigned int bit_14 : 1;	// 0x4000
	unsigned int bit_15 : 1;	// 0x8000
	unsigned int moving : 1;	// 0x10000, on the way to the destination
	unsigned int arrived : 1;	// 0x20000
	unsigned int knocked_back : 1;	// 0x40000
	unsigned int can_morph : 1;	// 0x80000
	unsigned int can_hyper : 1;	// 0x100000
	unsigned int bit_21 : 1;	// 0x200000
	unsigned int punch_flash : 1;	// 0x400000
	unsigned int gun_light : 1;	// 0x800000
	unsigned int boss : 1;	// 0x1000000, its health is shown
	unsigned int dormant : 1;	// 0x2000000
	unsigned int restored : 1;	// 0x4000000, vf_205 is due
	unsigned int resend : 1;	// 0x8000000
	unsigned int blocked : 1;	// 0x10000000
	unsigned int alarm_others : 1;	// 0x20000000
	unsigned int bit_30 : 1;	// 0x40000000
	unsigned int bit_31 : 1;	// 0x80000000
};

// The voices of a monster.
enum { MSND_IDLE, MSND_NOTICE, MSND_2, MSND_3, MSND_PAIN, MSND_DEATH, MSND_COUNT };

struct monst_sound_t {	// size 0x24
	snd_element_t *sound;	// 0x0
	int flags;	// 0x4, for snd_new
	float interval;	// 0x8
	float wait;	// 0xc
	int priority;	// 0x10
	float min_delay;	// 0x14
	float max_delay;	// 0x18
	float delay;	// 0x1c
	bool random;	// 0x20
	bool playing;	// 0x21
	void set_delay(float min, float max)
	{
		random = true;
		min_delay = min;
		max_delay = max;
		delay = (rand() % (int)(max * 100.0f)) * 0.01f + min_delay;
	}
	void set(const char *name, entity_proc_t *server, int f = 1)
	{
		if (sound) {
			snd_delete(sound);
			sound = 0;
		}
		flags = f;
		if (strlen(name))
			sound = snd_new(name, flags, server);
		else
			sound = 0;
		if (sound && (flags & 1))
			snd_distances(sound, 400.0f, 2000.0f);
	}
};

struct monst_sounds_t {	// size 0xec
	monst_sound_t voice[MSND_COUNT];	// 0x0
	vec3_t position;	// 0xd8
	int priority;	// 0xe4, of the sound that waits
	int next;	// 0xe8, the sound that waits or -1
	monst_sounds_t()
	{
		for (int i = 0; i < MSND_COUNT; i++) {
			voice[i].sound = 0;
			voice[i].interval = 3.0f;
			voice[i].wait = 0.0f;
			voice[i].priority = 0;
			voice[i].random = false;
			voice[i].playing = false;
		}
		priority = -1;
		next = -1;
	}
	~monst_sounds_t() { LIST_CHECK(); }	// not treated as empty: the destructor of class_12b838 keeps a state for it
	void release()
	{
		for (int i = 0; i < MSND_COUNT; i++) {
			if (voice[i].sound) {
				snd_delete(voice[i].sound);
				voice[i].sound = 0;
			}
		}
	}
	void update(entity_proc_t *server, vec3_t p)
	{
		int i;
		position = p;
		float time = server->loc_tdelta;
		for (i = 0; i < MSND_COUNT; i++) {
			if (voice[i].sound) {
				float *w = &voice[i].wait;
				*w -= time;
				if (*w <= 0.0f)
					*w = 0.0f;
				if (voice[i].random == true)
					voice[i].delay -= time;
				if (!snd_playing(voice[i].sound)) {
					voice[i].playing = false;
				} else {
					voice[i].playing = true;
					snd_position(voice[i].sound, position);
				}
			}
		}
		if (next != -1) {
			if (next >= 0 && next < MSND_COUNT) {
				monst_sound_t &v = voice[next];
				if (v.sound) {
					for (i = 0; i < MSND_COUNT; i++) {
						if (voice[i].sound && snd_playing(voice[i].sound))
							snd_stop(voice[i].sound);
					}
					snd_position(v.sound, position);
					snd_play(v.sound);
				}
			}
			next = -1;
			priority = -1;
		}
	}
	// Plays a voice at once instead of the others.
	void play(int n)
	{
		if (voice[n].sound) {
			for (int i = 0; i < MSND_COUNT; i++) {
				if (voice[i].sound && snd_playing(voice[i].sound))
					snd_stop(voice[i].sound);
			}
			snd_position(voice[n].sound, position);
			snd_play(voice[n].sound);
		}
	}
	// Plays a voice at the next update unless a more important one is playing.
	void request(int n)
	{
		if (!voice[n].sound || voice[n].wait > 0.0f || voice[n].priority < priority)
			return;
		for (int i = 0; i < MSND_COUNT; i++) {
			if (voice[i].playing && voice[n].priority < voice[i].priority)
				return;
		}
		priority = voice[n].priority;
		next = n;
	}
};

// Change of a monster into a small one and back.
struct monst_morph_t {	// size 0x78
	float ground;	// 0x0
	float scale_in_start;	// 0x4
	float scale_out_end;	// 0x8
	float time;	// 0xc
	float duration;	// 0x10
	int target_level;	// 0x14
	vec3_t dimensions;	// 0x18
	vec3_t scale;	// 0x24
	char target[64];	// 0x30
	bool requested;	// 0x70
	bool active;	// 0x71
	bool finished;	// 0x72
	bool appears;	// 0x73
	bool vanishes;	// 0x74
	bool glows;	// 0x75
};

// "Hyper mode": faster for some seconds, then dead.
struct monst_hyper_t {	// size 0x28
	float time;	// 0x0
	float duration;	// 0x4
	float speed;	// 0x8
	particle_system_t *smoke;	// 0xc
	particle_system_t *sparks;	// 0x10
	float smoke_radius;	// 0x14
	float spark_radius;	// 0x18
	float spark_delay;	// 0x1c
	float smoke_delay;	// 0x20
	bool active;	// 0x24
	bool finished;	// 0x25
};

// Light of a shot.
struct monst_gun_light_t {	// size 0x28
	free_light_e *light;	// 0x0
	float time;	// 0x4
	int state;	// 0x8, 1 switch on, 2 switch off
	vec3_t position;	// 0xc
	char unk_18[16];
};

class class_12b838;

struct monst_alert_t {	// size 0x14, argument of vf_190
	int kind;	// 0x0
	vec3_t position;	// 0x4
	class_12b838 *monster;	// 0x10, who raised the alarm
};

struct monst_event_t {	// size 0x10
	vec3_t position;	// 0x0
	bool flag;	// 0xc
};

struct monst_delayed_event_t {	// size 0x1c
	int event;	// 0x0
	float delay;	// 0x4
	monst_event_t data;	// 0x8
	int next;	// 0x18
};

// Damage that covers a body, with its light and sound: 0xcc2c0..0xcca40.
class damage_effect_t {	// size 0x34
public:
	snd_element_t *sound;	// 0x4
	int type;	// 0x8
	actor_model_e *owner;	// 0xc
	float time;	// 0x10, seconds left
	bool active;	// 0x14
	model_effect_t *effect;	// 0x18
	free_light_e *light;	// 0x1c
	vec3_t light_color;	// 0x20
	float next_flicker;	// 0x2c
	bool dark;	// 0x30
	damage_effect_t();	// 0xcc2c0
	virtual ~damage_effect_t();	// 0xcc310
	static bool sub_cc360(int type);	// 0xcc360, whether bodies show this kind of damage
	void sub_cc420(entity_t *owner, int type, float time);	// 0xcc420
	float get_time() const { return time; }	// existence and name inferred: the value goes through the FPU in 0x31be0
	int sub_cc770();	// 0xcc770
	bool sub_cc780();	// 0xcc780, active or fading out
	void sub_cc7b0(entity_proc_t *server);	// 0xcc7b0
	void sub_cca40(const vec3_t &camera, float frame_time);	// 0xcca40
};
void precache_damage_effect(entity_proc_t *server, int type);	// 0xcc390

const int MONST_ANIM_COUNT = 66;
extern const char *monst_anim_names[];

class monst_anim_set_t : public anim_set_t {	// size 0x20
public:
	virtual int find_id(const char *name)
	{
		int i = 0;
		while (i < MONST_ANIM_COUNT) {
			if (_stricmp(name, monst_anim_names[i++]) == 0)
				return i - 1;
		}
		return -1;
	}
};

#endif
