// Tree of client views. The type name cview_t comes from entity_base_t::client_link (CodeView); members and methods are ours.
#ifndef CVIEW_H
#define CVIEW_H
#include "p3/p3_math.h"

class cview_t {  // size 0x98
public:
	server_t *server;    // 0x0
	matrix_t projection; // 0x4
	matrix_t camera;     // 0x44
	int visible;         // 0x84
	cview_t *parent;     // 0x88
	cview_t *children;   // 0x8c
	cview_t *next;       // 0x90
	int unk_94;          // 0x94

	cview_t();
	~cview_t();
	void draw();
	void update();
	void set_target(server_t *srv, const matrix_t *proj, const matrix_t *cam);
	void add_child(cview_t *view);
	void remove_child(cview_t *view);
};

#endif
