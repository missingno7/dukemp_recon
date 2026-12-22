// Client views: every view shows one server through one camera. Names: ours.
#include "plugins/cview.h"
#include "p3/if_rend.h"

extern "C" void (*snd_listener)(const vec3_t *pos, const matrix_t *axes, const vec3_t *velocity);
extern "C" void (*spawn_draw_server)(server_t *srv, const vec3_t *eye);

cview_t::cview_t()
{
	unk_94 = 0;
	next = 0;
	parent = 0;
	children = 0;
	server = 0;
	visible = 0;
}

cview_t::~cview_t()
{
}

void cview_t::draw()
{
	if (visible == 1 && server) {
		vec3_t eye, velocity;
		rend_clear_stack();
		rend_camera_push(&camera, &projection);
		eye.set(0.0f, 0.0f, 0.0f);
		rend_get_camera(&eye);
		velocity.set(0.0f, 0.0f, 0.0f);
		snd_listener(&eye, rend_camera_inverse(), &velocity);
		spawn_draw_server(server, &eye);
		rend_camera_pop();
		server = 0;
	}
	for (cview_t *v = children; v; v = v->next)
		v->draw();
}

void cview_t::update()
{
	for (cview_t *v = children; v; v = v->next)
		v->update();
}

void cview_t::set_target(server_t *srv, const matrix_t *proj, const matrix_t *cam)
{
	server = srv;
	projection = *proj;
	camera = *cam;
}

void cview_t::add_child(cview_t *view)
{
	view->next = children;
	view->children = 0;
	view->parent = this;
	children = view;
}

void cview_t::remove_child(cview_t *view)
{
	if (children == view) {
		children = view->next;
	} else {
		cview_t *v = children;
		while (v) {
			if (v->next == view) {
				v->next = view->next;
				break;
			}
			v = v->next;
		}
	}
	view->parent = 0;
	view->next = 0;
}
