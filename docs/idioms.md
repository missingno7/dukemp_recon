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

## When a small inline function is called instead of expanded (lane VECTOR)

PROVEN: read in C2.DLL 13.00.9044, traced in the running compiler, then used to predict matches (0xc2c40, 0xfc6a0). `build/workers/VECTOR/inl.py FILE.cpp -f NAME` prints the decisions.

- The front end gives every function a size S. A function starts with the budget `max(1000, 2 * S)`. Its inline call sites are visited in source order; `n` is the number of sites left, the current one included.
- `__forceinline`: expanded. `S(callee) <= remaining budget`: expanded. Otherwise `S(callee) <= 40`: expanded. Otherwise: called. Sites deeper than 8 levels, or a total above 35000, are called too.
- An expansion with S > 40 costs S; smaller ones are free. The sites inside it share `remaining / n`, and what they use is charged to the caller.
- So a helper inside a helper is called early in a function with many later sites; a direct helper is called late, when the budget is used up. Every site counts in `n`, also `[]`, getters and the constructor of a local vector.
- Levers: a declaration `vec3_t d;` at the top or in the block (0xfc6a0), a struct member instead of `[]` and a `do { } while (0)` macro (0xc2c40, S + 9 each). A used-up budget without visible code points to a computation the optimizer removed (0x3f190: HYPOTHESIS which one).

Sizes: `vec3_t()` 20, `dp` 22, `[]` 31, `normalize()` 28, `cross_product` 37, `mult_point` 40, `fix`/`lock` 51, `vec3_normalize` 56, `set` 62, `*=` 72, constructor 74, `vec3_dot` 80, `length_squared` 84, `unfix` 86, `=` 89, `length` 90, `+=` 93, `vec3_sub` 111, `subm` 127, `get_mem_fix` 132, `* f` 134, `+` and `-` 155, `dist_squared` 156, `dist` 163, `minimum` 210.

## Stack slots (lane VECTOR)

PROVEN in C2.DLL for the order, STRONG for the use counts. `build/workers/VECTOR/slots.py FILE.cpp -f NAME` prints the table.

- Slots are made in the order size ascending, then uses descending, then first use; a variable joins the newest slot it does not overlap. Slot 0 is nearest to esp.
- If the locals take more than 128 bytes, the slots are sorted again by `1000 * uses / size`, descending. The sort is not stable.
- The homes of dead parameters are reused for locals only below 112 bytes.
- Names and the order of declaration do not matter. A gap, or a slot out of size order, means that neighbouring variables are one object: `vec3_t v[3]` in 0x8cca0 (36 bytes; ten bytes still differ), `vec3_t p[2]` and a 16-byte object in 0x96070 (STRONG; neither matches yet).

## Order of float operands (lane VECTOR)

- STRONG: a member at offset 0 of a pointer weighs less than one at another offset, so `box->max + box->min` through a `bbox_t *` gives another order than through the owner (0x39670).
- PROVEN by component: `vec3_dot(a, b)` and `vec3_dot(b, a)` differ (0x307c0); `a <= b` and `b >= a` differ in the test of the FPU flags (0x3faa0).
- PROVEN by component: `x = (rand() % 101) * 0.01f; y = x * 360.0f;` keeps two multiplications; in one expression the constants are folded, also through an inline function (0xd0470).
- PROVEN by component: a value clamped with `V_MIN`/`V_MAX` stays on the FPU as `double` or written inside the macro; a `float` local is stored first (0x1127b0).
