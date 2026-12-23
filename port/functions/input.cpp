// unit: src/prism3d/input.cpp
// replaces: P3_EXPORT void inp_cursor_set(float x, float y)
// Port: -1 to 1 is the part of 4:3 in the middle, where menus and text stand (render_device_t::ortho); beside it the numbers go on.
P3_EXPORT void inp_cursor_set(float x, float y)
{
	int width, height;
	float right, top;

	rend_get_params(&width, &height, 0);
	port_edges(&right, &top);
	triggers[TR_MOUSE_X].amount = (x * 2.0f / (float)width - 1.0f) * right;
	triggers[TR_MOUSE_Y].amount = (1.0f - y * 2.0f / (float)height) * top;
}
