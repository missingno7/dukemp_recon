// unit: src/prism3d/rend_if.cpp
// replaces: void rend_update_window()
// Port: SDL makes the window and its border fit the size of the drawing area.
void rend_update_window()
{
	if (!renderer)
		return;
	r_mode_t *m = renderer->current_renderer->current_mode;
	port_window_mode(m->x_res, m->y_res, !renderer->current_renderer->is_windowed);
}
