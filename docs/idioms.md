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
| `inline double get_time() const { return server->loc_time; }` | `get_time() > time` loads both sides (`fld qword; fld dword; fcompp`), the member itself gives `fld; fcomp`; `(float)get_time() + c` also schedules differently from `(float)server->loc_time + c` | PROVEN by component, 0x1b700, 0x1c9d0, 0x1d990, 0x1df20 (the getter itself is inferred; a local `float now` helped as well in 0x1c9d0, 0x1d990) |
| `vec3_t from, to; from = p; to = from + d;` | differs from `vec3_t to = from + d;`: the initialised form copies through integer registers | PROVEN, 0x1cca0, 0x1cde0, 0x1d2e0 |
| `bool inside = a >= 15 && a <= 16; if (!inside) {A} else {B}` | A stays first; with the condition in the `if` the compiler moved B in front | PROVEN, 0x1c240 |
| `if (names[i])` with `char (*names)[64]` | `add` followed by a separate `test eax, eax`; pointer arithmetic on `char *` uses the flags of the `add` | PROVEN, 0x1efe0 |
| `vec3_t(0.0f, 1.0f, 0.0f) * 600.0f` | folded to three constants in a temporary that is copied once more | PROVEN, 0x1cd20 |
| `if (x) state = 6; else state = 3; f(to);` | the compiler itself repeats the short tail in both branches (two complete calls); writing the call twice hoists its arguments above the jump instead | PROVEN, 0x1fcf0 |
| `float t = now; time = member - t;` with `double now` | `fld qword; lea; push; fsubr`; `member - (float)now` puts `fsubr` right behind the load | PROVEN, 0x20470 |
| `(float)server->loc_time < member` | loads the time first (`fld qword; fcomp member`); without the cast the member is loaded | PROVEN, 0x1fcf0, 0x1fe90 |
| `flags.a = 0; ...; v.set(0, 0, 0); flags.b = 1;` | an inline `vec3_t::set` between two bitfield assignments keeps them apart (two loads and stores of the word); plain member stores do not | PROVEN, 0x211e0 |
| `vec3_t step; step[0] = v[0] * k; step[1] = ...` | differs from the constructor and from `set` in when the first component is stored; `vec3_t own; own[0] = q[0]; own[2] = q[2];` leaves `own` on the FPU stack | PROVEN, 0x223c0, 0x22140 |
| `if (a) f(x, "1"); else if (b) f(x, "2"); else f(x, "3"); m = 0;` | the short tail `m = 0` is repeated by the compiler; writing it in each branch merges the calls instead | PROVEN, 0x21a00 |
| `__min(1.3f, __max(1.0f, e))` with a long `e` | `e` is evaluated up to four times, as the macros of stdlib.h say | PROVEN, 0x21a00 |
| order of the first assignments of locals | moves stack slots; order of declaration and names of locals changed nothing | STRONG, 0x7b730 |

## When a small inline function is called instead of expanded (lane VECTOR)

PROVEN: read in C2.DLL 13.00.9044, traced in the running compiler, then used to predict matches (0xc2c40, 0xfc6a0). `python -I tools/inl.py FILE.cpp -f NAME` prints the decisions.

- The front end gives every function a size S. A function starts with the budget `max(1000, 2 * S)`. Its inline call sites are visited in source order; `n` is the number of sites left, the current one included.
- `__forceinline`: expanded. `S(callee) <= remaining budget`: expanded. Otherwise `S(callee) <= 40`: expanded. Otherwise: called. Sites deeper than 8 levels, or a total above 35000, are called too.
- An expansion with S > 40 costs S; smaller ones are free. The sites inside it share `remaining / n`, and what they use is charged to the caller.
- So a helper inside a helper is called early in a function with many later sites; a direct helper is called late, when the budget is used up. Every site counts in `n`, also `[]`, getters and the constructor of a local vector.
- Levers: a declaration `vec3_t d;` at the top or in the block (0xfc6a0), a struct member instead of `[]` and a `do { } while (0)` macro (0xc2c40, S + 9 each). A used-up budget without visible code points to a computation the optimizer removed (0x3f190: HYPOTHESIS which one).

Sizes: `vec3_t()` 20, `dp` 22, `[]` 31, `normalize()` 28, `cross_product` 37, `mult_point` 40, `fix`/`lock` 51, `vec3_normalize` 56, `set` 62, `*=` 72, constructor 74, `vec3_dot` 80, `length_squared` 84, `unfix` 86, `=` 89, `length` 90, `+=` 93, `vec3_sub` 111, `subm` 127, `get_mem_fix` 132, `* f` 134, `+` and `-` 155, `dist_squared` 156, `dist` 163, `minimum` 210.

## Stack slots (lane VECTOR)

PROVEN in C2.DLL for the order, STRONG for the use counts. `python -I tools/slots.py FILE.cpp -f NAME` prints the table.

- Slots are made in the order size ascending, then uses descending, then first use; a variable joins the newest slot it does not overlap. Slot 0 is nearest to esp.
- If the locals take more than 128 bytes, the slots are sorted again by `1000 * uses / size`, descending. The sort is not stable.
- The homes of dead parameters are reused for locals only below 112 bytes.
- Names and the order of declaration do not matter. A gap, or a slot out of size order, means that neighbouring variables are one object: `vec3_t v[3]` in 0x8cca0 (36 bytes; ten bytes still differ), `vec3_t p[2]` and a 16-byte object in 0x96070 (STRONG; neither matches yet).

## Order of float operands (lane VECTOR)

- STRONG: a member at offset 0 of a pointer weighs less than one at another offset, so `box->max + box->min` through a `bbox_t *` gives another order than through the owner (0x39670).
- PROVEN by component: `vec3_dot(a, b)` and `vec3_dot(b, a)` differ (0x307c0); `a <= b` and `b >= a` differ in the test of the FPU flags (0x3faa0).
- PROVEN by component: `x = (rand() % 101) * 0.01f; y = x * 360.0f;` keeps two multiplications; in one expression the constants are folded, also through an inline function (0xd0470).
- PROVEN by component: a value clamped with `V_MIN`/`V_MAX` stays on the FPU as `double` or written inside the macro; a `float` local is stored first (0x1127b0).

## Bit fields (lane G02)

- PROVEN by component (0x2d320, 0x2dab0, 0x30b40): `flags.x = f();` with a `bool` function and an `unsigned int x : 1` member gives `and old, ~m; and eax, 1; shl eax, n; xor eax, old`. An `int` with masks gives branches or another order.
  So the state word of the monsters (`class_12b838::flags`, 0xb7c) is a bit field structure. Constant assignments give the same code in both forms.
- PROVEN by component (0x18e30): a static data member of a class with a destructor gets a guarded termination function (`mov cl,[$S]; mov al,1; test al,cl; jne`); a global or a `static` object of the file does not. The animation sets of the monsters are static members.
- PROVEN (0x19710, 0x1a290, 0x19a30): `(float)server->loc_time + 0.05f` adds a `float` constant (`fadd dword`); without the cast the constant becomes a `double`. The value is not stored either way.
- PROVEN (0x1a390): `switch (state) { case 5: d = 0.45f; break; case 6: d = 0.45f; break; default: return; }` gives `sub eax,5; je; dec eax; jne`; `case 5: case 6:` with one body gives a range check.
- PROVEN (0x199a0): `return a > b;` with floats in a `bool` function gives `mov eax,1` / `xor eax,eax`; `if (a > b) return true; return false;` gives `mov al,1`.
- PROVEN (0x19790): `float d = x * x + z * z; if (d <= r * r)` and the sum written inside the comparison order the products differently.
- PROVEN (0x1a6d0): a `for` loop to a constant counts down when the counter is not used, but not when the body has a `break`.
- The Windows headers define `hyper` as a macro (`__int64`): it cannot be a member name.

## Lane G09 (actor_model, tracks, areas, ui handlers)

| Idiom | Effect | Level, tested at |
|---|---|---|
| `(float)server->loc_time - f` against `server->loc_time - f` | first: `fld qword; fsub dword` without a store; second loads the float first (`fsubr`) | PROVEN 0x9abe0, 0x9a460, 0x9d980 |
| `start = get_time()` (inline returning double) against `start = server->loc_time` | `fld/fstp qword` against two dword moves | PROVEN 0xa2fa0, 0xa2fc0 |
| `float t = (float)(double - double)` compared and multiplied with float constants | stays in a register, constants are dwords; with `double t` they are qwords | PROVEN 0xa2e50 |
| comparison with `(double)0.3f` | qword constant 0.30000001 | PROVEN 0x9a460 |
| `x[1] = h; x[1] -= s * x[1] * 2.0f;` step by step | the first value stays on the FPU stack and is consumed (`fsubp`); `h - s * h * 2.0f` reads `h` from memory again, a local `h` keeps a copy (`fsubr`, `fstp st(0)`) | PROVEN, 0x8fc90 |
| `a[0] = a[2] = 0.0f;` | stores [2] before [0]; the constructor or `set` stores [0] first | PROVEN, 0x8fc90 |
| `max(fabs(a), fabs(b))` with the macro of the C library | spills `fabs(b)` as a qword, `fcom qword`, reload | PROVEN, 0x8fa30 |
| `(1.0f - (-s)) * (a - b)` in parentheses | without `(-s)` or without the outer pair the operands of `fmulp` change places | PROVEN, 0x8ff00 |
| `n > i` instead of `i < n` | `cmp [n], reg; jbe` instead of `cmp reg, [n]; jae` | PROVEN, 0x8f560 |
| `if (count > 1) { for (i = 1; i < count; i++)` | the guard compares with the constant; without the `if` it compares with the register of `i` | PROVEN, 0x8f950 |
| two vectors used as pair: `vec3_t line[2]` | one stack object of 24 bytes in the slot order | PROVEN, 0x90260 |
- PROVEN by component: a `bool` member passed to a `bool` parameter gives `xor eax, eax; mov al, [m]; push eax`; passed to an `int` parameter it gives `movzx eax, byte ptr [m]`. So the caller tells the parameter type (0xe7170, called from 0xad030).
- PROVEN by component: a pointer parameter that is walked in a loop gets another register order when it is copied to a local first (`const char *s = name;`) and the loop is `if (*s) do ... while (*s)` (0xe7720).
- PROVEN by component: a named `const int N = 1;` (not an enumerator, not a literal) cast to a pointer in an aggregate is no static initializer: `_$E` stores this and all later elements at run time; elements before it and 0-valued constants stay static (game_state result_names, 0xea040).
- PROVEN by component: a loop that ends in `add p, 4; jne top` also tests the pointer: `for (p = array; p && *p; p++)` (0xea6d0).
- PROVEN by component: end test `mov r, s; sub r, names; cmp r, [count]` comes from a position variable, `for (int pos = 0; pos < count; pos = s - names)`; with `s - names < count` the spilled count is loaded first (0xea6d0).

## Particle system and effects (lane G11)

| Idiom | Effect | Level, tested at |
|---|---|---|
| `v.normalize();` | after much code it is expanded and its inner `vec3_normalize` becomes a call to 0x42e70; `vec3_normalize(&v);` written directly is expanded | PROVEN, 0xc6e70 |
| `float d = vec3_dot(n, v * -1.0f); vel = n * 2.0f * d + v;` | reflection: the dot product in its own statement, the normal first | PROVEN, 0xc6e70 |
| `v[0] = a; v[1] = b; v[2] = c;` | stores constants in the order of the source; `v.set(a, b, c)` moves the second and third in front of the first | PROVEN, 0xc9410, 0xca1e0 |
| `a.dist(b)` | loads the components from z to x; `(a - b).length()` from x to z | PROVEN, 0xc9580 |
| `float h = w * 2.0f;` before a loop | the value stays in memory; in the loop it is kept on the FPU stack | PROVEN, 0xc9580 |
| pointers for `rend_cache_render` set after `rend_push_mult` | their addresses are computed early and stored late; set before the matrix calls they are stored early | PROVEN, 0xca1e0 |
| `if (c) p = f(a); else p = f(b);` | one shared call, its stack is cleaned at once; with `f(c ? a : b)` the clean-up is delayed | STRONG, 0xc9220 |
| `const colldesc_t *d` in every block instead of one local for the function | stores to a vector whose address escapes only later disappear | STRONG, 0xc9760 |

The compiler is not deterministic: the same source and flags gave two results for `area_force_e::push_object` (0x93840), the wrong one in 11 of 60 runs.
| `float x = a * 0.01f; x *= 360.0f;` | keeps two `fmul`; in one expression the constants are folded | PROVEN, effects.cpp |
| `(float)server->loc_time + x` | loads the time (`fld qword`) first; without the cast the float is loaded first and the time is the memory operand | PROVEN, 0xbb7e0, 0xbb9d0 |
| `double_value - float_member < 1.0` against `(float)double_value - ...` | same rule in comparisons | PROVEN, 0xbe7e0 |
| `a = b + vec3_t(0.0f, k, 0.0f)` | the addition of zero disappears, a dead store of z remains | STRONG, 0xba240 |
| `point = next = x;` | stores next first, then point | PROVEN, 0xbfe20 |
| `*link++ = p;` beside a counter | keeps a pointer variable in the frame; `chain[i]` is addressed with the index | PROVEN, 0xbfa90 |
| `vec3_t points[3];` passed as `&points[0], &points[1], &points[2]` | frame slots ascend; three separate vectors get descending slots | PROVEN, 0xbe180 |
| declaration of a function in the class, body in another file | keeps a trivial setter a call (0x4a80) | PROVEN, 0xbefc0 |

## Lane E1 (prism3d.exe, -O2 -G6 -Op; PROVEN by an exact match unless marked)

| Difference | Cause in the source |
|---|---|
| a global is reloaded after calls or in loops, or is not | static variables keep their value in a register, non-static ones are reloaded (exe 0x24c90 and others) |
| a value is reloaded after a call that cannot change it | the caller is in another file; within one unit VC6 knows what a function compiled earlier writes (0x26c10) |
| registers of a whole caller differ | an inline wrapper (`v_errno()`, `v_strncpy0`) against the expression written out (0x241e0) |
| calls at the end of a long function are not inlined | the inline budget: fewer `operator[]` calls earlier shift it; plain members instead of a vec2_t moved it (STRONG: 0x1d4f0 agrees in its calls, not in its stack slots) |
| `cmp 3e; ja` against `cmp 3f; jae` | `n <= size - 2` against `n < size - 1` |
| extra alignment without code | a disabled assertion `do { } while (0)` (0x1dac0) |
| `fcompp` after `fld x; fld r; fmul r` | the left operand is converted to double (0x1db00; found by search, the original spelling may differ) |
| `dec` counter against pointer compare | `for (i = 0, p = t; i < N; i++, p++)` against indexing |
| usage message first or last | `if (argc < 2) { ...; return; }` against `if (argc >= 2) ... else` |
| destructor called from `??_G` | defined out of line in the .cpp; an implicit one is expanded there |
| `fld x; fdivr 1; fmul d` | `d * (1.0f / x)`; `1.0f / x * d` is folded to `d / x` (0xf3160) |
| length of a difference, x first or z first | `(a - b).length()` loads x first, `a.dist(b)` z first when inlined into an argument (0xf3550) |
| maximum of two doubles with an aligned frame | the template `v_max(fabs(a), fabs(b))`, not the macro with casts (0xf2dc0) |
| both directions of a two-valued `? :` around an `if` | `y = p ? a : b; if (p) ...` keeps two tests, `if (p) y = a; ...` one (0xec740) |
| countdown loop or reread bound | `int n = p->count; for (i = 0; i < n; i++)` counts down, a member in the condition is reread (0xf0040) |
| three out pointers stay in the frame | an array `const vec3_t *points[3]`; three variables move to dead parameter slots (0xf01c0) |
| `double now = loc_time; f(now + 0.25f, 6);` | the later argument is pushed before the addition; without the local after it | 0x7b2e0 |
| `double now = server->loc_time; double t = now - start_time;` | `push edi` of the prologue moves behind the first `fld`; `t = loc_time - start_time` does not do that | 0x75e00 |
| `if (a < b) f(m, 2); else f(m, 0);` | two pushes and a shared call; `f(m, a < b ? 2 : 0)` computes the argument with `setcc` | 0x75e00 |
| `for (int j ...)` twice (second one in an inner block) against one shared `int j` | operand order of `[index + base]` in the second loop | 0x75370 |
| `return f(x) ? true : false;` | `test al,al; setne al` | 0x77e30 |
| `while (i < 12 && a[i]) f(a[i++]);` | the call comes after the increment | 0x778c0, 0x7f030 |
| `(float)server->loc_tdelta * C` | `fld qword; fmul dword`; without the cast the constant becomes a qword | 0x785f0, 0x7e090 |
| `(float)loc_time - x > (double)0.3f` | the constant is a qword that holds the value of the float | 0x78aa0 |
| `V_MAX(level, x)` | `fld st(1); fcompp`; an `if` does not give that | 0x7b310 |
| bool passed to a `bool` parameter / to an `int` parameter | pushed as it is / zero-extended first | 0x792f0, 0x797b0 |
| `char s[N] = { 0 }` / `= ""` | immediate store / load from the literal | actor_player_e |
| `v + vec3_t(0.0f, h, 0.0f)` | the additions of 0 disappear | 0x727e0, 0x72570 |
| `pin.receive(...)` / `p = &pin; p->receive(...)` | direct call / virtual call | 0x6fc60 |
| `static const float a = 1.0f; static const float b = a * 0.3f;` | `b` is computed by an initialiser at run time and `a` is loaded from .rdata | actor_teleffect_e, 0x7c7f0 |
| `movzx eax, al` / `xor eax, eax` on the ways out of a bool function | `return cond() ? f() : 0;`; with `: false` only `al` is set (r_device.cpp) |
| `test ah, 1; je` against `test ah, 5; jp` | `!(q >= c)` against `q < c` |
| two equal `x / y; ret` blocks not merged | `return (float)(x / y);` keeps the block separate from an equal one (light.cpp 0x14320) |
| several cases jump into the argument copies of the last one | the merge happens only with an explicit label (`goto copy_arg;`), 0x1f860; it is not made from equal text |
| `min` without `jb` over a second register | `unsigned int i = round_int(a); unsigned int ia = __min(i, 255);` (0x1f860) |
| address of a static object stored as an immediate, then loaded again for `rep movsd` | the object is a member of a static struct, not a variable of its own (0x1f3b0, bitmap and its pixel buffer) |
| `vec3_t(x, y, z)` called out of line | last constructor beyond the inline budget; folded with `vec3_t::set` at 0x15490 |
| `sub eax, 2; jne` for one value | `switch` with one case; `if` gives `cmp` |
| `lea` of a member before or after the computation | pointer local first gives the early `lea`; the member written directly the late one (r_ops.cpp) |
| a list head goes through a temporary before the loop | make the list variable `static` (rend_pools) (0x1f480, PROVEN) |
| address of a memory manager is not shared in a register | `vptrlist_t::init_mm_only(n, &mm)` / `vdatalist_t::init_mm_only(size, n, &mm)`, inline, instead of `set_pars` (0x1e4b0, 0x1b110, PROVEN) |
| one `lea` for a member list used several times | local pointer `vptrlist_t *queue = &pool->bucket_queue;`; its place decides when it is computed (0x1e0e0, 0x1e230, PROVEN) |
| `x.member` compared with a register that holds 1 | `flag != true` instead of `!flag` (0x23930, PROVEN) |
| `while` loop with the test only at the top and a `jmp` back | assignment in the condition: `while ((node = list.get_first()) != 0)` (0x22cf0, PROVEN) |
| imported constructor, then the pointer passed through one register without a spill | `new` of a derived class without members (uid_sys_t), not of the imported class itself (0x1b110, PROVEN) |
| bit mask kept as `1 << i` in a register | write `(1 << i)` in each place, no local `bit` (0x1b320, 0x1b3a0, PROVEN) |
