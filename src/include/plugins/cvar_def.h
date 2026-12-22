// cvar_t of the engine as the initialised variables of ds8.dll, dx8.dll and gl.dll prove it: a type word at 0x60 and
// a user pointer at 0xcc (size 0xd0). p3_defs.h has def_text[68] and no user pointer. Struct name and field names: ours.
#ifndef CVAR_DEF_H
#define CVAR_DEF_H

struct cvar_def_t {  // size 0xd0
	char name[32];         // 0x0
	char def_text[64];     // 0x20
	int type;              // 0x60  0: integer, 1: float, 2: string
	bool (*callback)(cvar_def_t *cvar, const char *value);  // 0x64  checks a new value
	bool archive;          // 0x68
	bool read_only;        // 0x69
	char unk_6a[74];       // 0x6a
	const char *value;     // 0xb4
	const char *def_value; // 0xb8
	cvar_def_t *target;    // 0xbc
	int unk_c0[3];         // 0xc0
	void *user;            // 0xcc

	const char *get_value() { return target ? target->get_value() : read_only ? def_value : value; }
};

extern "C" {
extern int (*cvar_register_variable)(cvar_def_t *cvar, int flags);
extern cvar_def_t *(*cvar_get)(const char *name);
extern int (*cvar_link)(cvar_def_t *cvar, cvar_def_t *target);
}

#endif
