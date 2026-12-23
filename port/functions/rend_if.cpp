// unit: src/prism3d/rend_if.cpp
// replaces: void rend_update_window()
// Port: the window covers the screen, or has the size in r_mode if r_fullscreen is 0. The only mode is the size that it then has.
void rend_update_window()
{
	if (!renderer)
		return;
	r_mode_t *m = renderer->current_renderer->current_mode;
	int width = 640, height = 480;
	sscanf(r_mode.get_string(), "%dx%d", &width, &height);
	port_window_mode(width, height, !renderer->current_renderer->is_windowed);
	port_window_size(&width, &height);
	m->x_res = width;
	m->y_res = height;
}
