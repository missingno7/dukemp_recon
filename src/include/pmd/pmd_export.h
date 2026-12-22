#ifndef PMD_EXPORT_H
#define PMD_EXPORT_H
// The pmd_* interface seen from its provider.
#include "pmd_model.h"
#undef P3_IF
#define P3_IF(ret, name, args) extern "C" __declspec(dllexport) ret __cdecl name args
#include "p3/if_pmd.h"
#undef P3_IF
#define P3_IF(ret, name, args) extern "C" ret (__cdecl *name) args  // as in p3_types.h

#endif
