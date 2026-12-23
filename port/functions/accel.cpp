// unit: src/p3shared/accel.cpp
// replaces: inline void accel_table_t::flush()
// Port: without `inline'. Visual C++ also makes an ordinary function of an exported inline one; this is the only such function that other units call.
void accel_table_t::flush()
{
	accel_table.remove_all();
}
