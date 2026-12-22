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

## Large functions of duke_base and ds8 (lane LARGE)

PROVEN: the spelling matched strictly and the listed alternative, compiled at the same place, did not. STRONG: seen only in functions that do not match yet.

| Idiom | Effect | Level, tested at |
|---|---|---|
| file-scope `static const float h = 200.0f;` passed to an inline | loaded from `.rdata` with `fld`; the literal becomes an integer immediate | PROVEN, 0x5760 |
| `vec3_t d; d = a - b;` | components stay on the FPU; `vec3_t d = a - b;` copies them through integer registers | PROVEN, 0xd0620; the same step helped in 0x7b730 |
| single members set one by one (`v[0][0] = -s;`) or from a temporary (`v = vec3_t(...)`) | different code; try both | PROVEN by component, 0xd0620; STRONG from a temporary, 0x7b730 |
| `total += x; n++;` | the order of the two statements survives: the counter came last | PROVEN, 0xc6a60, 0xf8cc0 (`nv += count; n++;`) |
| order of member assignments in a filled record | survives; one member moved is enough to differ | PROVEN, ds8 0x2220 (`cbSize` first) |
| the same `alloc()` call in both branches of an `if` | the compiler hoists the call; one call before the `if` gives other code | PROVEN, 0xc76a0 |
| `inline void release(T *&p) { if (p) { ...; delete p; } p = 0; }` | differs from the same statements written in place | PROVEN, 0x2a10 |
| `if (c) p = f(); else p = 0;` followed by `if (p && ...)` | differs from `?:` and from an early return | PROVEN, 0x1f240, 0x212c0, 0x1b070 (`monst_sound_t::set`) |
| float member read through an inline getter | loaded and compared on the FPU (`fld`, `fcompp`) | STRONG, 0x35120; not confirmed in 0x8cca0 |
| order of the first assignments of locals | moves stack slots; order of declaration and names of locals changed nothing | STRONG, 0x7b730 |

HYPOTHESIS: small helpers share an inline budget per function. When it is used up, later ones (`vec3_t` operators, `normalize`, `c_item_t::fix`) are called instead of expanded, so a
wrong helper early in a function shows up as calls further down (0x8cca0, 0xc2c40; neither matches).
