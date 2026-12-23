// ui_hdl_security_cam: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_SECURITY_CAM_E_H
#define GAME_UI_HDL_SECURITY_CAM_E_H
#include "game/gen/ui_handler_default_e.h"

class ui_view_e;
class ui_hdl_security_cam_e : public ui_handler_default_e {	// size 0x214
public:
	int buttons[16];	// 0x1d4, name ours
	ui_hdl_security_cam_e();
	virtual ~ui_hdl_security_cam_e();
	virtual void handler();
	virtual bool vf_65(ui_view_e *view, int message, void *data, void *extra);
	virtual void vf_68();
	virtual void vf_69();
	virtual void vf_70();
};

#endif
