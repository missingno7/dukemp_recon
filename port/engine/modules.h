#ifndef PORT_MODULES_H
#define PORT_MODULES_H
struct port_symbol_t { const char *name; void *address; };
typedef void (*port_constructor_t)();
struct port_module_t {
	const char *name;                    // as in sys.ini
	const port_symbol_t *symbols;
	port_constructor_t *first, *last;    // static constructors, in the order of config/link.json
	const char *needs;                   // the module that the DLL was linked with: Windows loads it first
	bool open;
};
extern port_module_t port_modules[];     // build: modules_table.cpp
#endif
