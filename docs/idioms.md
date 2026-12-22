# Source idioms proven by strict matches

| Idiom | Effect | Where |
|---|---|---|
| `if (c) return true; return false;` | `mov al,1` / `xor al,al` branches; `return c;` gives setcc or `mov eax,1` | quat_t::operator== |
| `x /= l; y /= l; z /= l;` | the optimizer builds one reciprocal; do not write `1/l` yourself (p3builder shows three divisions) | quat_t::normalize |
| `return *this = a * b;` | no reload of `this` for the return value | quat_t::rmul, lmul |
| by-value `const float operator[](int) const` | copies through the FPU instead of integer moves | quat_t |
| `evalue_def_t C::evd_x = { &C::evd_prev, "name", ... }` plain aggregate | every field from the first non-constant one on is stored at run time by `_$E`; the first record uses `Parent::last_evalue_def()` | duke_base property records |
| file-static objects with constructors | `_$E` body + 5-byte `jmp` thunk + `atexit` stub in that order | all modules |
| default `""` arguments and strings | COMDAT literal in `.bss` | duke_base |
| `do { ... } while (0)` component macros over `dp()` | `xor eax,eax; test eax,eax` loops visible in p3builder | vec3_t operators |

`.bss` order inside a TU depends on the global's name, which can confirm or refute a guessed name (`tools/codeview.py --bss`).
Functions follow source order inside an object; objects are linked in alphabetical order (pmd: PROVEN).

## Parentheses around float sums (PROVEN, p3shared)

An inline function that returns a fully parenthesized sum keeps the source order: `return (a[0]*b[0] + a[1]*b[1] + a[2]*b[2]);`. Without the outer parentheses the compiler reorders the
terms at each use. Check this first when only the order of float products differs. Removing the outer pair in `vec3_dot` and `dist_squared` fixed eight functions and broke none.
When several spellings match, `tools/second.py` can decide: the unoptimized `p3builder.exe` keeps the original one.
