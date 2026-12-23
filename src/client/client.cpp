// client.dll: process that draws the views of the local client. Class and method names: ours.
#include "plugins/basedefs.h"
#include "p3/p3_render.h"
#include "p3/if_sys.h"
#include "p3/if_message.h"
#include "p3/if_snd.h"
#include "p3/if_snd2.h"
#include "p3/if_rend.h"
#include "plugins/plugin.h"
#include "plugins/cview.h"
#include "p3/p3_image.h"
#include <windows.h>

#define CLIENT_API extern "C" __declspec(dllexport)

extern "C" void (*wm_draw)();

class client_proc_t : public dlguard_proc_t {  // size 0xd8
public:
	int unk_d0;     // 0xd0
	cview_t *root;  // 0xd4

	cview_t *get_root() { return root; }  // inferred: an inline function here puts operator delete at its original place
	void draw();
	void update();
	client_proc_t(void *handle);
	cview_t *create(cview_t *parent, int unk);
	void close(cview_t *view);
	void show(cview_t *view);
	void hide(cview_t *view);
	void render_target(cview_t *view, server_t *srv, const matrix_t *proj, const matrix_t *cam);
	virtual void dll_finish();
	virtual void handler();
	virtual void system();
};

static client_proc_t *client;

void client_proc_t::draw()
{
	wm_draw();
	root->draw();
}

void client_proc_t::update()
{
	get_root()->update();
}

client_proc_t::client_proc_t(void *handle) : dlguard_proc_t(handle)
{
	set_name("client");
	priority = -5;
	root = new cview_t;
	unk_d0 = 0;
}

cview_t *client_proc_t::create(cview_t *parent, int unk)
{
	cview_t *view = new cview_t;
	if (!parent)
		parent = root;
	parent->add_child(view);
	return view;
}

void client_proc_t::close(cview_t *view)
{
	if (view->parent)
		view->parent->remove_child(view);
	delete view;
}

void client_proc_t::show(cview_t *view)
{
	view->visible = 1;
}

void client_proc_t::hide(cview_t *view)
{
	view->visible = 0;
}

void client_proc_t::render_target(cview_t *view, server_t *srv, const matrix_t *proj, const matrix_t *cam)
{
	view->set_target(srv, proj, cam);
}

void client_proc_t::dll_finish()
{
	delete root;
}

void client_proc_t::handler()
{
	if (pending_signal == GSIG_none && rend_renderer_get_hw_state() == HS_running) {
		update();
		draw();
	}
}

void client_proc_t::system()
{
	if (pending_signal == GSIG_term && !root->children)
		signal(GSIG_kill);
}

CLIENT_API cview_t *client_create(cview_t *parent, int unk)
{
	return client->create(parent, unk);
}

CLIENT_API void client_close(cview_t *view)
{
	client->close(view);
}

CLIENT_API void client_render_target(cview_t *view, server_t *srv, const matrix_t *proj, const matrix_t *cam)
{
	client->render_target(view, srv, proj, cam);
}

CLIENT_API void client_show(cview_t *view)
{
	client->show(view);
}

CLIENT_API void client_hide(cview_t *view)
{
	client->hide(view);
}

static vprocess_t *client_register(void *handle)
{
	client = new client_proc_t(handle);
	process_add(client, 99, 0, 0);
	return client;
}

CLIENT_API vprocess_t *DLL_register(dlguard_proc_t *host, void *handle)
{
	rgb_init();
	mem_if_init(host->dll_handle);
	sys_if_init(host->dll_handle);
	inp_if_init(host->dll_handle);
	r_if_init(host->dll_handle);
	messages_if_init(host->dll_handle);
	vprocess_if_init(host->dll_handle);
	script_if_init(host->dll_handle);
	spawn_if_init(host->dll_handle);
	wm_if_init(host->dll_handle);
	snd_if_init(host->dll_handle);
	return client_register(handle);
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
	return TRUE;
}

// The interface tables are part of this file, as in pmd_dll.cpp (line records of pmd.dll).
#include "vexgen/r_if.cpp"
#include "vexgen/mem_if.cpp"
#include "vexgen/wm_if.cpp"
#include "vexgen/snd_if.cpp"
#include "vexgen/sys_if.cpp"
#include "vexgen/inp_if.cpp"
#include "vexgen/messages_if.cpp"
#include "vexgen/vprocess_if.cpp"
#include "vexgen/spawn_if.cpp"
#include "vexgen/script_if.cpp"
