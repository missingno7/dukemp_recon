// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_129CD8_H
#define GAME_CLASS_129CD8_H
#include "game/gen/class_12bbc0.h"

class class_129cd8 : public class_12bbc0 {	// size 0x135c
public:
	int field_ee0;	// 0xee0
	char unk_ee4[772];
	float field_11e8;	// 0x11e8
	char unk_11ec[4];
	snd_element_t *field_11f0;	// 0x11f0
	bool field_11f4;	// 0x11f4
	int field_11f8;	// 0x11f8
	bool field_11fc;	// 0x11fc
	int field_1200;	// 0x1200
	bool field_1204;	// 0x1204
	int field_1208;	// 0x1208
	bool field_120c;	// 0x120c
	int field_1210;	// 0x1210
	bool field_1214;	// 0x1214
	int field_1218;	// 0x1218
	bool field_121c;	// 0x121c
	int field_1220;	// 0x1220
	bool field_1224;	// 0x1224
	int field_1228;	// 0x1228
	bool field_122c;	// 0x122c
	int field_1230;	// 0x1230
	bool field_1234;	// 0x1234
	int field_1238;	// 0x1238
	char unk_123c[8];
	int field_1244;	// 0x1244
	bool field_1248;	// 0x1248
	bool field_1249;	// 0x1249
	bool field_124a;	// 0x124a
	int field_124c;	// 0x124c
	int field_1250;	// 0x1250
	int field_1254;	// 0x1254
	int field_1258;	// 0x1258
	int field_125c;	// 0x125c
	char unk_1260[28];
	float field_127c;	// 0x127c
	float field_1280;	// 0x1280
	float field_1284;	// 0x1284
	float field_1288;	// 0x1288
	float field_128c;	// 0x128c
	float field_1290;	// 0x1290
	char unk_1294[8];
	int field_129c;	// 0x129c
	float field_12a0;	// 0x12a0
	float field_12a4;	// 0x12a4
	int field_12a8;	// 0x12a8
	float field_12ac;	// 0x12ac
	float field_12b0;	// 0x12b0
	int field_12b4;	// 0x12b4
	float field_12b8;	// 0x12b8
	float field_12bc;	// 0x12bc
	int field_12c0;	// 0x12c0
	float field_12c4;	// 0x12c4
	float field_12c8;	// 0x12c8
	int field_12cc;	// 0x12cc
	float field_12d0;	// 0x12d0
	float field_12d4;	// 0x12d4
	int field_12d8;	// 0x12d8
	float field_12dc;	// 0x12dc
	float field_12e0;	// 0x12e0
	char unk_12e4[48];
	int field_1314;	// 0x1314
	int field_1318;	// 0x1318
	int field_131c;	// 0x131c
	int field_1320;	// 0x1320
	int field_1324;	// 0x1324
	int field_1328;	// 0x1328
	bool field_132c;	// 0x132c
	float field_1330;	// 0x1330
	float field_1334;	// 0x1334
	int field_1338;	// 0x1338
	int field_133c;	// 0x133c
	float field_1340;	// 0x1340
	int field_1344;	// 0x1344
	int field_1348;	// 0x1348
	float field_134c;	// 0x134c
	int field_1350;	// 0x1350
	int field_1354;	// 0x1354
	int field_1358;	// 0x1358
	class_129cd8();
	virtual ~class_129cd8();
	virtual const char *get_default_name();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void vf_147();
	virtual void vf_148();
	virtual void vf_149();
	virtual void vf_151();
	virtual void vf_152();
	virtual void vf_154();
	virtual void vf_168();
	virtual void vf_170();
	virtual void vf_175();
	virtual void vf_179();
	virtual bool vf_180();
	virtual void vf_190(const monst_alert_t *a1);
	virtual void vf_192(bool a1, bool a2, int a3, int a4);
	virtual void vf_193();
	virtual bool vf_195();
	virtual bool vf_196();
	virtual void vf_199(int a1);
	virtual const char *vf_204();
	virtual void vf_205();
	virtual monst_anim_set_t *vf_206();
	virtual void vf_207(int a1, const monst_event_t *a2);
	virtual bool vf_214();	// slot 214
	virtual void vf_215(int a1);	// slot 215
	virtual void vf_216();	// slot 216
	virtual void vf_217();	// slot 217
	void sub_25bc0();
};

#endif
