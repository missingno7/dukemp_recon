// monst_talker_mgr: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MONST_TALKER_MGR_E_H
#define GAME_MONST_TALKER_MGR_E_H
#include "game/gen/class_137000.h"

class class_12b838;
extern const char *classname_monst_talker_mgr;

struct monst_talker_t {	// size 0x8
	class_12b838 *monster;	// 0x0
	monst_talker_t *next;	// 0x4
};

class monst_talker_mgr_e : public class_137000 {	// size 0xa74
public:
	monst_talker_t *first;	// 0xa64
	int count;	// 0xa68
	float talk_time;	// 0xa6c, of the next talk
	monst_talker_t *current;	// 0xa70
	monst_talker_mgr_e();
	virtual ~monst_talker_mgr_e();
	virtual const char *get_classname() { return classname_monst_talker_mgr; }
	virtual const char *get_default_name() { return classname_monst_talker_mgr; }
	virtual void c_handler();
	void add(class_12b838 *monster);	// 0x38a70
	void remove(class_12b838 *monster, bool all);	// 0x38ae0
	bool can_talk(monst_talker_t *talker);	// 0x38bc0
};

#endif
