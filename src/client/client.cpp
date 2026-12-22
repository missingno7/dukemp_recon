// client.dll: process that draws the views of the local client. Class and method names: ours.
#include "plugins/plugin.h"
#include "plugins/cview.h"
#include "p3/if_rend.h"
#include "p3/p3_image.h"
#include "p3/p3_defs.h"

#define CLIENT_API extern "C" __declspec(dllexport)

extern "C" void (*wm_draw)();

// Not used by any code; the original has it in its data (0x4010).
cvar_t r_screen_size = { "r_screen_size", "1.0", 1, 0, true };

class client_proc_t : public dlguard_proc_t {  // size 0xd8
public:
	int unk_d0;     // 0xd0
	cview_t *root;  // 0xd4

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

static client_proc_t *client_proc;

void client_proc_t::draw()
{
	wm_draw();
	root->draw();
}

void client_proc_t::update()
{
	root->update();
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
	return client_proc->create(parent, unk);
}

CLIENT_API void client_close(cview_t *view)
{
	client_proc->close(view);
}

CLIENT_API void client_render_target(cview_t *view, server_t *srv, const matrix_t *proj, const matrix_t *cam)
{
	client_proc->render_target(view, srv, proj, cam);
}

CLIENT_API void client_show(cview_t *view)
{
	client_proc->show(view);
}

CLIENT_API void client_hide(cview_t *view)
{
	client_proc->hide(view);
}

static vprocess_t *client_register(void *handle)
{
	client_proc = new client_proc_t(handle);
	process_add(client_proc, 99, 0, 0);
	return client_proc;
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
