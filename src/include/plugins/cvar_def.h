// Console variables of the plugins: cvar_t of the engine and the functions of the console interface that take one.
#ifndef CVAR_DEF_H
#define CVAR_DEF_H
#include "p3/p3_defs.h"

extern "C" {
extern int (*cvar_register_variable)(cvar_t *cvar, int flags);
extern cvar_t *(*cvar_get)(const char *name);
extern int (*cvar_link)(cvar_t *cvar, cvar_t *target);
}

#endif
