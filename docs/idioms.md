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
| `double get_tdelta()` / `double get_time()` (inline getters) stored in a `float`, instead of `server->loc_tdelta` | the load of `server` and the `fld` keep their place before the next statement (PROVEN) | duke_base 0x6a3e0, 0x73e90, 0x740c0 |
| `v.negate();` (inline, in place) against `v = -v` or `v *= -1.0f` | `fchs` for every component, no temporary slot (PROVEN) | duke_base 0x6c020; 0x75b50 (near) |
| `(&obj->pin)->receive(sid, uid, x)` against `obj->pin.receive(...)` | virtual call through the vtable, which is read before the arguments (PROVEN) | duke_base 0x6d6b0, 0x73650, 0x71a90 |
| `int count = list.get_count(); rand() % count` against `rand() % list.get_count()` | `cdq; idiv` (signed) against `xor edx, edx; div` (unsigned) (PROVEN) | duke_base 0x71a90 |
| `i = 0; while (i < n && a[i]) f(a[i++]);` against `for (i = 0; ...; i++) f(a[i]);` | the increment stands before the call instead of after it (PROVEN) | duke_base 0x7bea0 |
| a comparison `x != 0xff` with an `unsigned char` member | `mov bl, 0xff; cmp cl, bl`; with a `signed char` member and `-1` it is `or bl, 0xff` (PROVEN) | duke_base 0x7bea0 |
| a local declared in the block of a `case` against one at the start of the function | block locals of different cases share a stack slot, function locals never (PROVEN) | duke_base 0x7e810 |
| `static const int a[10]` in a header, used only as `x / a[0]` | multiplication by the reciprocal, the unused array still goes into `.rdata` of every unit (STRONG) | duke_base 0x135578, 0x136510 |

`.bss` order inside a TU depends on the global's name, which can confirm or refute a guessed name (`tools/codeview.py --bss`).
Functions follow source order inside an object; objects are linked in alphabetical order (pmd: PROVEN).

## Where a candidate is compiled (PROVEN)

- The code of a function depends on what stands in front of it in its unit: ties between registers, operands and stack slots are broken by numbers that run through the whole file. Of 637 accepted functions above 500 bytes 33 change
  when nothing but their place changes (moved to the end of the file).
- So a function without a place in the unit is measured in front of the next function of the original, behind the declarations that stand there (`search.place`, the one rule of all tools). Until 2026-12-23 07:00 `search.py` measured
  such functions at the end of the file. Remeasured: of 133 drafts of those rounds that held only a function, 8 (6 %) scored differently at their place: 0x94f30 (19 bytes, measured 67), 0x95900, 0x966c0, 0xeed10, 0xa13c0, prism3d
  0xda40, and two that are exact with today's headers: 0xc6750 (measured 102) and prism3d 0x6cb0 (measured 4). Negative results of the other drafts stand. Of the 33 drafts open now, 0xa13c0 and prism3d 0xda40 depend on their place.
- `tools/consistent.py` is part of the gate: accepted functions are taken out of their unit and must give the same code through attempt.py, search.py and evo.py as in place. With the old `search.py` it fails for 12 of 12 fixed functions.
  Its own first version left the functions in the unit and passed with the faulty tool: a check of a tool needs the situation in which the tool is used, and a run against the known fault.
- Many renamed copies in one unit (`search.py`, `ties.py`) can differ from the single function in stack slots (0xc8400: 273 bytes in copies, exact alone). A near miss that differs only in slots is compiled alone before it is given up.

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

Sizes: `vec3_t()` 20, `dp` 22, `[]` 31, `normalize()` 28, `cross_product` 37, `mult_point` 40, `fix`/`lock` 51, `vec3_normalize` 56, `set` 62, `*=` / `mul` 69, constructor 74, `vec3_dot` 80, `length_squared` 84, `unfix` 86, `=` 89, `length` 90, `+=` 93, `vec3_sub` 111, `subm` 127, `get_mem_fix` 132, `* f` 134, `+` and `-` 155, `dist_squared` 156, `dist` 163, `minimum` 210.

### Which sizes the original allows (lane BUDGET)

All 2187 duke_base functions accepted before were traced and the decisions replayed with one size changed at a time (2165 replay exactly). The second column is the range that keeps every accepted
decision; the numbers in brackets are functions / calls that take part.

| function | our S | allowed | function | our S | allowed |
|---|---|---|---|---|---|
| `=` | 89 | 89 (354/60) | `length` | 90 | 90..91 (33/9) |
| `-` | 155 | 155 (112/19) | `* f` | 134 | 132..134 (132/8) |
| `+` | 155 | 150..156 (96/15) | `length_squared` | 84 | 83..87 (48/8) |
| `+=` | 93 | 92..96 (116/12) | `vec3_dot` | 80 | 78..82 (69/29) |
| `mul` | 72, now 69 | 69..74 (55/29) | `vec3_normalize` | 56 | 55..58 (51/19) |
| `*= f` | 72, now 69 | 67..74 (82/3) | constructor(x, y, z) | 74 | 71..74 (194/5) |
| `set` | 62 | 59..64 (180/18) | `??_H` | 49 | 49..50 |
| `subm` | 127 | 114..158 | `dist` | 163 | 146..163 |
| `-=` | 93 | 76..98 | `dist_squared` | 156 | 90..182 |

- PROVEN: parentheses and braces count in S: `(f)` or `(a + b)` one each, a block around one statement 2, `do { } while (0)` 9, `const T &` instead of `T` one per use. Macros with `(f)` make an inline function bigger.
- PROVEN (0x5abe0, 0xc6750): the one shared error was `V3_MUL` with `(f)`: `*=` and `mul` are 69, not 72. No accepted function changed.
- NEGATIVE: no second shared cause. The table leaves no room in the other sizes, and the size of the caller is fixed to a few units on both sides in many accepted functions.
  Where the budget of a large function is wrong, the text of that function is wrong; it was too large in every case, and these were the reasons:

| the original | ours | evidence |
|---|---|---|
| `end = start; float drop = ..; end[1] += drop;` (variable used again), `vec3_t v(0, 0, 1)` | a new vector, `v.set(..)` | PROVEN 0xc87e0 |
| all vectors of a loop declared before the `switch`; `v = vec3_t(1, 0, 0)` inside a `case` | declared in the loop, `v.set(..)` | PROVEN 0x1077e0: budget and slots |
| `fast_inverse(sqrt_rgh(len))` nested | a `float` of its own | PROVEN 0x1077e0: `sub ecx, [mem]` against `mov edx, [mem]; sub ecx, edx` |
| `vec3_t lowest; .. lowest = normal;` of which only `[2]` is used | `float lowest` | PROVEN on the budget and 8 unused bytes of the frame, 0xbca70 (near) |
| `axial.matrix.mult_vector(&v)` (40, free, one more site) | `mult_vector_matrix(&v, &v, &m, 1, 12, 12)` | PROVEN on the budget, 0xbca70 (near) |
| `rgb_pack(c[0] * l, c[1] * l, c[2] * l)` | `v = c * l; rgb_pack(v[0], ..)` | STRONG 0xf57c0 (near): the products go to three separate slots |
| an inline helper around `map_add_patch` + `set_change` | both written in place | HYPOTHESIS 0xf57c0 (then all calls agree), 0x1081a0 |
| `vec3_t a, b, from, to, dir;` before the outer loop, one `dir` for both inner loops | declared in the loops | PROVEN on code and frame, 0x97160 (near): same address as a call argument does not share a slot between two blocks |
| `float length = v.length() * 0.5f; center = forward * length;` and `float t = (float)j / steps;` | the expression in place | PROVEN 0xbca70: the commutative order `fld [center]; fadd [v]` of an earlier statement and the split `mov; inc; mov` of a counter; 0x97160 (near): `fld`/`fadd` and SIB order |
| `corners[4]` at the top of the function | after the loop before its use | PROVEN 0xbca70: registers of the block |

## Stack slots (lanes VECTOR, SLOTS)

`python -I tools/slots.py MODULE RVA DRAFT.cpp` compares a draft with the original: stack of the original rebuilt from its operands (`<dead>` = bytes that no
instruction uses), our variables with keys and wanted places, the order of the original, neighbours that may be one array, and the changes of the list that would
give the order of the original. `--refs` prints the uses in
order, `--pairs` the operands, `--want N=-0x60` fixes a place by hand; `slots.py FILE.cpp -f NAME` prints a table only; `--verify FILE..` tests the simulation.

PROVEN in C2.DLL (list 0x1070ddc4/0x10713312, slots 0x1074764f/0x1074855e, second sort 0x1076fc94, overlap 0x10747ab3/0x10747f67) and by simulation: list and
slots of 1176 of 1176 functions of 60 units exact, 87 of them sorted twice.

- **List**: the code is walked block by block; every operand that names a stack variable (load, store, address) counts 1, `add [m], x` counts 2, loops do not
  weigh. This happens before equal tails are merged. Order: size ascending, uses descending. **Tie: the variable whose last use comes earlier stands first.**
  Order of declaration and names do not matter by themselves.
- **Slots** are made in this order. A variable first tries the home of a dead parameter (not with aligned doubles), then joins the newest slot that it does not overlap
  and that is at least half its size, else it gets a new slot. The uses add up. If a parameter home was used and the locals take 0x70 bytes or more, all is done
  again without parameter homes, except with an ebp frame.
- **More than 0x80 bytes of locals**: second sort by `1000 * uses / size`, descending, with the quicksort of Kernighan and Ritchie (middle element first, only
  greater keys pass). It is not stable: equal keys depend on the number of slots and on the place of every other slot. One slot more or less somewhere
  exchanges pairs that have nothing to do with it.
- The first slot has the lowest address with an esp frame, the highest with an ebp frame.
- **Overlap** = live backwards and reached forwards. Storing the members one by one does not end a life, and a variable whose address was taken stays alive over its scope.

What it meant in the source. First bring every variable into its slot (right partners, right frame size), then look at the order:

| Sign | Cause | Evidence |
|---|---|---|
| two or more vectors at ascending addresses, or a key that fits none of them alone | an array | PROVEN 0x8c090, 0x3310 `pos[2], dir[2]`, 0xce200 `points[2]`, 0x97160 `line[2], side[2]`, prism3d 0x1d4f0 `axis[2]` |
| equal keys exchanged in pairs, all partners right | the number of slots is wrong: two vectors are one array, or one array is two | PROVEN prism3d 0x1d4f0 (238 to 0 bytes), 0x97160, 0xeed10 (`triangle[3]`, not `a, b, c`) |
| dead bytes beside a vector | the array has an element that is never used or only lives in registers | PROVEN 0x3310; PROVEN 0x98050 `float length[2]` |
| `x = f(..); .. x = -y;` with 5 uses too early in the list | two variables, one per meaning | PROVEN prism3d 0x1d4f0: angle and negated sine |
| temporaries in slots of their own | an unnamed `vec3_t(..)` per use, not one variable with `set()` | PROVEN 0x10c810, 0x10bb60, 0x5bd0 |
| result and temporary in one slot | one variable changed in steps: `point = -n; point *= size; point += pos;` | PROVEN 0x48030 |
| 12 bytes too many although the scopes are apart | a variable whose address goes to a call shares no slot with one of another block: declare it once in front of the loops | PROVEN 0x97160, 0x2ebb0 |
| **"variable needs n more uses"** | read it literally: the masked comparison hides a wrong variable of the same type | PROVEN 0x96c80 (`look - pos`, not `look - start`), ds8 0x3c70 (`write_pos = size`, not `locked`) |

An array of vectors costs 49 of the inline budget for its constructor loop, single vectors nothing; `v.normalize()` is free where `vec3_normalize(&v)` costs 56,
`a[1] = a[1] + y` makes the caller larger than `a[1] += y` (budget = 2 * size). PROVEN 0x97160.

Place of an array: the constructor loop of an array declared early is inlined and vanishes; declared where the budget is used up it is a call of the vector
constructor iterator. An array without that call must stand among the first declarations. PROVEN 0xeed10 (its `triangle[3]` stands before `corners[8]`).

Free inline budget without any code: a statement macro `do { .. } while (0)` counts 9 units per use, so six uses give 108 of budget. 0xeed10: PROVEN that 45 to 68 units are missing; HYPOTHESIS that six uses
of one macro for the sides of the box are the reason (54 units, 0 bytes differ). Name and form of the macro are ours.

`((float)acos(x)) * k` keeps `fmul` behind the integer compare that follows, `(float)acos(x) * k` schedules it in front (12 bytes). PROVEN 0x98050, where
`k` is `180.0f / 3.14159265f` (0x42652ee0; the literal `57.29578f` is 0x42652ee1). The strict check finds such a constant, the byte comparison does not.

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
| `game_module->get_game()->x` with an inline getter, tested and then used | the value is loaded again after the test; `game_module->game->x` is loaded once | PROVEN: 0x9f940, 0xa0ad0 |
| `rect_t *rect = &view->coords; rect->l = ...` | other schedule than `view->coords.l = ...` | PROVEN: 0xa01f0, 0xa0f30 |
| `bool` parameter | caller gives `sete cl; push ecx` or `xor ebx, ebx; mov bl, [m]`, no widening to int | PROVEN: 0xa0c60, 0x9fc30 |
| `short` keys set to -1 | loop over three: dword and word store; three assignments: three word stores | PROVEN: 0xa0f30 |
| `while ((view = f(1000 + i++)) != 0)` | the register of the counter starts after the first test; a separate id variable starts before it | PROVEN: 0xa1350 |
| wrong mix of called and inlined vector functions | run `tools/inl.py`, take from the original the limits of the budget at each site, then count: `v.normalize()` calls vec3_normalize where the direct call is expanded, `a += b` costs 93 and `a = a + b` 244, a block-local vec3_t adds 22 to the budget and one site | STRONG: all calls of 0x97160, 0x98050 and 0x96c80 fixed so, frames still open |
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

## Lane G11, second part (seesaw, water, wave_effector, platform_entity)

| Idiom | Effect | Level, tested at |
|---|---|---|
| unused `static const` table of a header that points to a `static` array | the table is dropped, the array stays in `.data`; an array that nothing names is dropped as well | PROVEN, data of water_e and wave_effector_e (0x16f264) |
| `p->desc = flags & 2 ? &a : &b;` | `mov eax, &a; mov [p], eax` in both branches | PROVEN, 0xbc270, 0xc38c0 |
| `state_time = get_time();` against `= server->loc_time` | `fld/fstp qword` against two dword moves; `state_time = get_time(); mass.physics = 0;` puts the byte store between load and store | PROVEN, 0xc1870, 0xc14e0 |
| `__min(a, t)` with a float and a double | `fld a; fcomp t`, no frame alignment | PROVEN, 0xc14e0 |
| `d = -d; x += d * 2.0f;` | `fchs; fadd st, st; fadd [x]`; `x += -d * 2.0f` gives `fsubr` | PROVEN, 0xc19c0 |
| `float time = (float)server->loc_time - start;` as argument of the next call | the store comes after the pushes; `(float)(loc_time - start)` stores before them | PROVEN, 0xc1ba0 |
| `game_base_proc_t *game = game_module->game; game_module->f(game->world, name, 0);` | the module is loaded before the pushes | PROVEN, 0xc0d40 |
| `if (game_module->game->world) { game_base_proc_t *game = game_module->game; ... game->world ...` | the member is read twice; one local before the `if` gives one read | PROVEN, 0xc4da0 |
| one `unsigned int i;` for two loops against two loop variables | the shared one has more uses and gets the first stack slot | PROVEN, 0xc4a90 |
| `memset(a, -1, sizeof a)` of 20 bytes | `or ecx, -1` and five stores, first in the block | PROVEN, 0xc4da0 |
| two equal functions, one of them declared `inline` and used once | the call and the expanded copy of 0xc4a90 | PROVEN, 0xc4a90 |
| `static const double x = FLT_MAX;` of the file | loaded from `.rdata` in two words; the constant itself becomes two immediates | STRONG, 0xc5990 (these bytes agree, the function is a near miss) |

## Lane G06 (weapons, power-ups)

| Idiom | Effect | Level, tested at |
|---|---|---|
| `if (k >= 0 && k <= 2) { if (kind != k) f(6, v); else if (done) g(); } else { f(6, v); }` | two equal calls that the compiler merges: `push eax; mov ecx, esi; push 6; call`. One call after a combined condition gives `push 6; mov ecx, esi`. So a push that is out of order points to a call written twice | PROVEN, 0x57350 (same code at 0x52370, 0x53c30, 0x553e0, 0x55fb0, 0x58720, 0x5a110, 0x5c820) |
| `f(from, from + dir * 100.0f, ...)` | the temporaries of the sum share one stack slot; a named `to = from + dir * 100.0f` takes a slot more (12 bytes of frame) | PROVEN by component, 0x578f0 |
| `bool fire = (command & 2) != 0; if (next > -1) fire = true; if (!fire)` | `mov ecx, edx; shr ecx, 1; and cl, 1` before the compare; `if (next <= -1 && !fire)` tests the bit in place | PROVEN, 0x574e0 |
| `__max(0, __min(1, x))` | tests `x > 1` first, then `x < 0`, then `x <= 1`; the other nesting gives `setl` | PROVEN, 0x5eac0 |
| `v.rotate_yaw_rad(DEG2RAD((float)(rand() % 360)))` | differs from `v.rotate_yaw(...)`: order of the last product | PROVEN, 0x5dc60 |
| `(float)server->loc_time - x > 30.0`, also assigned to a `double` | time loaded first (`fld qword; fsub`); without the cast `fld x; fsubr qword` | PROVEN, 0x5ed00, 0x5d640 |
| `dy = t * v; dy -= a; dy -= 16.0f;` | one store of a dead component moves in front of the last `fsub`, against one expression | PROVEN, 0x5d640 |

## Lane G15 (ui views)

| Idiom | Effect | Level, tested at |
|---|---|---|
| `for (int i = 0; i < 5; i++) flags[i] = false;` on a `bool` array | `xor edx, edx` + dword store + byte store; `memset` takes the address with `lea` first | PROVEN, 0x11b640 |
| `bool handled = base(x); if (handled) return handled;` | the early exit reuses `al`; `if (base(x)) return true;` emits `mov al, 1` | PROVEN, 0x11a2c0 |
| `float step = (float)server->loc_tdelta; t -= step;` | loads the step first (`fld qword; ... fsubr mem`) | PROVEN, 0x1195e0 |
| `if (n >= rest) n = rest;` on a parameter | the parameter is loaded into its final register; `__min` or a second local adds a copy | PROVEN, 0x1174f0 |
| `strcmp("literal", s) == 0` against `strcmp(s, "literal") == 0` | the first argument goes to esi, the second to edi: `mov edi,s; mov esi,literal; repe cmpsb` for the literal first | PROVEN, 0x53870, 0x51b80, 0x547b0 |
| `if (a >= 0 && a <= 2) { if (k == a) {A} else {B} } else {B}` against `if (a >= 0 && a <= 2 && k == a) {A} else {B}` | the two calls B are merged by the optimizer; the arguments of the merged call are pushed in another order (`mov ecx,esi; push 6` against `push 6; mov ecx,esi`) | PROVEN, 0x53c30, 0x52370, 0x55fb0 |
| `m.mult_point(&p, p)` against `m.mult_point(&p)` | the two-argument form computes the address anew (`mov esi,[..]; lea ecx,[esi+..]`) and keeps the FPU order of a `+=` before it; the short form gives `mov ecx,[..]; add ecx,..` | PROVEN, 0x51200, 0x52bf0 |
| `vec3_t v; v = f();` against `vec3_t v = f();` | the assignment lets the following vector expression be evaluated in registers with less stack; when temporaries of an inline chain differ, try both | PROVEN on the frame size of 0x4f480 (4 bytes open) |
| `int` expression written out twice, `x < (int)(a*b) ? x : (int)(a*b)` (a min macro) against a local variable | _ftol is called again although the same product was converted in the condition before; with a variable both conversions are merged | PROVEN, 0x561e0 |
| constants 0, -1 and 1 in a constructor | the register for a constant is loaded where it is first needed in SOURCE order, the stores are sorted afterwards; if `or edx,-1; mov ecx,1` come first although only zeros are stored at the start, the -1 stands first in the source and zeros also follow the 1 | PROVEN, 0x55b30 |
| `if (!(t < 1.0f))` against `if (t >= 1.0f)` | `test ah,5; jnp` against `test ah,1; jne` | PROVEN, 0x50130 |
| `if (n > 0) { for (i = 0; i < n; i++) .. }` | `n` is tested twice before the loop and the loop start is aligned | PROVEN, 0x54b60 |
| `if (a[i]) f(a[i]);` with `int i = rand() % 3` | element in eax; a pointer variable `T *p = a[rand() % 3]` uses edx | PROVEN, 0x55500 |
| `v *= 2000.0f; f(v[0], v[2]);` against `f(v[0] * 2000.0f, v[2] * 2000.0f)` | the first keeps the scaled vector in the frame (stores, then pushes); the second multiplies while the arguments are pushed | PROVEN, 0x561e0 |
| `static const float k = 2.0f;` at file scope, `x * k` | `fld k; fmul x`; the literal becomes `fadd st,st` | PROVEN, 0x52bf0, 0x55500 |
| `list` of an array member released by an inline method of the member struct | index addressing `[edi+esi*4+..]`; the loop written in the caller becomes a pointer and a down-counter | PROVEN, 0x53810 |


## Boss queenroach (lane G02)

- PROVEN by component: `a + b < (float)server->loc_time` gives `fadd; fld qword; fxch; fxch; fcompp`; `a + b < get_time()` with an inline `double get_time() const` gives the same without the two `fxch` (0x15200, 0x15760 against 0x15c30, 0x16570); `(float)server->loc_time > a + b` loads the time first.
- PROVEN by component: `attack_start = get_time();` against `attack_start = server->loc_time;` moves a later `push 0` behind the first `fmul` (0x15e50).
- PROVEN: `game_module->get_state()->difficulty` and `game_module->get_game()->world` with inline getters give `mov eax,[r+10]; mov ecx,[eax+20]; push; mov ecx,this`; without the getter the registers rotate (0x12aa0, 0x15e50).
- PROVEN: `70.0f + (15.0f * i)` and `i * 15.0f + 70.0f` order the stores behind them differently (0x16110).
- PROVEN: two statements `skmod_remove_anim(...); active = false;` written in place clean the stack first; the same statements in an inline method store first (0x15200, 0x141a0).
- PROVEN: `return v;` through a hidden pointer leaves `mov eax, ecx` at the end of a function that seems to have a `vec3_t *` as its first argument: it returns `vec3_t` by value (slot 94, 0x16d60).
- PROVEN: `f(get_world_pos() + vec3_t(0.0f, h, 0.0f))`, not a local vector that is changed (0x4fd00).
- PROVEN: `b ? vec3_t(0, 0, 0) : vec3_t(0, h, 0)` inside a sum: the order `(b ? .. : ..) + v` decides which operand is loaded first (0x15760).
| `T *p = spawn(...); if (p) { ... p->a = pos; p->b = pos; }` with `vec3_t pos` declared before `p` in the outer block | the compiler assumes that `p` may point to `pos`: every member is loaded and stored in turn, nothing is shared or reordered. `pos` declared inside the `if` gives loads that move and are shared | PROVEN, 0x5a4f0, 0x578f0 |
| `float time = get_time(); now = get_time();` | `fst [local]; fstp [member]`; `now = time = x` and `time = now` give other orders | PROVEN, 0x588a0 |
| `__max(b, a)` against `a < b ? b : a`, both in memory | `fld b; fld a; fcompp` against `fld a; fcomp b` | PROVEN, 0x588a0 |
| a `vec3_t` at function scope against one in the block that uses it | another stack slot: order in the frame is uses * 1000 / size within what is alive together (tools/slots.py) | PROVEN, 0x590f0 |
| `vec3_t v;` at function scope and `v = get_world_pos(); v[1] += k;` in the block, against `vec3_t v = get_world_pos();` in the block | not only the slots: `fld [eax+4]` directly from the source instead of a copy through the frame | PROVEN, 0x5ca30 |
| `static const int t[10] = {..};` in a header | dropped if unused, but emitted in .rdata as soon as an inline function of the header uses it, even if that function is never called; explains tables without a reference behind vtables | PROVEN for the compiler by a test, HYPOTHESIS for 0x132f6c, 0x133464 |
| `get_time() >= next` against `next <= (float)server->loc_time` | the inline getter copies the double to the frame, then `fld next; fcompp`; the direct member is compared in place | PROVEN, 0x5c710 |
| `get_time() - x > 0.3f` with the double getter | `fcomp qword`; `(float)server->loc_time - x > 0.5f` gives `fcomp dword` | PROVEN, 0x5b830, 0x5ccb0 |
| `static const float k` at file scope as a factor or divisor | read from memory, not folded; `static const double` as an argument is pushed from memory | PROVEN, 0x588a0 |
| `bool pressed = (command & WPF_FIRE) != 0;` before the `if` | `shr; test cl,1` instead of `test byte ptr` | PROVEN, 0x5b940 |
- PROVEN: `x.b = (float)server->loc_time + x.a;` loads the time first; without the cast `x.a` is loaded first (0x10ed0).
- PROVEN: `if (damage <= 0.0f) return;` gives `jnp`, `if (damage > 0.0f && ...) {}` gives `jne` (0x10e70), as in 0x13b00.

## p3shared (lane E2)

- PROVEN: an alignment `nop`/`lea` in front of a join inside a branch comes from a compiled-out assertion, `do { } while (0)` (V_ASSERT); 0xe370, 0x122d0.
  `default: V_ASSERT(0); case X:` keeps a separate default label, so the jump table starts at 0 instead of `dec eax` (0x2e900).
- PROVEN: constructor and destructor of a class with lists but without unwind frame: the unit was compiled without `-GX` (0x27d10, 0x27d60).
- PROVEN: a search loop over a list with one pointer reads `prev->next` everywhere, there is no second pointer (0x1bd90).
- PROVEN: the order of statements in a constructor decides `or mem,imm` against load/or/store (0x1ab50) and the register that holds -1 (0xd2f0).
- PROVEN: V_MIN/V_MAX over float casts keep the assignment to itself, `fld x; fstp x` (0x15df0).
- PROVEN: globals copied to locals in a block of their own and then passed are all loaded before the store in front of the call (fixed tables, 0x2e900).
- PROVEN: equal returns are merged with an earlier one; when the jumps lead to a later exit, the original had a common label `goto bad;` (0x2e900, 0x12d70).
- PROVEN: `memcpy(to, ..., n); to += n; z->next_out = to;` against `z->next_out += n`, and the place of the declaration of n among its neighbours, decide the registers (0x2efb0).
- PROVEN: `x = data[i++]` against an inline `next_byte(data, i)` (returns int): the inline gives `movzx edx` + `mov [..], dl` and other registers for
  data and the length. `int i = 2;` stands before `int length = get_word(data);` (0x12850, 0x12a70, 0x12b40).
- PROVEN: `(data[i++] << 8) + data[i++]` in one expression reads one byte twice (`imul r, r, 0x101`), so the original did not write that.
- PROVEN: a loop counter used again for a later loop (`for (i = ...)`) instead of a new one rotates all registers of the function (0x12dc0).
- STRONG: a vec3 helper that is called while a bigger one is expanded sits in a nested inline helper with 56-61 of the budget left (0x23a60).
- STRONG: arguments pushed with `sub esp, 0xc; fld; fstp` went through an inline wrapper with float parameters, direct lvalues are pushed with `mov; push` (0x14c70).
- PROVEN: `if (a != X && a != Y) return; if (a == Y) {..} else {..}` gives `cmp X; je; cmp Y; je; ret` with the second test already decided; a `switch` gives `dec` chains (0x154b0).
- PROVEN: `if (flag) loop1; else loop2; if (!flag) A; else B;` is threaded: the exits of loop1 jump straight behind A. No `goto` is needed (0x9170).
- PROVEN: `logf(x)` of math.h, `(float)log((double)x)`, gives `fxch st(1)` twice behind `fyl2x`; `(float)(k * log(x))` does not (0x15670).
- PROVEN: `v.set(0, 0)` against `v[0] = 0; v[1] = 0;` changes the number of inline sites and so whether a later helper is expanded or called (0x14a50).
- PROVEN: bit fields of type `unsigned char` are set with a byte `or`, those of type `unsigned int` with a dword `or` (0x109d0).
- PROVEN: code with `_EH_prolog`, `push imm; pop reg`, `leave`, called `strcmp` and every variable in the frame comes from a file of its own with /Os /Ob1 and no other optimization (unit flags `-Od -Os -Ob1`). String literals that occur twice in such a file are stored twice, because /Gf is off (0x93c0-0x9b46). `#pragma optimize` in a -O2 file gives the same code but pools the strings, and does not expand inline functions of the headers.
- PROVEN: without optimization the local variables lie in the frame in an order that depends only on their names, inlined parameters and locals included. Compile a test function with many candidate names and read off the order to choose names (0x93c0).
- PROVEN: `x = NULL; .. x = new T; T::init(sizeof(E), n, x)` with a static inline `init_mm_only` gives the constants of `set_pars` (0x18c90).
- PROVEN: a helper that the original calls deep inside another one (`vec3_t::mul` in `normalize()`) needs more inline sites after it: two getters (`get_tdelta()`, `get_value()`) and `mult_point(&r, p)` instead of the bare member and `mult_point_matrix` moved 374 bytes to 0 (0x18470). `python -I tools/inl.py` shows the share of every site.
- PROVEN: `delta = a - b;` on a declared vector keeps the components on the FPU for the length that follows; `vec3_t delta = a - b;` and `vec3_sub(&delta, a, b)` do not (0x18470).
- PROVEN: `d = z * z; d += x * x;` squares z in place (`fld st(1); fmulp st(2)`); `d = x * x + z * z` in one expression copies both (0x288f0, 0x28ec0). But 0x275a0, inside an `if (player)`, has the first code from the one expression: try both.
- PROVEN: a getter `(float)get_time() + 0.05f` instead of `(float)server->loc_time + 0.05f` changes where the constant arguments of a later call are pushed (`push 1` after the `lea`), and the order of the `fadd` operands of a following `+=` (0x264f0, 0x2b0a0).
- PROVEN: `vec3_t a; a = p - q; a[1] = 0; a.normalize();` keeps the temporary and the copy apart; the initialised form `vec3_t a = p - q;` has one variable less (0x2a9b0). The same for `pos = m.r_position; pos[1] -= 4;`, which also changes the number of inline sites (0x25900).
- PROVEN: `v_min(1.0f, t)` with the constant first gives `fld 1.0; fcomp st(1)`; `if (t > 1.0f) t = 1.0f;` stores first and compares with memory (0x297a0).
- PROVEN: `if (p) write(f, &p->x, 4); else write(f, &none, 4);` pushes the 4 before the test; `write(f, p ? &p->x : &none, 4)` after it (0x298f0).
- PROVEN: an argument computed into a local float first (`d = f(x) * c; g(d, 3);`) is stored and pushed with `mov`; written inside the call it is `push ecx; fstp [esp]` (0x2a7e0, 0x2add0).
- PROVEN: `n -= (float)server->loc_tdelta` loads the delta first and uses `fsubr`; without the cast `n` is loaded first (0x2a320).
- PROVEN: `!(a < b)` gives `test ah, 5; jnp`, `a >= b` gives `test ah, 1; jne` (0x2abd0).
- PROVEN: a function called through a static inline wrapper is hoisted out of a loop later than one called directly: this orders the `mov reg, [__imp_f]` before the loop (0x27d00).
- PROVEN: `n++` before a call, in a branch where n is known, becomes a constant; after the call it is reloaded and incremented (0x2a320).
- PROVEN: an empty `do { } while (0)` (a check that is switched off) aligns the code behind it to 16 like a loop start (0x11c0, 0x1dc0).
- PROVEN: `get_time() - member > y` with the inline getter that returns double gives `fld diff; fld y; fcompp; test ah, 5; jp`; `(float)server->loc_time - x > y` gives `fcomp y; test ah, 0x41; jne` (0x44c0, 0x48c0, 0x4a90).
- PROVEN: `from = a; from[1] = pos[1] = 0; d = from.dist(pos);` leaves only x and z, with dz stored first; two float locals and `sqrt(dx * dx + dz * dz)` give other code (0x4c80).
- PROVEN: `delta = goal - pos; delta[1] = 0.0f;` on a declared vector: the dead component disappears but its inline sites are counted, so later helpers are called (0x3610, 0x3e20).
- PROVEN: `vec3_t pos;` at the top of the function with `pos.set(..)` in the block, against `vec3_t pos(..)` in the block: changes stack slots and whether a following vector copy is done in pairs of load and store (0x3990, 0x5060, 0x51e0).
- PROVEN: `float time[2]` (now, last frame) in place of two floats changes the slot order of all small locals; tried when only slots differ (0x3990, 0x4670).
- PROVEN: a counter that starts at 0 and is used as `n / (count + 1)` lives in the register as count + 1 from the start; this decides which variable gets ebx (0x31c0).
- PROVEN: `memset(&p, 0, sizeof(p))` on one pointer member leaves a dead `lea reg, [this + p]` (0x1dc0).
- PROVEN: `const vec3_t &here = m.r_position; v += here;` against `v += m.r_position`: order of the two loads of x (0x5a10).
- PROVEN: `neck -= offset; return neck;` has one temporary less than `return neck - offset;` (0x4bf0). `sway[0] *= scale * 0.5f` reloads after the store, `x = x * scale * 0.5f` stays on the FPU (0x3e20).

## Lane G14 (duke_base 0xf9510-0x10a440), each PROVEN by a STRICT function unless said otherwise

| original shows | source that gives it |
|---|---|
| `fild dword` load of the integer converted before the float: `fld qword; fsubr` against `fld float; fsub qword` | `f -= (float)x;` loads the delta first without the cast (0xff310 against 0x104900) |
| `test ah, 1; jne` against `test ah, 5; jnp` after a float compare | `if (x >= step) { ... }` against `if (x < step) return;` |
| `fild qword; fmulp` for an unsigned factor | `u * expression` with a double expression (`sin(...)`); after a `(float)` cast VC6 gives `fimul dword` (0x109030) |
| memory compares on a switch done twice on the same value | the switch is inside an inline member (`wrap_point(int &)`, 0xfbce0, 0xfd330) |
| EH state 1 and an unwind funclet in a destructor | a member of a template class with an empty destructor; a plain struct gave state 0 in the second destructor of the unit (0x10b.. decal_wrap_e) |
| a vector of a loop body has its own stack slot, apart from the temporaries of the code before the loop | declared at the top of the outer block (`vec3_t d;` before `p = row = ...`), not in the loop (0x107240: 363 bytes to 56) |
| `and eax, edx; sar eax, 8` on a clamped integer, the result stays in eax | an inline function `max(0, level) >> 8`; `__max` and `?:` give `and edx, eax` and a second register (0x107240) |
| `fst [z]; mov` of z first, then `fstp` of the other copy | `p = row = a + b * x + c * y;`; `row = p = ...` and two initialised declarations order the copies or the slots differently (0x107240) |


## Lane G04 (projectiles, small monsters)

- PROVEN: the getters `get_time()` / `get_tdelta()` (inline double) decide the order of float code. `spawn_time = get_time(); expire_time = spawn_time + 20.0f;` puts the `lea` of a later call after the `fadd` (0x38dd0); `(end - start) * (float)get_tdelta()` puts a later member store after the `fmulp`, `(float)server->loc_tdelta` before it (0x3ad90).
- PROVEN: `get_time() > sound_time` loads both sides (`fld qword; fld dword; fcompp; test ah, 5`); `sound_time < get_time()` loads them the other way round (0x37a70).
- PROVEN: one more free inline site after `v.normalize()` lowers the share of `vec3_normalize`, so that `vec3_dot` is expanded and `mul` called: `is_expired()` instead of `now >= expire_time` (0x3c050).
- PROVEN: `V3_COPY(a, b);` instead of `a = b;` saves 89 of the inline budget, so that a later `=` is expanded (0x3c2e0).
- PROVEN: `vec3_t *origin = &start; pos = *origin + offset;` loads offset first in all three components, `start + offset` only in two of them (0x3b240).
- PROVEN: `v[0] = 0.0f; v[1] = 0.0f; v[2] = a;` on a member gives `[ecx], [esi+d], [esi+d]`; `v.set(0.0f, 0.0f, a)` gives `[ecx], [ecx+4], [ecx+8]` (0x37030, 0x37090).
- PROVEN: `path_index += step;` and `path_point[path_index]` in both branches against a local index: other registers for the element address (0x370d0).
- PROVEN: `strcmp("literal", key)` gives esi = literal, edi = key; the other order is reversed (0x3a750, 0x3b610, 0x3bab0).
- PROVEN: `return f() ? false : true;` in a bool function gives `neg; sbb al, al; inc al`; `return !f();` gives `sbb eax, eax` (0x39430).
- PROVEN: `float d = expr; pos[0] += d;` gives `fld m; fadd st(1); fstp m; fstp st(0)`, the direct `+=` gives `fadd m` (0x3b680).
- PROVEN: `int index = desc->material_idx; f(index)` gives `movzx`, the member itself `xor; mov ax` (0x3b070).
- PROVEN: `get_world_pos() - vec3_t(0.0f, 50.0f, 0.0f)` leaves only the subtraction of y: the zeros are folded (0x37470).
- PROVEN: `__max(0.0f, __min(255.0f, x))` repeats the inner comparison, `fld 255; fcomp; fld 0; fcomp; fld 255; fcomp` (0x36be0).
- PROVEN: `float rate = 1.0f / lifetime; rate *= dt;` keeps the reciprocal and the product apart (0x3a2f0, that part only).

## duke_base ui views (lane G15)

| Idiom | Effect | Level, tested at |
|---|---|---|
| `v_min(a, b)` / `v_max(a, b)` of p3_system.h against `__min` / `__max` of stdlib.h | the template takes `b` first into a temporary, then `fcom`; the macro computes `a` first | PROVEN, 0x11bfc0 |
| `float border = member_int;` used twice in one statement group against the member used twice | with the local both values stay on the FPU until both operands of `v_max` exist (`fild; fsubr st(1); fstp st(2); fstp st(0)`), the member gives `fxch; fisub` | PROVEN, 0x11bfc0 |
| loop over `cached[i]` in an inline function with pointer parameters against the loop on the members in place | SIB `[i + this]` against `[this + i]` | PROVEN, 0x11bfc0 |
| inline `rect.width()` = `fabs(l - r)` on a member rect | the operands are read through the rect's address (`[edi+4]`), written in place through `this` | PROVEN, 0x11ab10 |
| `for (int i = 0; i < 1; i++) flag[i] = false;` on a `bool[1]` | the store stays behind the vtable store of the constructor, before the `or` in memory; `flag = false` is moved in front of the vtable store | PROVEN, 0x117780 |
| flags parameter `int` against `char` | `mov ecx, [esp+..]; mov eax, ecx; and eax, 0x10` against `mov cl, byte ptr` | PROVEN, 0x11cc70 |
| bounding box of markup: one inline `unite` with `__min` / `__max` | the first member is stored only on change, the other three through `fstp` | PROVEN, 0x11ab10 |

## Lane G13 (particles, CD check, mover drawing)

- PROVEN (0xe9340): `found = false` at the end and one `return found;` give one epilogue; an early `return false;` does not.
- PROVEN (0xf8680): `if (!p) return n;` inside the loop shares the epilogue where `break` makes a second one. A product with a common factor assigned in both branches (`if (c) a = x * k; else a = y * k;`) is merged at the tail and reloaded; with `?:` it stays on the FPU.
- PROVEN (0xf7b50): in a product of several `V_MAX` the parentheses decide the order of the `fmul`; `(&member)->receive()` keeps the call virtual.
- PROVEN (0xf8650): `lo + (hi - lo) * (x * k)` and `x * k * (hi - lo) + lo` differ in the load order.
- PROVEN (0xf85c0): `if (span <= 0.0f || ...) return` tests with `jnp`, `if (span > 0.0f && ...)` with `jne`.
- STRONG by component (0xf4130): loops that use one slot in the original share one `i` of the function, loops with another slot have their own. A counter whose float form is kept in memory (`fild n; fst t; fcomp`) is a second counter `j` beside `n`, both counted in the body.
- STRONG by component (0xf4130): `(v.normalize() *= f) += w;` and the same in three statements differ in the operand order of later, unrelated sums and products.
- STRONG by component (0xeed10): a vector function that the original calls out of line although the budget is not spent was reached through a member (`v.normalize()`), so it is a nested site.
- NEGATIVE: no common body for `vec3_t::minimum`/`maximum` (cd_mesh) and `lower`/`raise` (map_e): eight spellings with `x` and `dp()[0]` tried.
- PROVEN (0x6a6e0): one more inline function in `p3_math.h`, used nowhere in the unit, exchanged two equal-weight stack slots. Before a helper goes into a common header, run the whole check.
- PROVEN: `while (node) { cur = node; ...; node = node->next; }` against `for (node; node; node = next) { next = node->next; }`: with a call `remove_pos(cur)` at the end the first keeps cur in memory and node in the register (0xe57f0).
- STRONG: `for (n = first; !found && n; n = n->next)` tests n at the top and found at the bottom; `n && !found` the other way round (0xe4bd0).
- PROVEN: an empty `case 0xff: break;` at the end of a switch is dropped, `case 0xff: return;` leaves its two compares although nothing follows the switch (0xe1e80).
- PROVEN: `bool moved = a != b || c != d; if (moved) A; else B;` puts A first; the condition inside the `if` puts B first (0xe1600).
- PROVEN: `char s[256] = {0}` stores a zero register (`xor dl, dl`), `= ""` loads the byte of the literal (0xe5e40).
- PROVEN: bool variables of several cases of a switch declared once at the top of the function share one slot in their order of declaration; declared in each block they get other slots (0xe0c80).
- PROVEN: `p = game_module->state; *p = old;` loads the pointer before the address of old, `*game_module->state = old;` after it, when operator= is a call (0xe2640).
- PROVEN: early `return` in a branch that the original leaves by the common end duplicates the end; `else if (name) { ... }` without a last else gives the original `return 0` by jump threading (0xe1b00).
- STRONG: string literals of the functions lie in .data in front of the variables defined after them, so the place of a table in the data tells its place in the file (cvars at 0x174720 after the texts of 0xe5e40).

## Lane G16 (decals, doors, ui windows)

PROVEN: seen in a STRICT function. STRONG: seen in a function that still differs in a few bytes (`near/`).

| Idiom | Effect | Level, tested at |
|---|---|---|
| `if (!count) return count;` in an inline, instead of `return 0` | the result shares the home of the caller's variable | PROVEN, 0x10b410 |
| `*out = x; out_count++; out++;` | `inc [mem]` and `add edi`; `*out++ = x` copies the pointer first | PROVEN, 0x10b960 |
| `return negative ? -side : side;` or `if (negative) side = -side; return side;` | same work, other registers; try both | PROVEN, 0x10b860, 0x10b960 |
| `(a * b) / c` or `a * b / c` | decides the order of `fmul` and the loads | PROVEN, 0x111480 |
| `start.subm(pos, vec3_t(w, h, d)); end.addm(pos, vec3_t(w, h, d));` | each temporary has 2 uses and joins another slot than one named vector with 4 uses | STRONG, 0x10bb60 |
| `int material;` before the loop instead of inside it | other order of equal stack slots, although no instruction changes | STRONG, 0x10bb60, 0x10ce10 |
| getter `new_point(i)` instead of `points[point_count + i]` | smaller S and more sites: `vec3_dot` inside `vec3_normalize` is called as in the original | STRONG, 0x10bb60, 0x10ce10 |
| `float blue = ..., green = ..., red = ..., alpha = ...;` followed by the four casts | all values stay on the FPU, then four `_ftol` calls, last value first | STRONG, 0x10ce10 |
| copy and normalise in a nested inline | `vec3_t::operator=` is called instead of expanded | STRONG, 0x10c810 |

The second sort of the stack slots (more than 128 bytes) is not stable, so slots with an equal key change places when any other local gets another use count.
- PROVEN (0xd6060, 0xd6500, 0xd6b90, 0xd08b0): the clock of an entity was read through inline getters that return double (`p->size += get_tdelta() * growth;`, `delta = get_tdelta();`, `float now = get_time();`). `server->loc_tdelta` or a cast to float loads the object pointers in another order. Try the getters first where only the place of `mov ecx,[this+0e0h]` or of the `fld qword` differs.
- PROVEN (0xd5630): `vec3_t pos; pos[0] = …; pos[1] = …; pos[2] = …; q->pos = pos;` keeps the calls and stores in source order; `q->pos.set(x, y, z)` with named floats takes other stack slots.
- PROVEN (0xd4ba0): a reference to the member (`vec3_t &pos = debris->mass.r_position; f(&pos); pos += v;`) loads the member first in the sum; the member spelled twice loads `v` first. `(unsigned char)(rgb >> 8)`, not `(rgb >> 8) & 0xff`, left the frame 0x20 bytes smaller.
- PROVEN (0xd4ba0): `age *= 0.8f; … life = 1.0f - age;` instead of `life = 1.0f - age * 0.8f;` moves the `fsubr` behind the stores in between. A vector declared at the top of the function together with another one shares no slot with block temporaries.
- PROVEN (0xcf1b0, 0xd0530): `x *= y` with two members loads y first, `float t = x; x = t * y;` loads x first.
- PROVEN (0xd2c80): `(1.0f / a) * b` stays a division and a multiplication; `b * 1.0f / a` becomes `b / a`.
- PROVEN (0xd3f80): `__min(1.0f, __max(0.0f, expr))` with the expression inside keeps the value on the FPU; a named variable is stored.
- PROVEN (0xce200, 0xd3be0): `matrix->mult_point(&v)` evaluates the matrix before the constant arguments are pushed; `mult_point_matrix(&v, &v, matrix, 1, 12, 12)` pushes the constants first.
- STRONG (0xd5260): members set again right after an inline constructor remove the stores of the constructor, so the original can look like a constructor with another order.
- STRONG (0xd1680, 0xd6500): each additional local raises S and with it the inline budget 2*S; an inline call that is one step too late or too early can be fixed by naming a sub-expression.

## Plugins (lane D1: pmd, skmod, input, gl, dx8, loaders, psm, ds8)

PROVEN means: seen in a function that matches with this source. The other rows say what they rest on.

| Original shows | Source that gives it | Level, tested at |
|---|---|---|
| empty counting loop `dec r; jne` | `while (--j) a[j] = LITTLE_SHORT(a[j]);` with a macro that returns its argument; other bodies without effect vanish with the loop | STRONG, psm 0x7350 (all bytes equal, one call target unproven) |
| base and index exchanged in `[ecx+edx+d]`, or two registers rotated, everything else equal | assignments of a member to itself (`x = LITTLE_LONG(x);`) leave no code but are counted; check whether the file reader converts byte order | PROVEN, pmd 0x4e40 (18 to 0 bytes); STRONG, psm 0x7350 |
| line records without code in front of a check | the same conversions, one line for each member | PROVEN, pmd 0x4e40 |
| `imul` operand order and place of the pointer store in a block copy | `ptr = (T *)mem; size = n;`, the pointer before the size | STRONG, psm 0x7350 |
| rounded size computed before a block copy and kept in a stack slot, the plain size in a register | two locals with the size expression written out in both (`int n = a * b * c; int m = ALIGN4(a * b * c);`); `m = ALIGN4(n)` rounds after the copy or gives other registers to the whole function | PROVEN, psm 0x7dc0 (329 to 0 bytes) |
| additions of a size sum kept apart | one `size` variable assigned again for each step; one expression is folded | STRONG, psm 0x7350 |
| other stack slots for the counter of the last loop | a separate `int k` for that loop | STRONG, psm 0x7350 |
| `fld st(0); fcomp` | the assignment inside the condition: `if ((x = expr) >= y)`, `(used = a - b) > 0` | PROVEN, psm 0x3fb0 |
| x and y of a vector stay on the FPU | vectors declared first and assigned later | PROVEN, psm 0x5cc0 |
| success code stands at the end of the function | success in the `else` branch | PROVEN, ds8 0x3750 |
| `cmp eax, 0` after a hit, the miss path jumps straight to the error | an inline search function that returns -1 | PROVEN, ds8 0x3750 |
| other dead parameter slot used for a local | order of the declarations (`size` before `buffer`) | PROVEN, ds8 0x35e0 |
| compare in front of the stores of both branches | `!=` case first, both branches with `set(...)` | PROVEN, ds8 0x2b50 |
| bounds check jumps to a shared exit before the pointer moves | `if (fptr + n > end) goto eof; fptr += n;` | PROVEN, psm 0x7cb0 |
| priority of `item` in a `ci_*` helper | `item->parent ? item->parent : item` instead of an `if` | PROVEN, skmod_alloc, play_animation, ray_collide |
| shared block of a flag tested after a switch | flag: behind the first case; `goto`: behind the last one | PROVEN, input 0x2290 |
| register rotation after an allocation | `mem_sys_alloc(count * 4)` against `new char *[count]` | PROVEN, skmod 0x24d0 |
| which pointer carries a loop over two tables | pointer locals for both, in this order | PROVEN, gl |
| `cmp [mem], al` against `cmp al, [mem]` | `reg.current.x != state->x` against the reverse | PROVEN, gl |
| value reloaded after `call get_value` | the inline function of the header is not emitted yet; once emitted, its side effects are known and values stay in registers | PROVEN, dx8, gl |
| `or` of a bool without `setne` | `bool \|= bool`; CodeView lists bool as `unsigned char` | PROVEN, dx8, gl |
| `x` in another register | `x ? x * 4 : 1024` against `y = x * 4; if (!x) y = 1024;` | HYPOTHESIS, loaders 0x1000 (46 to 4 bytes) |
| which of equal case tails survives | order of the cases in the source, across switches | HYPOTHESIS, loaders 0x6110 |
| `jb` against `jbe` | `if (v >= 255) v = 255;` against `> 255` | PROVEN, loaders |
| function whose address-taken locals stay in registers across calls, or are read again after every call | the compiler looks into a callee whose body stands EARLIER in the same file: it then knows that the locals are not kept or changed. Callee later or in another file: read again. So the order or division of files shows in the code | PROVEN, 0x1fb90 (separate file; ten different sets of headers make no difference) |
| local whose address is passed to a function stays in a register, is stored once and read again directly behind that call; its stack slot is shared with later variables | the called function stands earlier in the same file AND is not `static` (all functions it hands the pointer to as well). With `static` the compiler does not use what it knows and reads the local from memory at each use | PROVEN, loaders 0x6cb0 (815 to 0 bytes) and a small test |
| which of equal case tails survives, second part | the merge also takes in a small `switch` with the same tail: `if (c == A) f(); else if (c != B) error();` written as `switch` lets its `je` go to the shared copy; then the order of the cases decides (tails are kept at the last switch that has them last) | PROVEN, loaders 0x6110 (538 to 0 bytes) |
| `count` and the total are incremented with one register each, not interleaved | `a[n++] = f();` against `a[n] = f(); n++;` | PROVEN, loaders 0x5800 (30 to 0 bytes) |
| the result of an allocation stays in eax while the item is used, `mov edi, eax` stands behind that | one running pointer: `char *p = (char *)alloc(); ...; T *t = (T *)p; p += sizeof(T);`; with a third variable `mem` for the block, or with `p` derived from `t`, the registers of the whole function change | PROVEN, psm 0x2c80 (214 to 0 bytes) |
| `test eax, eax` before a `delete` although the same pointer was used just before | a local reference to the global pointer (`vptrlist_t *&list = skmod_anims;` loop, `delete list; list = 0;`) or a pointer to it. With the global written out, or in an inline function that takes it by reference, the test is removed; the registers of the rest change with it | PROVEN, skmod 0x21a0 (259 to 0 bytes) |
| in a loop, a pointer that is still in a register is taken again from its stack slot | the rest of the body stands in `if (x) { ... }`; with `if (!x) continue;` the register is kept and all later names shift | PROVEN, dx8 0x5e00 (1420 to 13 bytes) |
| matrix elements copied with the two registers in the other order | direct access `m.data[8] = m.data[12];`; the inline `m(2, 0)` takes one register more on the way | PROVEN, dx8 0x5e00 (13 to 0 bytes) |
| base and index exchanged in the address of a table element in an inlined helper | a local pointer to the element (`T *desc = &inst->adescs[i];`) used only for the later assignment, the call of the helper still written with `inst->adescs[i]` | PROVEN, psm 0x3cd0 (1 to 0 bytes) |
| a field is compared from memory (`cmp dx, [l]`) and read again later (`movzx ebx, [l]`) | width and height are computed before x and y are assigned; with x and y first the compare loads the field into a register | STRONG, gl 0x3320 (this part equal, the function is still open) |
| two adjacent loads into registers in the other order, everything else equal | can be a tie that depends on how many declarations stand in front (inp_open 0x6cb0: 4 bytes differ with 0, 3, 60, 130 more prototypes, equal with 10, 25, 260, 500). Tells nothing about the source; test with extra prototypes before trying spellings. Eight other near misses do not react to it | PROVEN, 0x6cb0 |
| `if (list && (list->x & F))` tested again after the loop that it controls | an inline `bool is_x(node)` as loop condition keeps the second null test; the condition written in the loop is threaded and loses it | PROVEN, 0x234e0 |
| `f(a, c ? b : "")` against `if (c) f(a, b); else f(a, "");` | both give two calls, but with ?: the constant is loaded into a register first (`mov eax, ""; push eax`), with if/else it is pushed directly; later registers change too | PROVEN, 0x22740 |
| pointer of a scan loop in another register than expected | a variable of its own for the loop (`for (const char *s = p + 1; *s; s++)`) instead of stepping p, which is used again further down | PROVEN, 0x22740 |
| `x = f(); failed = IS_ERR(x)` kept as an int and tested | `int failed` set in both branches (call: IS_ERR(x), otherwise 1) and tested once afterwards | PROVEN, 0x3b80 |
| `static T a[8];` with constructor: loop with calls in _$E | the constructor is defined out of line after the array; an inline constructor gives ??_H | PROVEN, 0x23d90 |
| `do { ... if (!n) break; ... } while (1);` against `for (;;)` / `while` | the first keeps the loop as written, with the imports loaded before it; the others are rotated | PROVEN, 0x1aee0 |
| jump table entry of a case that does nothing but leave | `case X: goto done;` (common exit) has its own entry and takes part in the comparison tree; `case X: break;` is removed | PROVEN, 0x26340 |
| slot order of two locals of byte size | changes when one of them is declared at function scope instead of inside the loop | PROVEN, 0xb970 |
| `for (i = 0; i < n; i = p - buf) { type = *p++; ... }` | the index is computed from the pointer at the end of each round, there is no second counter | PROVEN, 0xbfe0 |
| `unsigned char num = *p++; count = num;` against `count = *p++;` | byte register first and then widened, against a direct movzx | PROVEN, 0xc2e0 |

- A member function that gets a body in a shared header changes functions that do not use it (psm 0x1da0; `operator*` of vec3_t in p3_math.h).
- Locals of two branches that do not share stack slots are declared at the top of the function; two values in one slot are two variables.
- `_alloca(n)` rounds to 4 itself.
- PROVEN (0x6a6e0): one more inline function in `p3_math.h`, used nowhere in the unit, exchanged two equal-weight stack slots. The same function changes when a structure of `game_types.h` gets two more members. Before anything goes into a common header, run the whole check.
- PROVEN (0xd76e0): `float dt = get_tdelta();` (inline, returns `double`) lets the next load go in between `fld` and `fstp` after the `fld`; `server->loc_tdelta` written in place moves it before the `fld`.
- PROVEN (0xd7470): in a run of equal stores `v[0] = a; v[1] = b; v[2] = c;` and `v.set(a, b, c)` can differ by one place of one store.
- PROVEN (0xd76e0): `fld a; fsub st(1); fsubrp st(1)` is a statement written twice: `a -= x * y; a -= x * y;`.
- PROVEN (0x849d0, 0x86d00): `v.reset()` in place of `v.set(0, 0, 0)`: `set` is then a site inside an inlined helper and gets `remaining / n`; when that is below 62 it becomes `push 0; push 0; push 0; call vec3_t::set` in the middle of a function whose later vector operators are still inline.
- PROVEN (0x849d0, 0x86d00): `vec3_t a; a = b - c;` against `vec3_t a = b - c;`: 89 more of the inline budget (operator=) and one more 12-byte temporary. First thing to try when later `+=`, `set` or `rotate_yaw` is a call in the original and inline in ours; the reverse when it is too much.
- PROVEN (0x849d0, 0x803a0): two or four vectors with the highest offsets of the frame although they are used often: `vec3_t line[2]`, `vec3_t dirs[2]` (24 bytes sort behind all 12-byte slots).
- PROVEN (0x849d0): a vector declared at the scope of the surrounding block and used in an inner one gets its own slot; declared in the inner block it joins the slot of an expression temporary.
- PROVEN (0x86d00): `v[0] = a; v[1] = b; v[2] = c;` has more inline sites than `v.set(a, b, c)`, so an earlier nested helper (`rotate_yaw` -> `rotate_yaw_rad`) gets a smaller share and stays a call.
- PROVEN (0x86ad0): `if (--n >= 0) { ... } else x = 0.0f;` lets the `else` part share the code of an equal later block (`js` forward); `if (--n < 0) x = 0.0f; else ...` copies it.
- PROVEN (0x86ad0): `i = rand() % 3 + 12; f(i); i -= 12;` keeps `i` in one register (`add edi, 12` / `add edi, -12`); `f(i + 12)` uses `lea`.
- PROVEN (0x83f40): with equal assignments in all four arms the spelling of the conditions (`if (f) a else b` / `if (!f) b else a`) decides which copy survives the merging of the tails; try all four.
- STRONG (0x842e0): `vec3_t top; top.set(0.0f, h, 0.0f); top[1] += y;` where only [1] is read: `fld h; fstp [slot + 4]`, the other two stores vanish.
- STRONG (0x855d0): `if (f(a) >= g(b) * 0.75f)`: result of f stored before the call of g, `fcomp` against memory. A named variable for f(a) is moved behind the call.
- STRONG (0x86d00): two bytes-equal sources of one function differ by the order of a lea/push pair depending on whether another long function stands in front of it in the file. Do not trust such a difference before the file is complete.

## Data of the headers (lane DATA, duke_base)

- PROVEN: `x > max_power[1]` with `static const int max_power[10] = { 20, 30, 30 };` of a header puts 30 into the code and still emits the array in .rdata of the unit (0x5ed00, 0x5f430, 0x79bd0). An unreferenced table in .rdata therefore means: the unit uses an element by a constant index. Arrays and constants no code names are dropped.
- PROVEN: own .data/.rdata of a unit stands before its COMDATs, so a table without a reference behind a vtable belongs to the NEXT unit (0x132f6c is forcefield_e, not ego_e).
- PROVEN: `static const char *p = "..";` of a header is emitted in every unit that includes it, used or not, in the order of the includes. `tools/datamap.py` shows the order of the original; put `weapon_states.h`, `menu_command.h`, `state_dirs.h`, `particles_class.h` into new units in that order.
- STRONG: `static float t = -1.1f;` inside a `static inline` function of a header is emitted behind the file-scope data of the unit (0x15e94c).

## Lane RW1 (structures found by writing stuck functions anew)

| Original shows | Source that gives it | Level, tested at |
|---|---|---|
| a loop over an array member keeps the index (`[esi+ebx*4+28h]`, `inc ebx; cmp ebx, ebp`) and all registers are pushed at entry | a pointer local for the array in front of the loop (`const unsigned int *triangles = node->triangles;` … `triangles[i]`); `node->triangles[i]` is reduced to a moving pointer and a down-counter | PROVEN, 0xc3680 (526 bytes to 0) |
| only two registers exchanged in a small function with a combined mask (`test byte ptr [p.x], 0E7h`) | the bits tested one by one, `!(p->x & A) && !(p->x & B) && ...`: folded to one mask, but every test counts as a use of `p` | PROVEN, 0x99440 |
| a `bool` local stays in the frame while another flag has the register | the old value kept as `unsigned char` beside `bool state`; both `bool` give the state the register | PROVEN, 0x9c9c0 |
| two or three complete copies of a call, one of them with its argument stored between the pushes | a variable of its own in every branch (`{ unsigned char msg = a; send(&msg); } else { unsigned char msg = b; send(&msg); }`) under one common condition; one variable for all branches merges the pushes | PROVEN, 0x9c9c0 |
| squares added in place (`fld st(2); fmulp st(3); ... faddp st(3)`) | `d = z * z; d += x * x + y * y;` and no other division of the sum | PROVEN, 0xbfca0 |
- PROVEN: `static float t = -1.1f;` inside a `static inline` function of a header is emitted at the place of the function in the source, not behind the file-scope data; the original of 0x15e7b0, 0x15e8b8, 0x15e94c has it behind the class name.

## Grenades and homing fragment (lane G01, 0x428b0-0x46610)

| Bytes | Source | Evidence |
| --- | --- | --- |
| `lea` of the next call's argument before the `fadd` | `x = (float)get_time() + left;` against `(float)server->loc_time + left` | PROVEN, 0x449d0, 0x46400 |
| one call, only the middle argument conditional | two calls: `if (a >= 0) f(r, (float)a, p); else f(r, 5.0f, p);` | STRONG, 0x43af0 (those bytes agree; the function is a near miss) |
| tail of an if chain repeated in every arm | an assignment that stands at the end of both outer branches (`mass.c_rotation = spin;`) instead of once behind them | PROVEN, 0x43f80, 0x45c30 |
| clamped value through a memory temporary and `fcom` | `step = -dt; if (step < -x) step = -x;` with the expression repeated; V_MAX / v_max do not | PROVEN, 0x43f80 |
| loop counter going down, bound read once | `unsigned int count = data->count; for (i = 0; i < count; i++)` | PROVEN, 0x44670 |
| `test ah, 5; jp` against `test ah, 1` | `!(d < *dist)` against `d >= *dist` | PROVEN, 0x44670 |
| `fld st(2)` and later pops against `fxch; faddp st(2)` | `n ^ d` against `vec3_dot(n, d)`; mixed within one class | PROVEN, 0x43450 |
| flags read from the object again (`test byte ptr [ebx+0x48]`) | `else if (c->entity->type & 2)` although the first branch uses a local `entity` | PROVEN, 0x45300 |
| x*x, y*y, z*z added in another order | tie: `length_squared()`, `V3_DOT(n, n)` and one symbol more or less in the function (`get_time()` for `server->loc_time`) change it | PROVEN, 0x45300 |
| last `normalize()` calls vec3_normalize instead of being expanded | inline budget: an unused `vec3_t offset(0.0f, 0.0f, 0.0f);` costs enough (same in 0x48e30) | STRONG, 0x42a70 |
## Lane G17 (boss_porkchopper)

- PROVEN (0x6e30): `(float)((health - lost) * 0.6f) + lost` against `x * 0.6f + lost` with a local x: the cast and the repeated difference keep later stores behind the pushes of the next call. It looked like a lost block boundary (107 bytes of scheduling).
- PROVEN (0x9a80): `v[0] = a; v[1] = b; v[2] = c;` instead of `v.set(a, b, c)` changed the order of the subtractions of a `dist_squared` before it; `__max`/`__min` instead of V_MAX/V_MIN kept the inline budget where it was.
- PROVEN (0xdb90): an equal last statement of both branches, written once behind the if, gives two tails without hoisted pushes.
- STRONG by component (0xa990): the reverse: a constant that the original keeps in a register in one branch only, and immediates in the common tail, mean that the tail (`init(); track_point = 0; ...`) stood in both branches and was merged after the register allocation. This changed the registers of the whole function (0.87 to 0.93).
- STRONG by component (0xa990): two vectors declared together in each block (`vec3_t dir, way;`) share their slots with those of another block in order; one declared at first use or at the top of the function does not.
- STRONG by component (0xa990): `if (c) { ... snd_play(x ? a : b); } else { ... } last();` gives each arm of the `?:` its own tail with eax; if/else with the call in each arm takes ecx and edx (also 0x10370).
- STRONG by component (0xa990): the operand order of `a * k + b` can depend on the number of symbols before it in the function. If one sum of several equal ones is swapped, add a few unused locals as a diagnosis only: if that cures it, locals or an inline helper are missing.
- PROVEN (0x95d0): five nops in the middle of a GOG function are a removed call: see `post_link_edits` in config/oracles.json before looking for alignment.
- PROVEN (0x101b0, 0xd5e0): `vec3_t end = a - b;` copies through integer registers, `end = a - b;` on a declared vector stays on the FPU.
- PROVEN (0xd5e0): `const vec3_t &offset = offsets[n]; vec3_t target = base + offset;` sets the operand order of all three additions.
- PROVEN (0xcab0): `V3_DOT(a, b)` sums x, z, y, `vec3_dot` z, y, x. `float speed = 1.0f - V_MAX(...); f(..., speed);` puts `fstp st(0)` before the last push. A separate `float step = elapsed * k;` instead of `elapsed *= k` swaps two slots.
- PROVEN (0x9a80): a repeated block moved into inline members makes the caller smaller and with it the budget 2 * S: a later helper becomes a call.
- PROVEN (0x95d0): `bool on = a != 0; member = on;` gives setne and a byte store; `float now = (float)server->loc_time; switch (state)` keeps the time on the FPU.
- PROVEN (0xfea0): `r[1] = y; r[0] = r[2] = 0.0f;` stores y, z, x.
## Menu handlers of duke_base (lane G23)

All tested by strict or byte-equal matches of the named function; the alternative did not match.

- PROVEN: a flag against an early return: `bool done = false; if (c) { play(a); done = true; } if (!done) {...} return n;` keeps `n` in a register; `play(a); return n;` inside `if (n == 0)`
  lets the compiler return the constant and gives the register to another variable (0xa9000).
- PROVEN: `break;` followed by the common `return i;` against `return i;` in the loop: exchanged edi/ebx in a loop far before it (0xa5ed0).
- PROVEN: a condition through an inline getter, `if (module->get_state()->difficulty == 0) f(module->get_state()->difficulty)`, passes the loaded register; the member itself is replaced by the constant 0 (0xa98d0).
- PROVEN: `int size = count * sizeof(int); p = alloc(size);` against the product in the call: eax/edx/ecx rotation from there on (0xa78e0).
- PROVEN: `if (a) {f; f; f;} else {g; g; g;}` with three calls that differ in one argument is merged into one run with `mov edi, x; jne; mov edi, y`, the address of the first buffer before the jump;
  `s = a ? x : y;` before the three calls puts it behind (0xa7100).
- PROVEN: `if (a && b) S; else if (!a) S;` with the same S written twice against `if ((a && b) || !a) S;`: `mov ecx, eax; add esp, 4` or the other way round in S (0xa7290).
- PROVEN: `unsigned short code = *(unsigned short *)p; f(code)` against the expression in the call changes registers of the whole function (0xa4a90, 0xaa070).
- PROVEN: `max(0, min(count, first - 4))` with the macros in place gives `add eax, -4`, through an inline function `sub eax, 4`; an id compared with `const unsigned int` constants gives `jb`/`ja` (0xa3090).
- PROVEN: `p = strtok(s, ","); while (p) { p = strtok(0, ","); n++; }` against the `for` form: place of the `inc` (0xabdc0).
- PROVEN: `double t = sys_get_time() - x; if (t > delay)` gives `fld delay; fxch; fcompp` (0xab7d0); `get_time() >= next` through the inline getter `fld; fld; fcompp` (0xa9bf0).
- PROVEN: `f(&vec3_t(0, 0, 0))` shares its frame slot with later temporaries, a named vector does not (0xa5060).
## Lane E3 (prism3d.exe 0xd000-0x19740: physics, memory manager, core_t, pml), PROVEN by an exact match unless marked

| seen in the original | source |
|---|---|
| `lea eax,[esi+1]; xor ecx,ecx; mov cl,[eax]; cmp cl,'\\'; je far; push ecx` against `mov cl,[esi+1]` | `if (*next != c) { main part; return s + 2; } return next;`: with `if (*next == c) return next;` first, the load is folded and the exit stands elsewhere (0x16140) |
| chain of `fld; fld; fcompp` and `fstp [tmp]` for minimum and maximum of a rectangle | the inline member `rect_t::unite(&b)`; the same macros written in place copy with integer registers (0x19130) |
| three vectors with ascending slots in the order of their use | `vec3_t v[3]` instead of `x, y, z` (0x193a0) |
| `xor eax,eax; mov [a],eax; mov [a+4],eax` separate from the zero of the following strcpy | a loop `for (i = 0; i < 2; i++) a[i] = 0;` (or memset), not two assignments (0x192c0) |
| `lea esi,[ecx-1]; mov [a+eax*4],esi`, then esi used as index | `int depth = a[i] - 1; a[i] = depth;` inside the block, not `--a[i]` read again (0x15a00) |
| found path at the end of the function, reuse of the item after the test of the hash | `if (!n) { ...; return x; } return r->item;` (0x15c40) |
| CRC over char with `movsx; shl 8; xor` in full registers | `unsigned int crc` although the function returns `unsigned short` (0x15d80) |
| one more dword on the stack in `a = min(a, p->b)` after `p->b -= x` | `float b = p->b; a = min(a, b);` (0x15ee0) |
| `sbb; neg; mov [slot]` inside a condition | `(best < 0 ? true : a < b)` (0x14a20) |
| `rep movsd` for closing a gap in a table | `for (; i < n; i++) a[i] = a[i + 1];` (0x14a20) |
| the shared tail of calls stands in the later block | the earlier branch ends in `continue` (0x14a20) |
| `jae`/`jbe` with the constant as first operand | `max(CONST, x)`, `min(CONST, x)` with the constant first (0x15610) |
| `fild; fild; fchs; faddp` | `(float)` of an `unsigned __int64` (0x11d90) |
| vector copied with reused registers, against a copy through a pointer | `v = *p;` against `vec3_t v = *p;` (0xff80) |
| a function is expanded at late calls but called at an earlier one with plenty of budget | the earlier call stands inside a small inline wrapper (`draw_char`), whose sites only get `remaining / n` (0x17e20) |
| missing size S of a caller (`tools/inl.py`: a helper is called too early) | some uses of a small helper are written out in place; compute S from the last site that is still expanded and the first that is called (0x17e20) |
| `mov edi,[list]; test edi,edi` before a loop, against `mov eax,[list]; test eax,eax; mov edi,eax` | the list is a non-static global; a `static` one goes through a temporary (0x17e20, counterpart of 0x1f480) |
| rectangles of different blocks in the same stack slots | one `rect_t r, uv;` for the whole function, assigned in each block (0x17e20) |
| `movzx esi,[esi+40]; push esi` for an unsigned short argument | a local `unsigned short hash = f->hash;`; the member as argument gives `xor ecx,ecx; mov cx` (STRONG, 0x16fe0) |

- PROVEN: a function that differs in one pair of scheduled instructions can become equal through an earlier function of the same file, even if that one is itself not exact yet (0xf1b0 needs 0xeb00, 0xeb00 needs 0xda40, 0x12480 needed the file complete). Test near misses in the full draft of the unit before trying variants.

## Lane G21 (debris, explosions, crates, barrels)

- PROVEN: `strcpy(name, classname)` in a constructor is the byte loop `mov dl, [p]; inc p; mov [q], dl`; a hand written copy loop differs, also in how `type_user |= x` around the vtable store is scheduled (0x623f0, 0x66660).
- PROVEN: `const vec3_t &position = mass.r_position; points[n] += position;` gives the shape of the direction line of `edit_draw`; `+= mass.r_position` loads the point first in x (0x653e0).
- PROVEN: the `static` default of an evalue record stands directly before its record; grouped in front of all records the data differs (actor_debris, actor_explo).
- PROVEN: `if (a <= 0.0f) return; if (b <= 0.0f) return;` gives `test ah, 0x41; jnp`; `if (a > 0.0f && b > 0.0f)` does not (0x66d90).
- PROVEN: a statement behind a `switch` is copied into one case by the compiler; written inside the cases, the default path jumps wrong (0x66b20).
- STRONG: an inline helper returning `float f = (float)(rand() % 101 * 0.01); return f;` plus parentheses around `(rand() % 60 + 40.0f)` in `v *= ..` decides where `mov ecx, this` of a later call lands (0x63fd0, 0x642b0).
- PROVEN: which inline functions stay calls (`vec3_t::rotate_yaw_rad`, `operator*=`) depends on the other inline sites: `top = get_world_pos() + v;` and `vec3_t top = ...` spend different amounts (0x66e50).
- PROVEN: `material_idx2name` takes `unsigned short` (prism3d export); passing an `int` member gives `xor ecx, ecx; mov cx, [m]`, an explicit cast `movzx` (0x675e0).
- STRONG: a long `stricmp` chain whose bodies stand in reverse order with `je` is `if (stricmp(a)) { if (stricmp(b)) .. else b } else a`; an `else if (!stricmp())` chain gives `jne` and the bodies in order (0x65b20).

## Lane G24 (duke_base 0xac240-0xb8f70)
- PROVEN: two points or tangents that belong together are an array (`vec3_t ends[2]`): one 24-byte slot in ascending order, and the array constructor costs 49 of the inline budget, which decides whether a later `vec3_t::operator=` stays a call (0xb07c0, 0xb06c0, 0xb69d0, 0xb87e0).
- PROVEN: `smooth_curve(..., &points[i], &dir)` in a loop gives `inc i; add p, 12`; `p` in the arguments and `p++; i++;` behind the call gives `add p, 12; inc i` (0xb8c20); `p++` in the arguments with `for (i = 0, p = points; ..)` is a third form (0xb0a80).
- PROVEN: `x = c == 1 ? p : p == 0 ? n - 1 : p - 1` keeps the value in eax until one store at the end; `if` statements that change a variable store it in each branch (0xb7c90).
- PROVEN: `a + b > c` against `(a + b) > c` changed the order of base and index (`[ecx+edx]`, `[edx+ecx]`) of two loads elsewhere in the function (0xb4140). If only that differs, add or remove redundant parentheses (tools/search.py does it); 0xb2670 is a second case.
- PROVEN: `f(sid, 2, name)` with a `dstring_t` passed through `...` pushes the text pointer that the test before has loaded; `name.get_text()` loads it again (0xb3d40, 0xb4140).
- PROVEN: `while (c) { .. i++; continue; .. i++; }` and `for (; c; i++)` differ at the end of the loop: `inc eax` against `inc edx; mov eax, edx` (0xb4140).
- PROVEN: the switch cases or `if` arms stand in the source in the order of their bodies in the code, also when that order looks odd (`case 9, 7, 3` in 0xb1ac0; `default, 2, 0` in 0xb16f0).
- PROVEN: `if (c) f(1); else f(0);` pushes the common arguments before the jump and gives `push 1; jmp; push 0`; `f(c ? 1 : 0)` does not (0xacef0, 0xad290).
- PROVEN: `90.0f - x` computes in place, a float variable with `if` stores it; `(float)server->loc_time` and `get_time()` place the `fld` differently among byte stores (0xb3ff0, 0xb66e0).
- PROVEN: `net_send_u8(1, true)` keeps the byte at the low end of a 4-byte slot; a local `unsigned char` sits at its high end (0xb5f70).
- PROVEN: `if (p) { ..; return a; } return 0.0f;` puts the `fld 0` block at the end, `if (!p) return 0.0f;` at the start (0xb86b0).
- PROVEN: a computation with two squares: `to2 - from2` written twice instead of a variable `diff` leaves the two speeds in memory (0xb8700).
- PROVEN: a loop inside a loop may use the same counter in the original, which is then a real bug of the game (0xb5f70: the scripts of the monster end the outer loop early or repeat it).
## Lane FIX (texts from the spelling search turned into natural source; all PROVEN by a strict match)

| Difference | Cause in the source |
|---|---|
| a temporary "copy" of `server->loc_time` / `loc_tdelta` wanted by the search | the inline getter: `float delta = get_tdelta();`, `get_time() >= respawn_at` (0x22000, 0x5de60, 0x7ca70, 0x19640, 0xbb6d0, 0xd1f10, 0xf2ec0); `particle_system_t::get_tdelta()` likewise (0xc7db0) |
| a reference copy of `mass.r_position` before `+=` in `edit_draw` | `const vec3_t &pos = mass.r_position;` used for both points (0x611c0, 0x70600, 0x72bc0) |
| the loop of the statistics of a font keeps `rect.b` as base | inline helpers that return `float` (`rect_width(font->glyphs[k].rect)`), loaders 0x17b0 |
| `y = a * b - start` loads two addends of a later case in the other order | `y = a * b; y -= start;` in every case of the switch (0xcdcc0) |
| `jne` around the whole body with the single store `next_anim = 1` at the end | `if (anim != 0) { ... } else next_anim = 1;`; `if (anim == 0 \|\| state == 1)` merges the two equal stores (0x2e7a0) |
| four corner vectors in other frame slots, the temporaries in front of them | `vec3_t corner[4];` after `vec3_t rot;` in place of four vectors (0xe8540); two pairs `vec3_t line[2]; vec3_t ground[2];` at function scope (0x90f20), `vec3_t axis[2];` for the two edges of a quad (0x8c090) |
| a value goes through two stack stores before the member | an inline function that keeps its result in a local, and a local at the caller (0x4c3f0) |

## Lane G20 (projectiles 0x46610-0x4f2a0), PROVEN by an exact match

| Difference | Cause in the source |
|---|---|
| a float temporary added to a vector the wrong way round after `(float)get_time() + c` | cast the inline getter, not the member (`(float)get_time() + 5.0f`, 0x4c930) |
| `explode_time = now` copies eight bytes through x87 | `explode_time = get_time();` (`fld qword`); `= server->loc_time` copies through integer registers (pbomb) |
| `operator*=` called inside `normalize()` although the budget is large | more cheap inline sites after it: `position.set(p[0], p[1], p[2])` / `v.dp()[0] = 0.0f` three times instead of one `set` (0x4e260) |
| `vf_98` gets a vector built from three stores of one product | `vec3_t(1.0f, 1.0f, 1.0f) * (scale * 10.0f)` (0x4ef00) |
| clamp of an int to 0..3 with a store in each arm | `n = count < 0 ? 0 : (count < 3 ? count : 3);` (0x4f050) |
## Lane E7 (last functions of p3shared): which copies of a value exist decides the order of commutative operands

The order of the operands of float sums, products and `[base + index]` is not fixed by the operands alone: it changes with the variables and inline parameters of the whole function, also far away, and when the variable itself leaves no code.
So when only such an order differs, change the variables of the function, not the expression. Unused `int` locals change nothing; an extra pointer to a member, a node pointer, a shared loop counter do.

| Idiom | Effect | Level, tested at |
|---|---|---|
| a macro that counts with the `int i` of its function (`KDOP_RESET`), and the same `i` in the next loop | order of `p[0] + p[2]` 60 lines later; with an `int i` inside the macro it is reversed | PROVEN, p3shared 0x51c0; the other users accept both |
| `kdop_leaf_t *leaf = (kdop_leaf_t *)node; list = &leaf->list;` against one expression | same, first sum of the function | PROVEN, 0x79a0 |
| `r->c_stream[i]->hw = true; r_stream_t *s = r->c_stream[i]; dst = s->dst;` against no `s` | operand order of a dot product in the loop | PROVEN, 0x22ad0 |
| `node_t *n = list.append(); T *item = get_data(n);` and `vec3_t &center = item->center;` | registers of the outer loop, order of a sum | PROVEN, 0x6f10 |
| `c[0] = (lo[0] + hi[0]);` (parentheses) and `int *t = triangles[i];` | `[edx + eax]` against `[eax + edx]` in a later loop | PROVEN, 0x6300 |
| `if (a) { f(); q->set_change(..); } else { g(); q->set_change(..); }` with an inline method against one call behind the `if` | the copies are merged completely; `esi` and `edi` of the whole function are exchanged | PROVEN, 0x14850 |
| `for (i..) glyph[i].clear();` (inline method of the element) in the constructor of the owner, against a constructor of the element | pointer biased to the third member, `[eax - 8]` | PROVEN, p3shared 0x10030 |
| the same first statement in both branches (`T *own = find(name);`) against one in front of the `if` | the call is hoisted in front of the test either way; `push esi` and `mov ecx, ebx` of its arguments are exchanged | PROVEN, p3shared 0xbac0 |
| two small inline helpers expanded inside a third one, against two expanded in the function itself | `set()`, `vec3_dot()` and `mul()` stay calls: 458 bytes different became 47 | STRONG, p3shared 0x23a60 (near, 4 bytes) |
| `const float &t` as parameter of the inline helper against `float t` | the locals of the next helper take other parameter homes | STRONG, p3shared 0x23a60 (near) |
| one `vec3_t d, c;` for the whole function and another vector `v` in its block, against vectors declared in every loop | the slots of all vectors: 1703 bytes different became 52 | STRONG, p3shared 0x14c70 (near, 4 bytes) |
| `V_ASSERT` as first statement of an `else` block, or before the `return` behind a loop | the block is aligned to 16; elsewhere in the function it changes nothing | PROVEN, 0x6300, 0x22f40 |
## Lane RW2 (prism3d.exe: drafts written anew; each PROVEN by an exact match)

| Original shows | Source that gives it |
|---|---|
| store to a local array stands behind a load through a pointer that comes later in the source | the array is declared inside the loop (`for (...) { char name[256]; ...`); at function scope the compiler assumes that the pointer may reach the array (0x58c0) |
| a block for `r != 0` (`jge out; jmp next`) at the very end of the function, behind `ret` | an inline comparison that returns -1/0/1 (name, then length) and `if (r < 0 \|\| (r == 0 && order...)) pos++; else break;` in the loop; one comparison function for everything leaves the block in the loop (0x2f00) |
| registers of a whole caller differ, the expanded inline function is correct | the inline function has one exit: `if (...) r = -1; else { ... } return r;` against `return -1;` in the middle (0x5380, 0x5590) |
| pointer of a list walk in ebp, not ebx; the length in ebx | `for (p = list; *p; p++) if ((*p)->length != last \|\| memcmp(...))` with `(*p)->length` written out each time; a local copy of the length exchanges the registers (0x4720) |
| `eax = at; eax -= [pos]; eax += [window]` against window loaded first | a condition further up in a `bool whole = ...; if (whole)`: the number of temporaries decides the order of a later sum (0x5380) |
| `mov edx, [parameter]` at the head of a loop, before a switch, and one shared block behind the switch | the block is written (inline function) in each case; `goto` to one copy or a flag gives other registers (0x7290) |
| no alignment between runs of member stores | inline functions, not `do { } while (0)` macros, for these stores (0x7290; the macro was right in 0x1dac0) |
| loop not rotated: test at the top, `jmp` back; a flag set in the loop stays in memory | `while (1) { p = f(); if (!p) { if (plain) break; ... return; } ... }`; `for (;;)` with the same body is rotated and the flag disappears (0x1c370) |
| frame 4 bytes larger, two byte variables in different dwords | the slots are ordered before equal tails are merged: the repeated text (`out = buf; left = size; goto restart;`) stood three times in the source (0x1c370) |
| two different error exits in the order of the source, the first one shared | `goto fail` in all places, `return text; fail: ...; return out;` behind the loop (0x1c370) |
## Lane RW3 (player functions rewritten from the control flow)

- PROVEN (0x80130, 0x81d20): `vec3_t dir; dir[2] = dir[1] = dir[0] = 0.0f;` against `vec3_t dir(0.0f, 0.0f, 0.0f);`: the same stores x, y, z at the start, but 74 more of the inline budget (free `[]` sites, larger S). A vector
  operator or `length_squared()` near the END of the function that is a call in ours and expanded in the original can have its cause in the first line. `set(...)` does not help, `dir[0] = dir[1] = dir[2] = 0.0f` stores backwards.
- PROVEN (0x6e900): a common tail that stands behind the FIRST of two branches in the original (the second one jumps back into it) comes from a flag set in the third branch (`bool unlocked = false; if (a) {A} else if (b) {B} else unlocked = true; if (unlocked) {...} else {tail}`). The compiler removes the flag; copies, `goto` and early returns put the tail elsewhere.
- PROVEN (0x7f090): the same in a search loop: `if (hit) { merge = true; break; }` and the action behind the loop (`if (merge)`), while the other way out acts in the loop; the block order tells which exit had a flag.
- PROVEN (0x796e0): a value kept in a dead parameter home although a register is free: the original read the member again in the source (`limit < ammo[sub] + amount ? limit : ammo[sub] + amount`) beside the saved copy `previous`.
- PROVEN (0x855d0): several `p->f(vec3_t(0.0f, y, 0.0f))` temporaries share the slot of a dead local; one reused local (`move.set(...)`) forces other slots. A vector passed by address and declared at the top of the function gets a slot of its own.
- PROVEN (0x855d0): `flat_length(flat(x, z))` (inline returning a vec2_t by value) keeps both squares as copies (`fld st(0); fmul st(1); fld st(2); fmul st(3)`); `flat_length(vec2_t(x, z))` consumes one of them.
- PROVEN (0x855d0): one call in each branch (`f(vec3_t(0, a, 0))` / `f(vec3_t(0, b, 0))`) is merged with `push` behind `mov ecx, esi` and the zeros stored z, x; a common variable and one call give `push; mov ecx` and x, z.
- PROVEN (0x86120): `net_send_vector(p, v, true)` (inline with a reference) in place of `p->net_send(&v, sizeof(v), true)`: ten more inline sites, so the nested `vec3_dot` in `normalize()` becomes a call.
- PROVEN (0x86120): a local flag of a block that is passed by address shares the stack slot of the function-wide flag of the same meaning; when the function-wide flag itself is passed by address, the byte temporaries of the function move to other slots.
- PROVEN (0x86120, 0x86d00): unit flag `-YX` (default of VC6 projects, needed in the plugins too). Without it four bytes (one lea/push pair) of 0x86120 differ as soon as a function that calls `vec3_dot` stands in front. All 341 units of duke_base stay strict with it (tested), so it was probably the setting of the whole project.
- PROVEN (0x81d20): `f(a * b * g(), get_tdelta())` with the inline double getter evaluates the delta before `g()` and keeps it as a double temporary; that double is what gives the function an ebp frame aligned to 8. `server->loc_tdelta` is read after `g()` and the frame stays normal.
- PROVEN (0x81d20): `float limit = f(); if (v.length() >= limit)` keeps both on the FPU (`fcomp st(1)`); with the call inside the condition the length is stored first.
- PROVEN (0x80130): a 36-byte slot behind the 12-byte slots although only two vectors are used: `vec3_t line[3]`.
- PROVEN (p3shared 0x13400): `jpeg_comp_t *c = comp + i;` at the top of the loop body against `comp[i].` in every expression: the product `h * v * mcu_count` in the condition of the inner loop gets its factors in another order and other registers (108 bytes). The order of the factors in the source had no effect in either form.
- PROVEN (p3shared 0x13ab0): one index variable for two arrays (`int m = y * 16 + x + 8; b = cb[m]; r = cr[m];`) gives one running index and a counter that goes down; the expression written out for both arrays keeps x and y * 16 in two registers (726 bytes).
- PROVEN (p3shared 0x13ab0): the order in which the loop body first uses the arrays is the order of the pointer increments at its end: the output index computed first gives `add ecx, 3` in front of `add eax, 4`.
- PROVEN (p3shared 0x128d0): `int count = 0;` declared in both branches of an `if` against one in front of the `if` changes all registers of the function and the size (190 against 197 bytes).
- STRONG (p3shared 0x139e0): `if (y == 15) p[k] = p[k - 16]; else p[k] = (p[(y - 1) * 16 + x] + p[(y + 1) * 16 + x]) >> 1;`: the first branch with k, the second with the index written out; `k - 16` in both exchanges y and k.
- STRONG (p3shared 0x12fa0): a variable whose address is passed on is stored again after every change, also after the last one. No store after the last `offset + 1` means a new variable or `bit > 0 ? offset + 1 : offset`.
- PROVEN (p3shared 0x1c580): advancing the parameter itself (`data = (unsigned char *)data + n;`) gives `mov edi, [data]; add edi, eax`; a local copy `p = (unsigned char *)data + n` gives `lea edi, [eax + ecx]` and other registers in the whole function.
- PROVEN (p3shared 0x1c580): `*(short *)d = *(const short *)c; d[2] = c[2];` gives `mov si, [eax]; mov [ecx], si; mov al, [eax + 2]`; a struct assignment or memcpy of 3 bytes copies the destination pointer to another register first.
- PROVEN (p3shared 0x1c580): `*d = c ? table[*s] : 255;` has one shared store and movsx through eax; if/else does not.
- PROVEN (p3shared 0x1c7f0): a loop counter of its own in every `case` block instead of one shared `i` decides stack slots and operand order.
- PROVEN (p3shared 0x1cb30): `end = height; rows = height - y;` against `rows = end - y`; `a = b = 3` stores b first.
- STRONG (p3shared 0x1c340): `length = get_long(p); left = size - (length + 12);` with a named variable against the expression (444 differing bytes against 20).
- PROVEN (loaders 0x1000): the match depended on the number of declarations in front of the function until `colors` was used again for the palette size (`colors = colors ? colors * 4 : 1024;`). A match that a new header line destroys is a sign of a wrong spelling.
- PROVEN (0x84c20): the ORDER of the functions in the file decides whether an element of a local table is folded: `swing_time[8]` after a member that takes the table was already compiled (its body is known, it only reads) becomes the constant; with that member BEHIND the function, as in the original, it is read from memory. Test a draft at its address position, not at the end of the file.
- PROVEN (0x84c20): one vector used in two consecutive blocks and passed to a called member the first time (`step.rotate_yaw()` as a call) keeps its zero components in memory; two vectors, or a first use that is fully inline, fold the zeros.
- PROVEN (0x84c20): `a - vec3_t(p->get_world_pos()[0], 0.0f, p->get_world_pos()[2])` gives `fld [eax]; fld [ebp+8]; fstp tmp; fsubr` (the values are copied first); `vec3_t(a[0] - pos()[0], a[1], a[2] - pos()[2])` subtracts from memory.
- STRONG (0x84c20; 0x96410 has the same mark): `fld st(0); fmul s; faddp st(2); fstp st(0)` in an inlined yaw rotation (a dead copy of x) is not `rotate_yaw` but a body that computes both results before the first store; `v.rotatem_yaw(v, a)` in p3/p3_rotatem.h does it. The name is the one CodeView offers for such a method, not proven for these places. 25 bodies of `rotate_yaw_rad` were tested: none gives the copy and keeps the accepted users.
- PROVEN (0x6a6e0, 0x86d00): two more inline bodies in p3_math.h change ties elsewhere (two stack slots, one lea/push pair). Put a new inline body into a header of its own if the check reports LOST.

## Lane G18 (class_12b838, the common monster class; each PROVEN by a strict function unless marked)

| Machine code | Source | Where |
|---|---|---|
| order of `fld`/`fmul` around integer moves in `v *= a * b` | redundant parentheses around the argument: `v *= (scale * 50.0f);`, `from[1] += (size[1] * 0.5f);` | 0x309b0, 0x30c50, 0x31040, 0x311c0, 0x35120 |
| components loaded as `[esi+off]`, or through `lea` and `[eax]`, `[eax+4]`, `[eax+8]` | `vec3_t a; a = m;` (assignment), or `vec3_t a = m;` (copy constructor) | 0x30c50, 0x30f00, 0x314b0 |
| the constant 1 instead of 0 is kept in a register through a whole function, `or [mem], imm` instead of load/or/store | a call at the end of both branches is written once behind the `if`/`else`; writing it in each branch changes the use counts | 0x34120 |
| `jne` or `je` at a two-way test whose arms are equal calls | `if (x == 5) a = f(); else a = f();` against a `switch` with one case and `default` | 0x33730 |
| which copy of equal `case` bodies survives, `jne`/`je` in front of it | order of the cases, also inside nested switches: write `default` first in all of them, the group of plain cases first in the outer switch; vary the order before anything else | 0x33730 |
| `default` body first, then the cases backwards after a `dec` chain | `default:` written last behind `case 3`, `case 4` | 0x2f560 |
| `lea esp, [esp]` behind a loop inside a branch | a disabled `V_ASSERT` behind the loop | 0x35930 |
| `mov dl, bl; and dl, 1; dec dl; neg dl; sbb` | `((unsigned char)i & 1) == 1 ? -1 : 1`; with int the 32-bit register is used | 0x35450 |
| constants 0.5 and 125 multiplied separately, not folded to 62.5 | the integer factor stands between them: `125.0f * side * ((i + 1.0f) * 0.5f)` | 0x35450 |
| four `fld` first, then `fsubp st(2)`; the square goes to a parameter slot | two `vec2_t` built from x and z, then `a[0] -= b[0]; float d = a[0] * a[0]; a[1] -= b[1]; d += a[1] * a[1];` | 0x35ba0 |
| `fld [m]; .. push ecx; fstp [esp]` for a float argument | the member is copied to a local before another member is read | 0x35120 |
| load, `fsubr [m]`, `fstp [m]` | `float time = server->loc_tdelta; m -= time;`; `m -= server->loc_tdelta` loads m first | 0x34120 |
| the index is stored, then used for the address | `path_index += step` in one branch, `path_index = n` in the other, `path_point[path_index]` behind both | 0x35e40 |
| state number of the member destructor stays in the destructor of the owner | the member destructor holds only a disabled check, `~monst_sounds_t() { LIST_CHECK(); }`; an empty body or one out of line gives other states | 0x2bd80, 0x2c0f0 |
| byte at the bottom of a four-byte slot for `net_send(&n, 1, true)` | parameter of an inlined helper `send_byte(unsigned char n)` | 0x2d420, 0x2f3f0 |
| stack space without any use | a local struct or array whose address is not taken: its dead stores vanish, its size stays | 0x2cef0 |
| `mov eax, 1` / `xor eax, eax` against `mov al, 1` | `return a && b && c;` against `if (a \|\| b) return true; return false;` | 0x30860, 0x308c0 |
| z, y, x against x, y, z | `a.dist_squared(b)` against `(a - b).length_squared()` | 0x301f0, 0x30310, 0x314b0 |
| `jnp` against `jne` after `fcomp` | `!(x <= 0.0f)` against `x > 0.0f` | 0x2f560, 0x314b0, 0x32e30 |
| `cmp [m], 0x7f7d87d7` | `m != 3.37e38f` is compared as an integer | 0x32800 |
| `fld st(0); fadd [x]` | `float now = server->loc_time; x = now + x;` | 0x32800 |
| a member moves through the FPU instead of an integer register | an inline getter that returns float | 0x31be0 |
| four bytes less of frame | `double age` declared in each branch, not once for the function | 0x31be0, 0x321f0 |
| the same vector code twice, the second time with calls | the inline budget is used up; the text is the same | 0x2f560 |

## Player states and object base classes (lane G22, duke_base 0x87330-0x8eba0)

| Seen in the original | Source | Evidence |
|---|---|---|
| 24-byte slots, points used in twos | two points used together are `vec3_t line[2]`; two results are `float t[2]` (keeps the second ratio from being computed late) | PROVEN, 0x88cf0, 0x89510 |
| two distances share the differences but not the squares and `sqrt` | `(a - b).length()` written twice; `a.dist(b)` twice is shared completely | PROVEN, 0x89510 |
| `test ah, 1; je` against `test ah, 5; jp` | `if (x >= 0.0f) return false;` against `if (x < 0.0f) { ... }` | PROVEN, 0x89510 |
| vector copied from the returned pointer after the call | `velocity = f();` as a statement of its own, not an initialisation | PROVEN, 0x89510 |
| constant loaded with `fld [m]` as the first operand | `static const float reach = 0.25f;` at file level | PROVEN, 0x89390, 0x8a510 |
| the same bit tested twice | `input & BIT` spelled out again in the later condition, no local for it | PROVEN, 0x8a700 |
| operands of later float products exchanged, no other trace | `double now = (float)server->loc_time;` instead of `float now` | PROVEN, 0x8ac10, 0x8a700 |
| `xor ebx, ebx` at the top of the function | the counters are declared before the first statement | PROVEN, 0x8ac10 |
| dead store of a component missing | `v = a; v[1] = c;` | PROVEN, 0x8b4a0, 0x8a2b0, 0x8a390 |
| `neg; sbb; inc` | `x ? false : true` | PROVEN, 0x8a390 |
| a dword is spilled between two calls | `(float)f() - (float)g()` in one expression | PROVEN, 0x89160 |
| `fcomp [m]` with a local | the float is a named local that is compared | PROVEN, 0x89230 |
| sum of two vectors written straight to the target | `dim.addm(a, b)`; `dim = a + b` goes through a temporary | PROVEN, 0x8b660, 0x8b7d0 |
| loop that counts down with the test at the end | `int i = max - 1; do { ... } while (i--);` | PROVEN, 0x8b8b0 |
| float sum stored after every step | `d = x; d += y; d += z;` | PROVEN, 0x8bc30 |
| call shared by both arms | the call stands once after the `if` | PROVEN, 0x87330 |
| result byte kept in a register to the end | `bool result = false; ... return result;` | PROVEN, 0x87b70, 0x886a0 |
| height computed once, `fxch` between two stores of `to` | `to = from + vec3_t(0.0f, dy, 0.0f)`; `to.set(...)` computes it again | STRONG by component, 0x89a40 (near) |
| `fmul c; fadd r; fadd k` | `float extra = c * r; float reach = extra + r + k;`; in one expression it is factored to `(c + 1) * r` | STRONG by component, 0x89a40 (near) |
| `fmul st(1); ... fstp st(0)` | `double diagonal = sqrt(..)`; a float gives `fmulp` | STRONG by component, 0x89a40 (near) |
| `const float *o = origin.dp(); const float *p = v.dp(); f((o[0] + p[0]) * s)` against `f((origin[0] + v[0]) * s)` | through the two pointers the x87 loads the operands in source order; with the accessors it loads `v` first and no reordering of the sum helps (PROVEN) | p3shared 0x24b60, 0x24d10 |
| `node = table[h];` again after `head = table[h]; if (!head) return;`, against `node = head;` | the load of `node->ptr` stands after `mov edi, ecx` instead of before it (PROVEN) | p3shared 0x251f0, 0x24d10 |
| `for (i = 0; i < 3 && !changed; i++) changed = (a[i] != b[i]) \| (c[i] != d[i]);` | `!changed` is tested at the top, `i < 3` at the bottom, `setne` twice and `or` (STRONG, 11 bytes off) | p3shared 0x24eb0 |
| `for (j = 0; j < N; j++) table[j] = NULL;` against `memset(table, 0, sizeof(table))` | both give `rep stosd`; the loop sets `lea edi` before `mov ecx` (PROVEN) | p3shared 0x25640 |
| the largest of three components of a by-value `vec3_t` | `v_max(a, v_max(b, c))` keeps the second difference on the FPU (`fcom [mem]`), the `__max` macros store it (PROVEN) | p3shared 0x24b00 |
| `int top; for (top = n - 1; top; top--) ...; for (int i = top; i >= 0; i--)` against `int i; for (...); int top = i; for (; i >= 0; i--)` | which of `this` and `&member` gets `ebp` and which `ebx` (PROVEN) | p3shared 0x25cc0 |
| `vec3_t a; a = from;` against `vec3_t a = from;` | a different order of the member copies; the declare-then-assign form is what the original has (PROVEN) | p3shared 0x18870, 0x18970 |
| `f(vec3_dist(a, b))` against `float d = vec3_dist(a, b); f(d)` | `fstp [esp]` of the argument against `fld`/`push`/`fstp` (PROVEN) | p3shared 0x17f20 |
| a member declared with `throw()` | no unwind frame although the class has members with destructors (PROVEN) | p3shared 0x25600, 0x25770 |
| adding members or inline bodies to a class in a shared header | functions of other units can stop matching; a private header behind a `#ifndef` around the shared declaration keeps them (STRONG) | spatialhash_t, vptrlist_t::get_mm |
| an in-class inline member that is out of line in one caller and inlined in another | the caller spends its inline budget first: an added `static inline` condition helper made VC6 call it (STRONG) | p3shared 0x24eb0, 0x251f0 |

## Lane RW6 (p3shared leftovers)

- PROVEN (tmatcher 0x26950 0x269f0, object_e 0x17b90, sound_e 0x24370, vptrhash 0x27870, collision_history 0x9110, def_obj 0xadf0 0xae60, spatialhash 0x24a70; all 85 C++ units of p3shared are strict with it): p3shared was built with
  `-YX` too, and the check in the list destructors is a plain empty `do { } while (0)`. The compiler drops the unwind state of a member as soon as it has COMPILED the destructor and found it empty. Without `-YX` an inline body of a header is
  compiled right behind its first caller (first caller has a state, all later ones have none); with `-YX` the bodies of the precompiled headers come last, so all callers keep the state. The dead `if (0) abort()` that stood in `LIST_CHECK` before only imitated this.
  The original order proves it: 0x11f0-0x1240 (`init_mm`, `~vdatalist_t`, `init_mm`, `minsert`, `mappend`, in the order of the header) stand behind the functions of accel.cpp.
- PROVEN (duke_base 0xe08f0): the same rule inside one file: a destructor far behind other users of its member lists loses the states; at its address position (behind the constructor) it has them.
- STRONG (0x25550 0x25600 0x25770): spatialhash_t is a mixed case: only the first constructor has a state, and only for `objects`; all three are exact without any `throw()` when `~vptrlist_t` is compiled between 0x24a70 and 0x25550 and `~vdatalist_t` behind
  0x25550. A small test unit gave exactly this order when it USED an existing .pch that covers only a part of its headers; one compile per unit (which always creates the .pch) cannot do it.
| `lea r, [n*8]` for the size of an allocation, not `shl r, 3` | the count goes through an inline helper: `template<class T> inline T *alloc_array(int count) { return (T *)mem_sys_alloc(count * sizeof(T)); }` (game/alloc_array.h, name ours) (PROVEN) | duke_base 0x414e0; same trace in 0x49650, 0xc9220 |
| `if (!p) return;` against `if (p) { ... }` around the rest of the function | places the pops of the epilogue differently among the last stores (PROVEN) | duke_base 0x41760 |
| `vec3_t turn(((rand() % 21) - 10.0f), ...)` against the same without the inner parentheses | moves one `pop ebx`; 14 bytes, no other difference (PROVEN) | duke_base 0x41760 |
| `float time = (float)server->loc_time; spawn_time = time;` against the direct assignment | loads `ecx` for the next member call one instruction later (PROVEN) | duke_base 0x41210 |
| a count read again from memory after a pointer was stored | the pointer is a local at function scope whose address is taken; declared in the block VC6 keeps the count in a register (STRONG) | duke_base 0x3fe00 |
| a packed color computed twice from the same `c` | `int color = c; x = PACK_COLOR(c, c, c, 255); color = PACK_COLOR(color, color, color, 255);`, otherwise VC6 joins the two (STRONG) | duke_base 0x3f7d0 |

## Lane RW4 (larger functions with a wrong structure)

### The slot sort (PROVEN: 12 of 12 random frames predicted)

Frames of more than 128 bytes of locals: the slots stand first in the order size ascending, uses descending, first use; then they are sorted by `1000 * uses / size`, descending, with the quicksort of Kernighan and Ritchie, which is why equal keys land in a strange but computable order:

    sort(v, l, r): if (l >= r) return; swap(v[l], v[(l + r) / 2]); last = l;
        for (i = l + 1; i <= r; i++) if (key(v[i]) > key(v[l])) swap(v[++last], v[i]);
        swap(v[l], v[last]); sort(v, l, last - 1); sort(v, last + 1, r);

So if only slots differ, take the table of `tools/slots.py`, run this sort over changed counts, orders of first use or numbers of slots, and look which change gives the order of the original.

### Rules

| Original shows | Source | Evidence |
|---|---|---|
| other registers for a pointer to a function (`sprintf`) or a loop counter, although the calls agree | equal ends of two branches written out in both (`if (a) { f(1); g(); } else { f(2); g(); }`), not once behind the `if`: they are merged after the registers are given, so each copy counts as a use | PROVEN by component, 0x9fd20 (988 to 167 bytes; near); PROVEN, 0xf5c20 (`*p = ...` in both branches of an inline helper) |
| the slot of a counter used again for a value at the end | the counter itself is assigned and used twice (`x = 320 - w / 2; l = (float)x; r = (float)x + w`); used once, VC6 makes a temporary of it | PROVEN by component, 0x9fd20 (27 to 4 bytes) |
| frame larger, vectors passed by address do not share a slot with later ones | the function stands before the functions it calls in its file; behind them VC6 knows that they do not keep the pointer. Test a draft at its own address, not at the end of the file | PROVEN by component, 0xeed10 (120 bytes of frame) |
| the exit for a failed test stands at the far end | `if (f()) { ... return x; } return false;`, not `if (!f()) return false;` | PROVEN by component, 0xeed10 |
| a pointer to a row runs on through the inner loop | `sides[i][j]` written out everywhere, no `vec3_t *side = sides[i]` | PROVEN by component, 0xeed10 (instructions 0.69 to 0.97 with the row above) |
| `je exit; jmp top` at the end of a list loop | `if (node) { while (1) { ...; node = node->next; if (!node) break; } }` | PROVEN, 0xe38a0 |
| a member read again only inside a branch | a local copy that is assigned again in the branch: `t = smoke; if (t) { if (p > 0) { smoke->a = ...; t = smoke; } use(t) }` | PROVEN, 0x6da90 |
| `p->sprite` read again after a store to a vector | the vector is declared outside the loop, so `p` may point to it | PROVEN, 0xf7dd0 |
| zero kept in `ebx`, `this` in `ebp` | `if (a) life = 0; else if (b) life = 0;` instead of `if (a \|\| b) life = 0;` | PROVEN, 0xf7dd0 |
| `fld b; fsubr a` | `x = b; x = a - x;` | PROVEN, 0xf7dd0 |
| squares of a length added in the order y, z, x | the three lengths are named first, then used | PROVEN, 0xf5c20 |
| `test cx, cx; mov ax, cx` for a count of 16 bits | the word count and an `unsigned int` copy of it | PROVEN, 0xec950; `unsigned short i = 0;` before the count and `for (; i != n; i++)`: with `i = 0` in the `for` two loads of another expression change places |
| `p` keeps the register of the result of `alloca` | `pixels = p = (type *)alloca(n);` | STRONG, 0xf57c0 (near) |
| `if (a) { if (!b) x = y; else if (b->p < c) x = y; }` against `if (a && (!b \|\| b->p < c)) x = y;` | same tests and one store, but the load of `a` stays behind the FPU block of the statement before | PROVEN, p3shared 0x17d10 |
| an extra local for a value used once (`float other_yred = e ? .. : 0`) and an own vector instead of reusing `size` | operand order of a dot product 40 lines later (`fld plane; fmul dir`) | PROVEN, 0x18a30 |
| pointers declared first and assigned `dst`, `src`, `i`; reference to the matrix after them; `dst += 2;` before `src += 2;` | operand order of all four products in the loop and order of the first loads | PROVEN, 0x22a70; the operand order written in the products has no effect |
| a value copy `vec3_t pos; pos = get_world_pos();`, then `a.subm(from, pos)`, `float yred` declared behind it, `a[1] += yred` and `center = pos; center[1] -= yred` | the three components stay on the FPU, center is stored last; with `const vec3_t &pos` or `center` first they go through integer registers | STRONG, p3shared 0x18630 (536 of 540 bytes) |
| vec3_dist_squared used twice, first the subtraction inline and vec3_dot called, second the same | one shared `vec3_t d`, `vec3_length_squared(d)`; the inline budget decides between call and inline of vec3_dot | STRONG, 0x18630 |
| operand order ties (`p + c`) | also depend on the code in front of the function in the file: the same text at another place of the unit gives another order, so test at the final position | PROVEN, 0x18630 |

## Lane RW5 (duke_base drafts rewritten; each PROVEN by a strict function unless marked)

| Seen in the original | Source | Where |
|---|---|---|
| a copy `member = local` is not mixed with the code after it | the `vec3_t` locals are declared outside the `if`, in the case block, and filled with `from.set(..)`; declared inside the `if` the stores are scheduled differently (58 bytes) | 0x17910 |
| inlined yaw rotation with other operand order than `rotate_yaw` | `v.rotatem_yaw(v, angle)` of p3/p3_rotatem.h (12 bytes) | 0x43af0 |
| a constant 0 lives in a register although few uses are left | the statement stands in both branches of an `if`; the uses are counted before the tails are merged. Dead stores and unused zero locals do not count | 0x26120 |
| `mov ecx, reg` for a member call behind the `fstp` of the argument | the member is used through a local reference: `vec3_t &rotation = dust->mass.c_rotation;` | 0x66e50 |
| 12 unused bytes behind two vectors | an array with an unused element: `vec3_t line[3]`. Unused separate locals take no space | 0x7d4d0 |
| 1024 unused bytes behind four text buffers | one array `char lines[8][256]` of which four are used. The size is proven, the form of the array is STRONG | 0xa3670 |
| a member stays in `edx` for a later call while the index is computed in a copy (`mov ebp, edx; imul ebp, ..`) | `const int &difficulty = games[i].difficulty;` used for the index and for the call. With `int difficulty` 3 bytes shorter, without a local the member is read twice | 0xa3670 |
| two variables set to the same value in both arms | `if (c) a = b = n - 1; else a = b = 0;`, not `b = a = c ? n - 1 : 0` | 0xbfe20 |
| 0x10bb60, 0x10c810, 0x10cdb0, 0x10ce10 | they stand in one original source file (STRONG: adjacent addresses, 0x10cdb0 is used only by 0x10c810) | decal code |
| the constant -1 kept in `ecx` for a comparison and later stores | SOLVED: macros in `do { .. } while (0)`, see "Lane T3" | 0x10f640 |

## Lane TIES: why two equal forms differ by one place (C2.DLL 13.00.9044 read and traced with a debugger)

Addresses are those of C2.DLL. PROVEN means read in the code and seen in traces; "strict" means that a function matches because of it.

### An instruction one place earlier or later: the scheduler (`0x10714976`, `0x1070eebd`, `0x10714f6a`, `0x1071586c`), PROVEN

- It works in regions of **at most 81 tuples**; a region also ends at a branch or a label. Nothing moves across the end of a region.
  In long straight code the place of the cut depends on the number of tuples in front of it.
- Tuples without code count too: a `(float)` conversion that emits nothing (`0x263`), a whole `__asm` block (`0x295`, always one,
  however it is split into lines or blocks: NEGATIVE as a remedy), a goto label (`0x2bd`). Such a tuple also uses an integer slot of its cycle.
- Priority = `1<<23` if the instruction sets the flags for the next one, `+ depth*1024 + successors*1024 + 1<<15` for a read of memory.
  Highest first; equal priority: source order. Depth is the latency to the end of the region.
- So "one instruction too early or too late, all else equal" = one hidden conversion too many or too few, often far in front.

| Source | Effect | Where |
|---|---|---|
| `float now = (float)get_time(); expire_time = now + 5.0f;` against `(float)get_time() + 5.0f` | one hidden conversion more, the cut is one tuple earlier | strict 0x3bda0, 0x3d070 |
| `(float)rand() * (float)(max - min) + min`, both factors with a cast, against no cast or one | two hidden conversions more | strict 0x106900 |
| `quad->set_uv(i, u, v)` through a pointer against `heat.uv[i][0] = u` | a store through a pointer may alias the other floats: it is chained and does not pass later loads. Direct array members are not chained | strict 0x47bc0 |

### Order of `x*x + y*y + z*z`, of `a + b`, and of base and index in an address, PROVEN (`0x1071f5e8`, `0x1071f7f0`, `0x10725527`, `0x10724175`)

The operands of a commutative operation are sorted by a key, highest first. The order written in the source does not matter by itself.
High half: cost of the operand. Low 16 bits: a hash, which decides between operands of equal cost:

| Operand | Low 16 bits |
|---|---|
| variable or member of a local with symbol number n | `32*n` |
| compiler temporary n | `64*n` |
| value loaded through temporary pointer n | `(n mod 4)*0x4000 + 7` (seen without an offset) |
| product of a (higher key) and b | `key(a) + 2*key(b) + 0x29`; a square of member n: `96*n + 0x29` |

- Symbol numbers (`0x10701701`, `0x1071c6fb`) are counted **per function**: declarations and functions in front of it do not matter.
  Records come in slabs of 32, separate for temporaries and for variables with members. The number of a deleted symbol is used again first.
- x, y, z of a local vector get their numbers in the order of their **first use**, so normally the sum starts with the member used last (z, y, x).
- The order turns when (1) the hash passes 65536: squares at n = 683, 1366; (2) the slab 0-31 of variables is full and the next member gets
  the number of a new slab. Example 0x2330: z = #30 gives z, y, x; z = #672 gives the same; z = #704 gives y, x, z as in the original.
- Every local variable anywhere in the function adds one number (`new T[n]` also one). The value of a local that is never used adds none.
- For an address `[ptr + idx]` the number of the pointer temporary modulo 4 counts. It is counted from the start of a slab, so most
  spellings elsewhere do not change it: 135 for 0x94c50, 129 for 0x49650, 143 for 0xfd4e0 without effect.
- Scope: this is the order in the expression tree. Register pressure can still exchange `fld`/`fmul` later.
- No match rests on this second part yet. It tells which condition is missing; the near files of the lane give it for each function.

## Lane TIES2: value numbers, and what a neutral spelling shifts (`tools/ties.py`)

`python -I tools/ties.py MODULE RVA FILE.cpp` tells for a draft which tie must turn and whether a cut of the scheduler is the cause; `--ties`, `--values`, `--nodes`, `--try` show the details.

- PROVEN (`0x107338f0`, called at `0x1073e27e`): the "pointer temporaries" of lane TIES are **value numbers**. The first value numbering gives one number to every DISTINCT address, load, sum and product, in the
  order of first appearance in the function, from the start of a slab. So `n mod 4` in the key of `[p + i]` is the count of distinct expressions in front of it; a spelling that repeats an expression changes nothing.
- PROVEN: products `a * b` compare by `(key(a) + 2*key(b) + 0x29) mod 65536`: a sum of three products turns when a member gets a number of a later slab (`32*n` passes 65536 at n = 2048).
- PROVEN (0x36ad0): `sprite.color = (int)brightness; sprite.color = PACK_COLOR(sprite.color, ..)` reads the member again: the last `or` has the member first (`or eax, ecx`). With a local `int c` it is `or ecx, eax`.
- PROVEN (0x75b50): `pos = vertices[j];` (assignment) against `vec3_t pos(v[0], v[1], v[2])`, together with `(float)alpha / 255.0f`: order of the z sum three lines later.
- PROVEN (0xe7870): `sum.set(0, 0, 0)` and `sum.add(normal)` against three member assignments and `sum += normal`: order of a dot product.

Measured on 69 accepted functions of duke_base, 6787 single edits (names of the edits: tools/search.py). "same" = share that leaves the code unchanged; "ties" = share of those that change a key of a tie.
Then the usual shift: values (first value numbering), hidden (conversions without code in the scheduler), temps, variables with members.

| edit | same | ties | values | hidden | temps | variables |
|---|---|---|---|---|---|---|
| an expression gets a local with initialiser (`temp1`) | 71 % | 58 % | 0, +1, +3 | 0; +1 in 11 % (float) | 0, +4, +1 | +1 |
| two uses share a local (`temp`) | 65 % | 60 % | +1 | 0 | 0, -1 | +1 |
| reference or pointer to a member or element (`ref`) | 91 % | 89 % | 0, +4, -9, +1 | 0 | 0, -2, -1 | +1 |
| `(a + b)`: parentheses around a float sum or product (`paren`) | 90 % | 21 % | +1, 0 | +1 in 58 % | +1 | 0 |
| cast, double constant, `(float)` (`cast`) | 64 % | 18 % | 0, -1, +1 | 0, +1, -1 | 0, -1, +1 | 0 |
| `a + b` against `b + a` (`swap`) | 56 % | 21 % | 0, +1, -1 | 0, +1 | 0, +1 | 0 |
| `a += b` against `a = a + b` (`compound`) | 56 % | 30 % | 0, -3 | 0 | 0, +2 | 0 |
| `v.set()`, `v = vec3_t()`, operators against components (`vector`) | 29 % | 38 % | 0, +3, -1 | 0 | many | 0, +1 |
| constructor against declaration and assignment (`ctor`) | 90 % | 31 % | 0, +3 | 0 | 0, +1, +4 | 0, +1 |
| `v[0]` against `v.dp()[0]` or a pointer (`accessor`) | 50 % | 26 % | 0 | 0 | +1 | 0 |
| get_time() and similar in a local (`clock`) | all | 55 % | +1 | +1 | 0 | +1 |
| inline getter against the member (`getter`) | all | 36 % | +1, +2 | +1 | 0 | 0 |
| bool result kept in a local (`flag`) | all | 87 % | +3, +2 | 0 | +2 | +1 |
| `for` against `while`, counter forms (`loop`) | 85 % | 12 % | 0 | 0 | 0, +1 | 0 |
| literal `5` against `5.0f` (`literal`) | 56 % | 1 % | 0 | 0 | 0 | 0 |
| declaration split from assignment (`split`), moved inwards (`sink`) or outwards (`hoist`) | 83-94 % | 1-14 % | 0 | 0 | 0 | 0 |
| `if (x)` against `if (x != 0)`, `!x` (`test`), `nest`, `elseif`, `cases`, `address`, `order` of declarations | 71-100 % | 0 % | 0 | 0 | 0 | 0 |

So only a new local, a reference, a float parenthesis or cast, an accessor and vector helpers move a tie; the forms of conditions, the place of a declaration and the names of loops never do. Do not search with them.

Parentheses and stores in the scheduler (all PROVEN by a STRICT match of the function named):

- Parentheses around a float product (`(a * b)` inside a sum or as an argument) add one hidden conversion to the tuple list. It costs no byte, but it takes a place in the region (at most 81 tuples; the next tuple opens a new region) and a half cycle in the schedule. If two neighbouring instructions only change places, try them FIRST: 0x84790 (`(dimensions[1] * 0.5f)` as an argument of `set`), 0x93010 (`factor = (air_factor * 0.01f)`), 0xb8470 and 0x81610 (every square of a distance).
- 0xb8470 has two forms of a distance next to each other: `vec3_t::dist()` and one with every square in parentheses; 0x81610 has the second twice, there with the sum in a variable: `game/point_dist.h`.
- A store through `v.dp()[i]` or `V3_COPY(v.dp(), w)` is not chained to earlier stores; `v[i] = ..` and `v = w` are. Every missing or extra chain changes the priority of the earlier stores by one successor: 0x72950, 0xba8c0.
- Fields written through a second typed pointer into the same record are chained to earlier stores through the first pointer: 0xedc10. `tools/ties.py --nodes` prints the successors: the count tells how many chains are missing.
- Two equal slots in the wrong order: three floats `x, y, z` in place of one `vec3_t` stand first in the list (size 4 before 12) and lie in the same three places: 0xbaf00.
- 12 bytes too much frame: `vec3_t line[3]` of which two are used (0x945c0); a third vector of its own that nothing uses would get no slot.

### Later finds of lane TIES2

- PROVEN (0x494d0): `float time = get_time(); spawn_time = time;` against `spawn_time = get_time();`: the named float puts the store one place later (after `xor ebx, ebx`). The neighbour actor_proj_gray_e::init has the same shape.
- PROVEN (0xc8400): two early returns (`if (!hit) return; ... if (!(int)normal.length_squared()) return;`) against nested `if`: the slots of a vector and of the temporary `v * -1.0f` change places, no instruction changes. Whether the tail is `else` or `return` makes no difference.
- PROVEN (0x3de60): base of a running pointer in a loop (0xc90 instead of 0xc8c): `psys_mesh_t *mesh = &meshes[i]; if (mesh->parts) { part = mesh->parts; while (part) ..`: named element and the test before the loop.
- STRONG (0x46a70, near): the text of a strict sibling class (0x43450) plus the differences gave the right size and structure at once. Look for the sibling before writing variants.
- PROVEN about our tools: a run with many copies of a function in one file (tools/search.py, ties.py) can report a wrong frame: 0xc8400 with `else` measured 273 bytes in the pack and is strict in its unit. If only slots differ, compile the candidates alone or in the unit.
- NEGATIVE: parentheses, casts and a named float on every expression, one and two at a time, each compiled alone, solve none of 0x49650, 0x94c50, 0x9fd20, 0xfd4e0, 0xb6b70, 0xd0270, 0x3a2f0, 0x3f7d0, 0x10ce10, 0x201d0, 0x20400, skmod 0x2f80, p3shared 0x1c340.

## Lane E4 (prism3d.exe find_contacts 0xf790, simulate 0x10290, find_slides 0xda40)

- PROVEN: a test both branches run into (`if (inside <= 0) continue;`) stands behind the `if/else`, not inside one branch; inside, the `else` block moves and the whole layout differs (0xf790).
- PROVEN: `eps > vec3_dot(a, b)` instead of `vec3_dot(a, b) < eps` exchanges the operand order of the expanded dot product (0xf790).
- STRONG: `if (a) x->touch(); else if (b) x->touch();` keeps two copies that are merged late: the load stands before the jump and `add ecx, imm` appears; `if (a || b) x->touch();` gives `lea` (0x10290).
- STRONG: `bool more = x > 0;` tested twice gives `setg; test al, al`; `ok &= cond;` with `ok` known to be true gives `and al, 1`. Where such a `bool` is initialised counts: at the top of the loop body, not before its first use, removed a zero register that was loaded too early (0x10290: 1032 -> 672 bytes).
- STRONG: `a.length() > b.length() * k` against `b.length() * k < a.length()` decides which side is on the stack first (`fcompp`) (0x10290).
- STRONG: a small function that is called although the budget is not used up sits one expansion level deeper (a loop in an inline helper, inside it another helper that calls it). `tools/inl.py` shows it.
- STRONG: measured on 0x10290, agrees with "Lane TIES" (symbol numbers): inserting n used scalar locals rotates the terms of `x*x + y*y + z*z` over local vectors; int, pointer, bool and float locals gave the same result for each n, a vec3_t counts about 2, `v = vec3_t(0, 0, 0)` one more than `v.set(0, 0, 0)`, `a = b - c` one more than `a.subm(b, c)`. So a wrong rotation points to a wrong number of locals. Test (diagnosis only, never in src/ or near/): `int p0 = 0, p1 = 1, ...;` at the top, then see at which n every place is right. In 0x10290 no n up to 96 makes all places right. NEGATIVE: in 0xda40, products over pointers, 1-33 such locals did not give the original order.
- STRONG: stack slots of equal rank (1000 * uses / size) change their order when two vectors share one variable; if all other slots agree, nothing is shared (0x10290).
- STRONG: the first copy of a large function in a test unit can compile differently from all later ones; compare candidates only from the second copy on, and measure the final text in the real unit.
## Lane PCH (automatic precompiled headers, order of deferred inline bodies)

- PROVEN (controlled experiments, CL 12.00.8804): `/YX` uses an existing .pch only if ALL its header lines (and the preprocessor lines between them) are the first ones of the unit; the rest is compiled normally and the file stays as it is.
  Otherwise the unit writes the file anew with all its own headers. It is never extended. The first line of code or `#pragma hdrstop` ends the header part; a unit that starts with a declaration writes an empty .pch, which fits every later unit.
- PROVEN: bodies of inline functions from headers in the .pch wait until the source has consumed as much inline code as stands in front of them in the headers, or until the end of the file. Bodies from headers outside the .pch are compiled behind their first caller.
  So the ORDER and AMOUNT of inline code in the headers decide where a body stands, and whether a caller sees that a destructor is empty (no unwind state).
- PROVEN (0x25550, 0x25600, 0x25770): exact without `throw()` in one ordinary compile when the list header stands in front of `p3_math.h` (p3/p3_list.h). No .pch of another unit is needed, against the note of lane RW6 above.
- PROVEN (duke_base 0xe4bd0): "no destructor in this unit" was only the position: at its place in game_process.cpp the function is exact, because `~vptrlist_t` was compiled before it. Test unwind states only at the final place in the file.
- PROVEN for our headers: `cd_multi_t::build_end` (0x84d0) is exact without LIST_NO_CHECK when cd_object, cd_box, cd_mesh and cd_multi are one unit; as a unit of its own it is not, in any state of the .pch. The four are one file now.
- NEGATIVE: no .pch that covers a part of the headers improves a function or an order in the units of duke_base with misplaced inline functions, except the place of one in decal_wrap_e.
- PROVEN (0x6a6e0): it needs no invented condition in the list check. The empty `do { } while (0)` fails only with one exact number of inline functions in the headers; with one to eight more it is exact. `vptrlist_t::get_mm` now stands in the header.
- An exported inline method of a class (`cd_object_t::box_report`, 0x3460) is emitted by the first object that includes the header: a tiny exported function between constructors of its class belongs into the class.

## Lane LINK2 (static objects, order of data)

| original | source | evidence |
|---|---|---|
| `mov [x], imm; ret` as a start-up function for a float | `static const float x = 1.0f / (float)n;` with `static const int n`; without the cast or with a literal there is no start-up code | PROVEN, 0xb7490 |
| `fld [a]; fstp [x]; ret` | `static const float x = (float)(a * 1.0);`; `a * 1.0f`, `a + 0.0f` and `a` give `mov`/`mov` | PROVEN, 0x744b0 |
| start-up code stores the constants of a `rect_t` or `vec3_t` | constructor defined inline and visible; otherwise it is called | PROVEN, 0x19c10 |
| variables in `.bss` in the order of the source, behind the hashed ones | every one has an initializer (`= 0`, `= { 0 }`, `= ""`) | PROVEN, input, skmod, script_proc |
| two interface pointers exchanged in `.bss` | same hash bucket: the header included first has the higher address | PROVEN, pmd_dll, loaders_dll |

## Lane R2 (duke_base: plasma projectile, mover_curve_e, light and mover near misses)

| Sign | Cause in the source | Evidence |
|---|---|---|
| a value is loaded again after a store to a member of `this` | the struct is reached through a pointer (`plasma_flash_t *flash = &core; flash->size += growth;`); direct member access keeps it on the FPU | PROVEN, 0x4dfe0, 0x4c630 |
| same group of members several times in a class | one flat struct used several times; flat (S 79) its vector constructor loops are inlined, nested they are called | PROVEN, 0x4c630 |
| `lea` of a table behind the `jle` that guards the loop | `if (count > 0) { char *s = names; while (s - names < count) .. }` | PROVEN, 0xea6d0 |
| a parameter is loaded at the function entry although its first use is late | references to its members declared at the top; the first one in the entry block decides, the number of uses does not | PROVEN, 0x4d0a0 |
| counter with float conversion kept in memory beside a register counter | a second counter `i` of the whole function beside `n`, both counted in the body | PROVEN, 0xfd810 |
| `nop`, `lea r,[r]` or `mov edi,edi` that aligns code which is no loop top | a switched-off `V_ASSERT` (`do { } while (0)`) stood there. The place is proven, the condition is not | PROVEN, 0xfd810; PROVEN, 0xf4130 (two places) |
| two scalars of the middle of a function in one home, first in the list of slots | one variable with two meanings: the reach of a light on both axes becomes the size of the patch (`cols = right - left`) | PROVEN, 0x1081a0 (all scalar slots right at once); PROVEN sibling `free_light_e::update` |
| inline budget too large by 100 to 200 with a clamp used four times | an integer clamp with two `if` has S 45 and is charged, the `?:` template `v_clamp` has S 36 and is free | PROVEN, 0x1081a0 |
| `fld`/`fstp` copy of a float where ours uses `mov` | a sum whose other operand is a known zero: `from = vec3_t(0, 0, 0); to = from + vec3_t(0, 0, r)` | STRONG by component, 0x89a40 |
| only operand orders left and `ties.py` says "temporaries more in the front end: a to b" | an assigned vector constructor instead of a declaration or `set` (`direction = vec3_t(0, 0, 1);`, `points[1] = vec3_t(4, 0, 0);`), together with `sqrtf` instead of `(float)sqrt` or `*=` and `+=` as two statements. Budget and slots stay | PROVEN, 0x1081a0 (18 to 0), 0xf4130 (581 to 6) |
| the same, one variable missing | a scalar local for a value that is tested twice (`int next = way_loop[k]; if (next >= 0 && next < n)`). Which local it was is not proven, any single one shifts alike | STRONG, 0xf4130 (6 to 0) |
| `ties.py`: "expression values more: 3, 7, 11 .." and no tie | the numbers of the expressions count modulo 4: try references to the struct and its vector used all through, with `d = p - s; d *= d;` instead of `(p - s) * (p - s)`. With direct member access and the form mixed between the axes other texts are equal too; the uniform one was taken | PROVEN for the numbering, STRONG for the text, 0x47680 |
| equal tails `call error; add esp; jmp done` stay apart although `goto done` lets ours merge them | the errors do not jump: the result is tested once behind the branches (`if (!index) goto done;`), the compiler threads the jumps after the merging | STRONG by component, gl 0x2610 (the place of the blocks is still open) |

- `evo.py` calls a choice "free" while the other choices hold. Going back to the plain spelling with several at once can leave the budget again (0x1081a0: any single one or getters kept is fine, getters and packing together cost 436 bytes). Take them back one by one.
- A spec for `evo.py` that has its own `#include` lines is compiled as a unit and must be named `.cpp`; `x[[a||b[0]]]` needs a blank in front of the closing `]]`.
## Lane R1 (game_track_e and neighbours)

- PROVEN (0xba240): two scalars computed one after the other and finished later are an array: `float wave[2]; wave[0] = sin(..); wave[1] = cos(..); wave[0] *= a; wave[1] *= a * 0.25f;` gives order and slot; 700 spellings with separate floats do not.
- PROVEN (0x98ef0): the pair of look vector and direction is `vec3_t dir[2]` (stack slots). Test arrays of vectors and of floats before any other spelling.
- PROVEN (0x94f30): `lea [p+i]` or `[i+p]`: `tools/ties.py` said "3 expression values more"; `vec3_sub(&dir, a, b); d = vec3_length_squared(dir);` in place of `vec3_dist_squared(a, b)` gives them. Count the values of a variant with `--values`, then add shifts modulo 4.
- PROVEN (0x94f30): two stack slots of variables with equal use counts: `found = best_segment; if (step) *step = best_step;` against the other order (last use line).
- PROVEN (0x988d0): `(float)((unsigned int)count - 1)` repeated in place, not kept in a float: with a local the compiler shares the reciprocal or turns the division into `fdivr`.
- PROVEN (0x96410): `float x = v[0], z = v[2]; float nx = x * c - z * s; float nz = z * c + x * s; v[0] = nx; v[2] = nz;` leaves the dead copy of x (`fld st(0); fmul; faddp st(2); fstp st(0)`); `rotate_yaw` and `rotatem_yaw` do not.
- PROVEN (0x966c0, component): an assignment written in both branches of an `if` loads the member pointer before the branch; the equal tails are merged later.
- PROVEN (0x966c0, component): every copy of a float variable that lives on the FPU is one hidden conversion (tuple 0x263) and counts for the 81 tuples of a scheduler region.
- PROVEN (0x96a70): each named scalar local adds one symbol number; `last, start, end, current, done, distance` turn the order x, z, y of a `.dist()` inside a sum.
- PROVEN (0x9ad00): `static inline bool f() { if (!a) return true; return !(b & 2); }` gives `not dl; shr dl,1; and dl,1`; `return !a || !b;`, `?:` and bit fields do not.
- PROVEN (0x9e1f0): `for (int i = 0; i < 1; i++) cached[i] = false;` over a one-element array is stored after the other members of the constructor.
- STRONG (0xa2a90, near): `int k = n++; a[i][k] = v;` or an inline accessor keeps n a counter; `a[i][n++] = v;` turns it into a moving pointer.

## Lane P3 (rest of p3shared, loaders, dx8)

| original | source | evidence |
|---|---|---|
| header bytes `v & 0xff`, `v >> 8` stored in another order than two assignments give | inline function `put_word(p, v)`; the value then is a parameter copy | PROVEN, 0x26560 |
| pointer set right after an allocation, registers of two later locals exchanged | allocation and `image->surface = image + 1` in an inline function that returns the pointer | PROVEN, loaders 0x25e0 |
| registers of `offset` and `data` exchanged in a bit reader | `read_value(data, &offset, &bit, n)` and `read_code(..)` as inline functions, not written out | PROVEN, 0x12fa0 |
| an index with `shl 3` recomputed in the loop | `k = y << 3;` with `y * 8` it becomes a running pointer | PROVEN, 0x139e0 |
| a float store that does not pass others | `w` of a `vec4_t` stored through `operator[]`/`set`, not a member of its own | PROVEN, 0x249a0 |
| vector copied with `fld`/`fstp` | `a = tmp.divm(b, f);` (method that returns a reference); `operator/` by value copies through integers | PROVEN, 0x10560 |
| unwind states of functions behind an inline `~vptrlist_t` | place of `<math.h>` in front of the list header | PROVEN, 0x24a70, 0x25550 |
| same text, other registers | place in the unit: behind a function it calls (`compile_rs`) 36 bytes differ, in front of it 451 | STRONG, 0x206a0 (near) |
| members loaded again after an early return | the pointer is fetched a second time (`get_data(node)`) | STRONG, 0x25af0 (near) |
## Lane R3 (duke_base, drafts that were nearly right; each PROVEN by a strict function unless marked)

| Shape in the original | Source form | Evidence |
|---|---|---|
| `mov ecx, eax; push ecx` for one argument of a function with `...` | the string object itself (`dstring_t`, one pointer) is passed through `...`; `get_text()` pushes the register directly | 0xe3660 |
| `or eax, edx` against `or edx, eax` while a color is widened to four bytes | the calculation stands on the member itself: `s.color = c; s.color \|= ((((s.color << 8) \| s.color) << 8) \| s.color) << 8;`; a local gives the other order | 0x60f50 |
| ebx and edi exchanged between two pointers to the same memory | `colors = p = (T *)_alloca(..)` against `p = colors` in a statement of its own | 0x108700 |
| fstp and loads some places too early or too late in a long float sequence | hidden conversions are missing: `float half = (((float)width) * 0.5f); float left = (-half);`. `tools/ties.py` names the region and the number of tuples; the exact original spelling stays open | 0xaf0d0 |
| the constant 3 stays in ebx over two tests; slots of vectors shared between blocks | two separate `if (type == 3)` instead of `else if`; a vector at function scope that the later block uses again | 0x109b60 |
| a float member is read into the FPU before an int member, the sum goes through a stack slot (`fst [local]; mov ecx, [local]; mov [member], ecx`) | `float &timer = member; float time = timer + (float)delta; int state = other; timer = time;` then `switch (state)`: reference, named state, and the state read between the sum and its store. `member += delta` gives `fst [member]` | 0x105a00 |
| x of a dot product in the other order than y and z | `V3_SUB(look.dp(), look.dp(), camera.dp())` numbers only x early; `look -= camera` numbers all three late, `subm` all three early. Then the squares of an earlier `length()` can turn, because their numbers pass 682 (`3 * (32 * n + 0x10000)` wraps): inline helpers with fewer locals move them back | 0xd3be0 |
| one of several equal sums `v * f + from` starts with the product | `from.x` and the product compare by `32 * n mod 65536`; the product of the first sum must have a number below 2048, that of the next one above. The number moves by a whole slab when the function has nine or more scalar locals (with an initialiser and a use) in front; unused `int`s, inline parameters and vectors move nothing. Measure with `--ties` and compute the window first | 0xa990 |
| three hidden conversions around the square of a distance | every square in parentheses: `point_dist_squared` in game/point_dist.h, next to `point_dist` (0x81610, 0xb8470) | 0xa990 |
| STRONG (0xc9760, near): the calls of inline functions begin too late in a row of equal blocks | `if (test) flag = true; else flag = false;` costs more than `flag = test;`, a named pointer for a cast and `vec3_t d(a - b)` against `vec3_t d = a - b` also count. Test these before assuming assertions | six equal blocks, all calls right |
| STRONG (0x41940, near): order of the zeros of a vector argument and of the load of another argument | `vec3_t zero(0.0f, 0.0f, 0.0f);` as a named vector in front of the other local, not a temporary in the call | component |
| sums of several squares in another order (3 or 6 products) | `static inline float square(float x) { return x * x; }`: its parameter gives every component one symbol number; the same numbers come from named components `float x = d[0], y = d[1], ..` | PROVEN, 0x25af0 (p3shared) |
| `a + b` against `b + a` in a repeated inline member, only at some of its calls | the step of the symbol numbers from call to call: see "Lane T4". The earlier answer, one local `float t` for all three axes, matched 0x24eb0 but not the other caller 0x25270 | corrected by lane T4 (p3shared) |
| one of several equal blocks has its squares in another order | a slab boundary (numbers jump from 671 to 928, products wrap at 683): one more symbol in EVERY block, here `void *data = get_data(node); desc = (const colldesc_t *)data;`, moves the later blocks past it | PROVEN, 0xc9760 |
| `vec3_t d = a - b;` and `vec3_t d(a - b);` | not the same for the inline budget: with the second one a later `set()` was expanded (691 bytes) | PROVEN, 0xc9760 |
| y and z products exchanged in all sums with one vector | which component is numbered first (z before y); `d.mulm(v, f)` in front instead of a helper with V3_SCALE changes that without any bracket | STRONG, 0x46a70 (near, 6 bytes) |

## Lane R5 (duke_base, functions written anew from the machine code; each PROVEN by a strict function unless marked)

| Shape in the original | Source form | Evidence |
|---|---|---|
| two floats go to memory and come back in an 8-byte frame (time and distance until a stop) | `vec2_t speed; speed[0] = ..; speed[1] = ..;`; floats, `float[2]` and `vec2_t(a, b)` give other frames. The total stands in one `(float)(..)` around a double `sqrt`; `dist = ..; dist += speed * time;` are two statements | 0xf3ae0, 0xf3bd0 |
| vec3_t::dist is called instead of expanded, two vectors lie side by side | `vec3_t pos[2]` (this position, the previous one) filled with `.set()`, the start computed in one expression without a local for the difference | 0xf3c60 |
| the else block that only clears a register stands at the far end | a condition is tested twice: `int n = p ? strlen(p) : 0; if (p) strlwr(p);` (jump threading) | 0xeb230 |
| the same character is read again for every test of a string loop | `s[i]` with an index changed in the branches; `*s` with `s++` keeps the character in a register | 0xe8070 |
| a counter stays an element index and is cleared before a call instead of becoming a pointer step | the step is conditional: `if (text) lines[i][count++] = ..;`. The test itself vanishes when the pointer is known, but count is no induction variable any more | 0xa2a90 |
| which branch owns the common end (`if (a != 8) base(a)` followed by tests of a) | separate `if (a != 8) base(a); if (a == 8) {..} else if (a == 27) ..` | 0x20400 |
| which imported function gets the register | a call in a small `static inline` function counts less than one in the body (the helper is an assumption, a sibling has it for the setter) | 0x201d0 |
| `push ebx` in the middle of a function, epilogue written several times | the region has no `return`: if/else with one common call at its end; the compiler copies that end together with the epilogue | 0xee5b0 |
| `mov edx, ebx; push edx`: a pointer is tested in one register and passed as a copy | the member expression is written twice, `if (game->world) f(game->world, ..)`; a local pointer is pushed directly | STRONG: 0xa13c0, near; the place is equal |
| stack slots of a long function in another order although the instructions agree | one `level` and one `width` for the whole function instead of one for each block (`tools/slots.py` shows it by the counts) | STRONG: 0xa13c0, near |
| two equal ends of a loop body stay apart | the whole step (next node, its data, its entity, the breaks) is written in both branches, with a variable for the next node | STRONG: 0x41940, near |

## Lane R4 (hidden conversions and inline budget as tools; tools/evo.py found each of these)

- PROVEN (0x966c0, 0xd5260): one hidden float conversion is added by: parentheses around a float product or quotient, a `(float)` cast around it, a float parameter or a `float x = ..; return x;` of a small inline helper, a named float for each square. So count the missing ones (ties.py `--nodes`), then look for the helper that has that many floats.
- PROVEN (0x966c0): 6 missing = two calls of an own distance helper with `float x = (a[0] - b[0]) * (a[0] - b[0]); float y ..; float z ..; float dist = (float)sqrt(x + y + z); return dist;` and `scale = f(..); scale /= f(..);`. `vec3_t::dist()` gives the same code without them.
- PROVEN (0xd5260): random number in hundredths: helper `float fraction = (float)((rand() % (high - low) + low) * 0.01f); return fraction;` and `float size = helper(75, 150);`. Written in place it needs three pairs of parentheses.
- STRONG (0x966c0): an inline helper of about 31 units or less (operator[] 31, normalize 28, a quotient 25) costs nothing of the budget. An unused array `quat_t f[2];` costs 49 and makes no code: use it only as a probe, to separate "wrong budget" from "wrong code"; never leave it in.
- PROVEN (0xf3670): three quaternions are one array `quat_t rot[3]`: right slots, and the 49 units of its constructor loop leave the last `vec3_t` multiplication a call.
- PROVEN (0x6bbf0): an argument passed as unnamed `vec3_t(1.0f, 1.0f, 1.0f)` in the call: its first store moves to the top of the function, the others stand in front of the call. With a named vector all three stay together.
- PROVEN (0x6bbf0): `float tdelta = get_tdelta(); time_step = tdelta;` against `time_step = get_tdelta();`: two loads of the next statement change places.
- PROVEN (0x3fe00): the parts of a mesh are drawn by the same inline helper as in particle_system.cpp (pointers declared at its start); `vec3_t *data = part->data; xyz = data; normals = data + n;` gives eax for data; with `normals = xyz + n` ecx and eax are exchanged.
- PROVEN (0x114010): list neighbours: `before->next = view->next; before->prev = view; after = before->next;` against `after = view->next` first: the one use less of `view` exchanges two registers of the branch. `if (x) { .. } else return false; .. return true;` against `return true` inside: which copy of the function end a `je` takes.
- PROVEN (0x114870): the place of 1 and -1 among the zero stores of a constructor decides their registers although the stores are sorted later; `screen_area.set(..)` against four assignments: order of the last stores.
- PROVEN (0x117300): `x += a; while (x >= rate) { x -= rate; flag ^= 1; }` on the members themselves; local copies of time and rate, or `flag = !flag`, do not give the loop.
- PROVEN (0x74bb0, 0x74ff0): maximum of four absolute values: `__max((float)fabs(d), (float)__max(fabs(c), (float)__max(fabs(a), (float)fabs(b))))`: the new value is the first operand, the inner maximum is cast to float; the casts decide which copies are float and which double.

## Lane EXE (prism3d.exe pml_render 0x16fe0, simulate 0x10290; what find_slides 0xda40 still needs)

- PROVEN (0x10290): equal stack slots in a wrong order can come from ONE local of ours that was two in the original. `move` was used for the whole movement and, after an impact, for the place where the object
  stopped. As two variables (they still share one slot, the sum of uses is the same) their ranks are different, and all three groups of ties elsewhere in the frame became right at once. Look at the variable with the
  most uses first: does it change its meaning?
- PROVEN (0x10290): `if (rough && stop.validate(o)) hit |= f(); else if (rough && coll.validate(o)) hit |= f();` against `if (rough && (stop.. || coll..))`: the two copies are merged, but the arguments are counted twice (`to` 30 uses).
- PROVEN (0x10290): the order of the three squares of a local vector follows from the value numbers n of its members (key `96*n mod 65536`, turns every 682.67 numbers). Six sums were wrong at once and all became right
  through spellings that shift numbers: `x = vec3_t(0, 0, 0)` / `x.set(0, 0, 0)` / `x.reset()`, `a = b - c` / `a.subm(b, c)` / `vec3_sub(&a, b, c)`, a value given a name (`float limit = ..; V_MIN(limit, ..)`,
  `object_e *other = (object_e *)d->entity;`). The choices of 0x10290 are one solution that gives the bytes, not proof of each single spelling.
- PROVEN (0x10290): `flat.set(rest[0], 0.0f, rest[2]);` against `flat = rest; flat[1] = 0.0f;`: order of the next sum of squares.
- PROVEN (0x10290): a member that is read again after each call must stay written out. `((object_e *)d->entity)->..` through the whole branch gives 6879 bytes, a local `other` used everywhere 6864.
- PROVEN (0x16fe0): the end condition of the tag loop as `break` at its end, not `goto`; every failure with its own message and `goto done` (the compiler merges them), not one common label; one `dy` split into the three values it stands for;
  `char *start` declared after the flags.
- NEGATIVE: the place of a block in the source (gotos to the end of the function against nested ifs) does not change the counting of slots; the walk over the blocks is the same.
- Method: a pack of many copies in one unit differs from the real unit for all copies but the first when the function calls something defined in front of it (0xda40: 26 bytes). Compare with the second copy as well as with the
  original before you call a change harmful, and confirm with `attempt.py`.
- Method: a search that reports nothing at all is broken until it finds a known solution. Print the nearest results, not only the hits.
- STRONG (0xda40, 41 -> 14 bytes, not matched yet): a statement whose terms stand in a wrong order can be wrong because of numbers given long before. The numbers of `dir[1]`, `dir[2]` come from a `message` 1000 bytes earlier;
  `float length = ..; none->slide.length = length; if (length >= MIN)` there (one value fewer) turned the products of a later loop. Under `/Op` such a local is stored; use it only where the original has the store.
- STRONG (0xda40): one pointer `p` used by all loops against a second one `e` of the last loop, and `if (!planes[i].steep) continue; p = &planes[i];` against `p = ..; if (!p->steep)`: same instructions, but the numbers of the
  members reached through it move, and with them the order of three sums. Filling an array by index (`p = &planes[i]; .. i++;`) against `p++` does the same.
- STRONG (0xda40): a list insertion written as macro reads the length again from the member (`fcomp [esi+0x34]`), as an inline function with a pointer or reference through the argument (`fcomp [edx+0x1c]`).
- Method (0xda40): measure for every spelling that keeps the code how far it shifts each number of the wrong sums, write the condition as residues, and compile only the combinations that meet it. 70000 blind variants stayed at 41 bytes.
## Lane R6 (duke_base, last near misses; each PROVEN by a strict function unless marked)

| Shape in the original | Source form | Evidence |
|---|---|---|
| `mov eax, esi; test eax, eax; je` behind a join, esi is used afterwards | a variable that is set to the same expression in both arms (`if (.. && defs[i]) item = defs[i]; else { ..; item = defs[i]; } if (item) f(defs[i]);`): the variable is only tested, the later uses read the expression itself. The two equal copies are merged behind the join, so the copy survives. With one assignment behind the `if`, or with `f(item)`, it is `test esi, esi` | 0xe6d10 |
| `this` in ebp, a shorter pointer in ebx, an inlined pointer spilled; ours has them exchanged | one named index per random choice: `unsigned int n = rand() % count; mesh = meshes[n];` and, 60 lines later, `int n = rand() % finger_count; position = fingers[n]->end;`. The last one raises the priority of `this` from 84 to above 100 (one more live range in a block that uses `this` 12 times). Computed with the rule below, 0xcadf0 (353 to 0 bytes) |
| the wrong one of two long-lived pointers has edi; import address and pointer exchanged | the result of a call that is tested, replaced and tested again is a named pointer: `T *c = f(..); if (!c) c = g(..); if (c)` against `if (f(..) || g(..))`: one more live range in that block raises the other variables there | 0x41940, found by comparing priorities |
| two equal steps of a loop, one kept apart, the scratch registers go one place differently in between | three branches with the step written in each: `if (a) { step; continue; } if (b) { step; continue; } ..; step;` against `if (a) {step} else { if (!b) {..} step }` | 0x41940; 2600 local variants of the two-branch form had not helped |
| z, y, x order of `v.length()`, ours x, z, y; everything else equal | two front-end temporaries more: small inline helpers for list steps (`node = next_contact(list, node)`) add them, nothing else changes. Key of `m*m` turns when the number of the symbol passes 683 (`3 * 32 * n >= 65536`). Parentheses, casts and named floats added nothing | 0x41940; `tools/ties.py` named the tie and the size of the shift |
| `mov ebx, [slot of part]` as the last case of a switch, although part is still in a register | no `default:`; the variable that the cases set has no value then and is read from its own slot, which it shares with `part`. Written as `default: key = part;` it costs one live range, and through that the registers of 600 bytes in front | STRONG: 0xa13c0, all 5236 bytes equal, near/a13c0.cpp |
| the slots of pointers and colours of late blocks lie elsewhere | one `const char *shader` for the function, not one per block (more uses, earlier in the list); a `float` and an `int` of early blocks are variables of their own | STRONG: 0xa13c0, 256 combinations tried |

### Which variable gets which register (C2.DLL, PROVEN: read at 0x10707a0b, 0x10708a6e, 0x10709937 and traced; it predicted 0xcadf0)

`python -I tools/regs.py MODULE RVA DRAFT.cpp` prints the decisions (the lane's own trace went into it; exact costs and numbers: "Lane REGS").

- Every variable, temporary, address of an imported function and constant is a live range. They are given registers one after the other, **highest priority first**; equal priority: the later one (key at +0x44) first.
- **priority = sum over the blocks where it lives of `2^loop depth * P * s`**. P = number of live ranges that take part in the block (pressure). s = savings of the block: 2 for a use or definition of a variable that would
  go through memory, 1 for some uses of constants and addresses, 0 where the memory operand is as good. **A block where it only lives through counts as s = -1.**
  So a long-lived pointer (`this`) loses `P * 2^depth` for every block it passes without a use, and gains `s * P` where it is used: one more small local in a block with many uses of `this` raises `this`, one more local or block elsewhere lowers it.
- The register: the free one with the **lowest score** in the order of the class. Score = -(copies to or from that register, `mov` wanted) + the same for neighbours, + `100 * w` if a neighbour that is still open has only this register left
  (w = its savings without the pressure). A byte constant that lives across calls has only ebx left and so pushes the first variables from ebx to ebp.
- When no register is left the range is split at its blocks and the parts come again with new priorities: that is where a value is read again from its slot.
- Uses are counted before equal tails are merged, so code written in both branches counts twice.
- `tools/regs.py .. --force LABEL=PRIORITY` compiles the draft with one priority changed (a diagnosis, never a match). In 0xa13c0 one point more for one loop pointer moved the agreement from 0.971 to 0.993 without stack offsets;
  the cause then was a live range too many 60 lines later. Look for ties first: equal priorities, decided by the key, are where a small error of the text turns a whole region.
- `tools/slots.py MODULE RVA DRAFT.cpp` maps the slots of the original to ours once only offsets differ; the variables that share a slot in the original can be read off it.

## Lane REGS (why C2 gives a register to one value and not to another; tools/regs.py)

`python -I tools/regs.py MODULE RVA DRAFT.cpp` lists the values in the order in which they get a register, with priority, savings and the register of the original, names the first decision that differs and the weight that is missing, and
changes single decisions inside the compiler to see which one is the cause. `--force LABEL=PRIORITY|REG` tries one by hand, `--sweep LABEL` shows which small edit of the text moves a priority. All of it is diagnosis: only the unforced compile counts.

### The rule (PROVEN: read in C2.DLL 13.00.9044 and tested as a prediction)

Priority colouring with splitting of live ranges (Chow and Hennessy). Reference for the names: github.com/NoahBPeterson/c2scope, commit d1bc4c8, docs/c2/regalloc*.md (MIT, only read); every point below was checked in our DLL.

- Priority of a value = sum over the blocks where it is used of `2 * uses * P * 2^loop depth`, minus `P * 2^loop depth` for every block it only lives through. A definition is a use. P = number of values that are used in that block.
- A definition costs nothing if the instruction could work on memory (`op [mem], y`); it costs 2 if it is an `imul`, if the second source is in memory, or if source and target are different variables. Loads at the entry of a range count for the savings (`gain`), not for the priority.
- Order: highest priority first. Equal priority: larger definition number first, and that is the **earlier definition inside a block**, the later block between blocks.
- Register: the allowed one with the lowest weight, then eax ecx edx esi edi ebx ebp. Weight: -1 for every copy from or to that register, +1 for every waiting neighbour that wants it for a copy, +100 * gain if a waiting neighbour has only this register left. A value that lives across a call has only esi edi ebx ebp.
- No register left: the range is cut into pieces of blocks and these wait again with their own priority. A piece needs gain above 0.
- A constant: every store of it is worth 1, a compare with 0 is worth 0, every load costs 1. Gain 0 is not enough. `x = 0.0f` to a float **on the stack** is an immediate store as long as the constant 0 has no register there (79 of 79 in accepted units), but it takes the register when there is one (0x3a9c0, Lane S1); an int, a pointer, or a float member behind a pointer counts.
- Scratch registers: the register of a copy if it is free, else the next one of eax, ecx, edx in rotation. The place in the rotation is kept through the whole function: if all scratch registers behind some point are shifted by one, the original has one scratch value more or less in front of it.

Tested with `tools/regs.py --verify` on every accepted function with at least one decision (12 modules, 6,786 functions; allowed registers, conflicts and blocks are read from the compiler, the decision is computed):
**6,758 functions (99.6 %) with every decision right**; priority 33,519 of 33,539, order 43,696 of 43,696, register 34,353 of 34,353, scratch 43,104 of 43,134. Misses: 20 priorities (off by 4 or more, a cost we do not know) and 30 scratch registers picked when none was free.
Control, wrong rules on the same functions: without P 4.9 % of the priorities, without loop weight 64.4 %; ties the other way 77.5 % of the order, order by gain 61.7 %; first free register without wishes 87.7 %, ebx before esi 80.4 %; first free scratch register 51.9 %.

### What to change in the text (each PROVEN by a strict function unless marked)

| What the tool says | Source form | Evidence |
|---|---|---|
| a long-lived value (`this`) comes before a short one with nearly the same priority | one more block that it only lives through: **each `case` with its own statement** (`case A: x = v; break; case B: x = v; break;`) instead of `case A: case B:`. The equal arms are merged behind the allocator, so the code is the same, but the blocks counted | gl 0x3320: `this` 68 against 64; 1683 to 4 bytes |
| only the slots or the order of two equal stores differ then | one variable for both branches of the function (`hbmp_t *bmp;` at the top) instead of one in each | gl 0x3320: 4 to 0 bytes |
| a value must come before another, equal priority would do | define it earlier in the block; a named reference or a local pointer (`const vec3_t &pos = mass.r_position; vec3_t *point = points;`) puts the `lea` or the copy at the place of its declaration | duke_base 0xb6b70 |
| weight is missing | one use is worth `2 * P * w` (the tool prints it per block); one more value in a block raises all values that are used there | 0xb6b70; lane R6: 0xcadf0, 0x41940 |
| "nothing brings the code nearer" | the draft has a value too many or too few: look for a name that is missing (0xcadf0) and not for an order | lane R6 |
| one value too far in front, all simulations that push it back give the same result | that value should not be there: `key` in 0xa13c0. The tool named it (2980 to 92 bytes with `key` later), lane R6 had found it by hand (`default: key = part;`) | 0xa13c0 |

Open, with the cause: duke_base 0x9fd20 (4 bytes: number of a piece). Draft with the negatives is in near/ of the lane.

## Lane S1 (functions whose structure was still wrong)

- PROVEN (gl 0x2610, strict): **blocks that leave a loop are moved behind the loop, to the next place where the code does not fall through.** `error(..); goto done;` inside `do { .. } while (..)` leaves the body; behind the loop
  the blocks wait in source order for the first unconditional `jmp`. So several failure blocks in one bunch, in the middle of a function, behind the first failure block that is *not* in the loop, mean: a loop began before the first and ended behind the last of
  them, even if no jump goes back. `for (;;) { .. break; }` and `while (1)` do not do it (no end that jumps back, the loop is dissolved early), labels, helpers, flags and nested success do not either (23,000 forms).
- The same loop: a branch that ends directly at the end of the loop is moved out as well (the `else` part of the last `if`). If it stays inside, the loop has something behind it: here a condition that reads the member tested next.
  PROVEN for the place; the condition itself is not visible (`renderer->use_gdi && !index`, `!renderer->use_gdi && index == 0` and `if (!renderer->use_gdi) break; } while (0)` give the same bytes, `!index` in front does not).
- How it was found: compile variants and print only the order of the strings in the code, not the byte difference (it went 748, 739, 1, 0). For a wrong order of blocks that signature shows the right direction long before the score does.
- PROVEN (gl 0x2610): `if (a) { x = f(); if (x) {..} else y = 1; } else { x = 0; y = 1; }` lets the inner `else` jump behind the store `x = 0`; `if (a && (x = f())) .. else { x = 0; y = 1; }` jumps in front of it (1 byte).
- PROVEN (duke_base 0x3a9c0, strict): **the step to the next element stood twice in the loop**: `while (e) { if (skip) { node = next(node); ..; continue; } ..; node = next(node); .. }`. Registers are given before the equal tails are merged,
  so the code shows one step only, but the constant 0 has other pieces (here two: ebp in front of the loop, ebx behind it) and the choice of scratch registers behind the loop is one further. Signs: a constant that is cut in the original and
  not in ours (or gets no register in ours), `cmp reg, reg0` / `mov [x], reg0` against `test` / immediate, and edx/eax/ecx rotated by one *behind* the loop. Same for any tail: see 0xa990.
- An "integer zero in the slot of a float" is no sign of an integer: `limit = 0.0f` is stored from ebx once the constant 0 has ebx. `memset(&limit, 0, sizeof(limit))` gives the same bytes and is not needed.
- How it was found: a signature of the zero's register (number of stores and compares with it, not the byte difference) as the aim of a search over behaviour-preserving edits; then every edit of the hit taken back one by one: only the doubled step was needed.

## Lane T4 (last near misses of p3shared; each PROVEN by a strict function unless marked)

| Shape in the original | Source form | Evidence |
|---|---|---|
| a value that is only compared with a constant sits in a register of its own, not in a scratch register | the source tests it a second time and VC6 drops that test (`if (length != 13 \|\| length < 0)`): the live range crosses a block. The other order gives other bytes. That the second test is this one is ours | 0x1c340 |
| `lea [size + x - 12]` against `lea [x + size - 12]` | `size -= length + 12;` against `left = size - (length + 12)`; `unsigned int left = size;` directly before the loop takes the home of the dead parameter | 0x1c340 |
| only z of a dot product or the slots of two vectors are wrong | an inline helper with its own `vec3_t d`, called twice, instead of one vector used again. A vector whose address goes to a call is declared in front of the first helper call, otherwise it shares a slot with the helper's (`slots.py --deep` names both) | 0x18630 |
| only z of a sum is in the other order | `out.set(x, y, z)`: arguments are evaluated last first, so z is numbered first | 0x23a60 |
| two keys that are compared have exchanged registers (priority 384 against 368) | `node = next(node);` written in **every** branch instead of once at the end of the loop. The copies are merged behind the allocator, but the blocks counted. 29 to 0 bytes; `continue` or one common statement does not do it | 0x25270 |
| `a + b` against `b + a` at some calls of an inline member | count the symbols per call: an address node sorts by `n mod 8`. Write down what every call needs, solve for step and start, then look for the spelling. Here step 6 (`const float *o` for the member, `v[i]` directly, sum as argument) and a start of 192: the axis loop counts with `x`, which the later loops use as well. Equal keys keep the written order: `v[i] + o[i]` | 0x24eb0 and 0x25270 with one `get_cell` |
| the store of an address-taken variable stands behind other loads at a join | the variable is declared inside each `case` block, not once for the function: every one is a variable of its own. Both share one slot, so the slots do not show it. 13 to 0 bytes | 0x21f20 |

Limits found (NEGATIVE unless marked):
- 0x14c70 (4 bytes, `v ^ dir`): key of a product = `32 * n1 + 64 * n2 + 0x29` mod 65536, n1 the operand with the higher key (STRONG, fits 6 products). With `dir ^ v` all operands are right and only the sum has z, y, x instead of z, x, y; it would need dir.y = 1023 and dir.z = 1568 instead of 1569 and 1568. 47460 variants of eleven places do not give that.
- skmod 0x2f80, solved: the result `bytes` is declared at the top with 0 and returned on both ways (PROVEN). The order of the two reloads did not react to priorities (`regs.py --force`), helpers or block structure (3300 variants).
- 0xc270 (1 byte): 15700 variants with fail helpers, result variables and `break`, equal and mixed at the three error exits: the `je` stays at the last `return false`.
- `ties.burns` repeats with a period of 8 on 0x14c70: "no burn helps" is no evidence there.

## Lane T3 (last ties and two wrong structures in duke_base; PROVEN by a strict function unless marked)

| Trace in the original | Source form | Evidence |
|---|---|---|
| a constant (-1) stands in ecx for a comparison and later stores, loaded again behind calls (`or ecx, -1`); ours stores immediates | **the block in front of the join is a macro in `do { .. } while (0)`**: `PLAY_SOUND(s)` = `do { if (s) { .. } } while (0)`. Without it `if (s) { calls }` has two ways to the join, each with a load of the constant, and the gain is 5 - 6 = -1; the loop that runs once gives them one common block, 5 - 4 = +1. Macro and names are ours | 0x10f640: 1437 to 20 bytes |
| how to see it | in `tools/regs.py` the value has `gain` <= 0 and forcing its priority changes nothing: count the loads (one for every edge that comes from a call), not only the uses | 0x10f640 |
| the same text has empty space (`lea esp, [esp]`) too much with one macro | the other `if` statements of the sequence are such macros as well (`STOP_SOUND`): one form for all | 0x10f640: 403 to 20 bytes |
| two vectors of one inlined helper: one shares a slot over all calls, the other has another slot in one call | the first one is a local of the caller and goes in by reference: `slide(door, pos, part)`, the second is a local of the helper | 0x10f640: 20 to 0 bytes |
| squares of one length in another order, `ties.py` wants 2 or more variables in front | `up.set(0.0f, 1.0f, 0.0f)` instead of three member stores, and names for values that the sibling class computes in place (`rate = 1.0f / dt`, `side = vec3_dot(n, up)`, `speed = v.length()`), the same in every branch. Single names have no effect; three together have. 27 mixtures of the five names are equal, so the choice is ours | 0x46a70: 6 to 0 bytes |
| one hidden conversion missing behind a rotation about y | the new z is a named float (or a parenthesised sum): `float z = v[2] * c + x * s; v[2] = z;` | 0xd0270 |
| one hidden conversion missing in front of a merged `fadd` | a factor in both branches, product in parentheses: `size += (dt * 1.0f)` against `size += (dt * 50.0f)` | 0x3a2f0 |
| corners `(+-r, +-r)` with a product computed once for x = y | helper that multiplies itself: `corner(float x, float y)` with `v(radius * x, radius * y, 0)`, called with 0.707 | STRONG, 0xd3710 (22 to 4 bytes with natural text) |
| `count * 8` and similar by `lea` in front of an allocation | `new T[n]` (operator new is the inlined mem_sys_alloc) | STRONG, 0x49650 |
| scalars stand below the vectors although they are used less | two of them are one `float space[2]`: an 8-byte variable widens the slot of 4-byte ones, then 12-byte temporaries can join it | STRONG, 0x89a40 (801 to 4 bytes) |

- Which operation has the missing hidden conversion: the scheduler places one integer (or hidden) tuple and one FPU tuple in a cycle. Write the cycles of the original down; the free integer place names it (0xd0270, 0x3a2f0).
- `evo.py` shows the best score per alternative, not that the alternatives work together. Set the choices back one by one, then compile all uniform combinations; take one where a repeated block has one form.
- NEGATIVE: an empty `do { } while (0);` at every statement boundary changes nothing useful in 0x3f7d0, 0xfd4e0, 0x49650, 0x94c50, 0xd3710.
- NEGATIVE: declarations moved to the top, own variables for each block and named heights do not move the tie of 0x89a40 (needs 12 or 13 variables with members).
- Causes of the drafts that are left: 0x3f7d0 one scratch register too few before the first color; 0x94c50 the pointer route_dir needs a number in front of `segment * 12`; 0xfd4e0 number of an index temporary. See near/.
- STRONG (psm 0x4d10): whether the first load of a member through a fresh pointer is folded into its use follows from the register colouring behind it. Do not search for a source form of the start before the registers of the loop agree.
- A lower byte difference can be wrong: in psm 0x4d10 `a = desc->next` in front of the unfix gives 578 instead of 742 bytes, but the original loads the member behind the call. Compare the order of loads and calls before a better score is taken over.
- PROVEN (psm 0x4d10, solved): the order of two reloads at the end of an inner loop follows from the enclosing loop and the type of the counter. `for (int a = first; a >= 0; a = inst->adescs[a].next)` with `for (int b = 0; ...)` gives it; `while (a >= 0) { ... a = desc->next; }` or an unsigned `b` changes the two reloads.
- PROVEN (psm 0x4d10): the author uses the counter of the outer loops again inside (`i = track->bones[b];`). Sign: `tools/slots.py` shows one slot of the original for both variables.
- **Mixed access** (PROVEN: duke_base 0x49650, 0x94c50, prism3d 0xda40, granny 0x36fa0, 0x13790): a local pointer or reference is used for some of the accesses and the full expression for the others, even inside one statement: `vec3_t *dir = route_dir;` in front of `f(dir[segment], route_point[next], route_dir[next])`. The place of the declaration matters (right in front of the statement). Searches that change all places alike do not find it; `tools/mixed.py` tries every place and every subset of the uses. Try it first when a base and an index, two scratch registers or two loads change places.
- PROVEN (prism3d 0xda40): the mixture can go by blocks: the pointer for the setup of a loop, the full expression inside its `if` (`p = &planes[i]; .. if (p->slide.length >= SLIDE_MIN) { .. planes[i].slide.delta .. }`). All `p` or all `planes[i]` stay at 14 or 1251 bytes.
- PROVEN (duke_base 0x10ce10, 2286 bytes, solved): when only the operand order of a sum like x*x + z*z + y*y is left, look at the numbers of the compiler's symbols, not at the sum. The order follows from the square of the member number n: the key is (96*n + 0x29) mod 65536, highest first. Here x had 828 and y, z 1986, 1987; the original needs y, z above 2047 or x in 622..682. So the text in front has to make other temporaries. Measure for each natural spelling how the bytes and the numbers change, keep those that change only the numbers, then let `tools/evo.py` combine them (exact after 4 s; 7,860 variants of loops and declarations before that had moved nothing).
- What moves the numbers without changing the code (0x10ce10): `v_min` or `__min`, one more named float (`float alpha = ...;` beside red, green and blue), `float limit = v_clamp(...); range = limit * limit;` instead of `range *= range;`, `new_point(i)` instead of `points[point_count + i]`. Our text uses the uniform choice that fits (STRONG for the set as a whole; which of the exact spellings the author had is not known: several hundred are exact).
- NEGATIVE (2026-12-24): 0x3f7d0 stays at 9 bytes (7,260 variants). They varied loops, declarations and operand forms; the symbol numbers were not measured.
- NEGATIVE (2026-12-24): 0xd3710 stays at 4 bytes in four searches. In the last one (7,560 variants) the text in front of the sum and the form of the dot product varied. Measured for 24 single changes: with the macro V3_DOT the terms of y and z are addresses with an offset (`view + 4`), so their keys do not depend on the text in front; only a named result moves them (6 bytes). The answer is in how `view` and `dir` are accessed, not in more temporaries.
- NEGATIVE (2026-12-24): 0x14c70 stays at 4 bytes also with named floats for the strength, the edge and the angle, and with other forms of the sixth power (7,260 more variants after 11,760).
- NEGATIVE (2026-12-23): 0x94c50 does not react to inline accessors for the points and tangents (by reference, const reference, pointer, through the object), to `v + i` or `(&v[0])[i]`, nor to the form of `next`. A wrapper round get_line_point_squaredist makes it worse.

## granny: inline budget seen in the controller, skeleton and call log units (lane GR7)

- PROVEN (0x171a0, 0x17e70): a thin wrapper around a template member (`Search(p)` returning `Find(p)`) shows itself by one caller calling the inner member out of line and another expanding it.
- PROVEN (0x17c70): an extra member layer between `delete` and its caller (`Erase` calling `Destroy`) makes the deleting destructors calls.
- STRONG: a member template defined outside its class is still expanded unless it contains `new` or objects with destructors.
- `this->owned_pointer<T>::~owned_pointer()` calls the destructor itself; `this->~owned_pointer()` calls the scalar deleting one.
- PROVEN (0x17a50): a scope object's destructor that stores a counter plus one writes it through a local (`uint32 Next = FrameNumber + 1;`).
- STRONG: template members of owning pointers come out by explicit instantiation (`template class owned_pointer<T>;`, 12 of 0x3b240 to 0x3bac0).

## Order of two reloads behind a loop = numbers of the live ranges (2026-12-23)
PROVEN in C2.DLL 13.00.9044 by tracing GrgNewGlobreg 0x1070637f, ColRemoveGlobregFromHashTable 0x107068f2, GrgAirlockEnterloads 0x10706528 (tools/live_numbers.py), and by two predictions that came true (0x2f80, 0x9fd20). The rule is also in research/c2scope_regs/regalloc.md 3.6.9. The compiler of granny.dll (SP5) works the same way: 0x10723758, 0x10724a85, 0x10724967 (tools/live_numbers_sp5.py), STRONG.
1. First every distinct constant of the function gets a number, in the order of the code. Constants with too few uses give theirs back at once, in the order of `value & 63` (an address: number of its symbol & 63, which depends on the declarations in front), equal: newest first.
2. Then the names get numbers in the order in which the front end FIRST MENTIONS them: `this` and the parameters (last one first), then locals. `T x = 0;` mentions x, `T x;` alone does not. Returned numbers are used first, the last returned one first; then new ones.
3. When ranges are split the pieces are numbered parent by parent in ascending number of the parent, again from the returned numbers (last returned first). So usually the parent with the LOWER number gets the HIGHER piece.
4. Reloads on an edge stand in ascending number of the piece. If they are moved from both successors in front of the branch (0x9fd20) the order turns round (STRONG, one function).
Levers: a local that is mentioned earlier (set where it is declared), one more or one fewer constant with a single use. No lever: priorities, a declaration without a value, signed/unsigned, while/for, unless they change the first mention.
- skmod 0x2f80: `bytes` was mentioned behind `inst`. `unsigned int bytes = 0;` at the top and `return bytes;` at the end: STRICT.
- Original habit, PROVEN by accepted functions: values set at the declaration and set again before use (`int count = 0;` 0x7e3e0, `int new_episode = -1; int new_part = -1;` 0xe2640); without them both functions are lost.
- granny 0x37780: the registers are edi = Mesh, ebx = its second counter (Mesh + const, 48 a step), ebp = this. Ours: this 33, counter 38, Mesh 58; the original needs Mesh < counter < this. `this` gets the number of the x87 value that is given up last
  (now Distance 33), the counter that of the one before (Cosine 38), Mesh that of the group in front of the four (58). So the original has a fifth x87 value there, or Distance is given up earlier and one more split name is mentioned before Mesh. HYPOTHESIS which.

## Folded index (2026-12-24)
PROVEN: duke_base 0xfd4e0. Inside `if (.. && field_cdc == 0)` the source uses `way_point[field_cdc]`; VC6 puts in the known 0, so the code reads `way_point[0]`. The expression still takes part in the numbering: the index
temporary of `field_cdc` gets its number there, and base and index of an address much further down change places. Sign: a tie (base/index, operand order, scratch register) that no spelling near the place solves, and
earlier a constant that equals a value which was just compared (`== n`, a `case`, a loop start). Try the variable in the place of the constant. Then drop the workarounds of the draft: the right cause can make them wrong.
Also there: `operator=` was called, not inlined, at the end: the budget (tools/inl.py) has to be smaller by 5 to 23 of 93; one more vec3_t costs 20.

PROVEN: duke_base 0x89a40 (was 4 bytes, "exact with a second subtraction helper"). The helper was a wrong cause. Exact with ordinary code: `place = vec3_t(..)` in place of `place.set(..)`, `vec3_t delta; delta = hit - pos; hit = delta;`,
the length in the plane written out, `(float)sqrt(hit[0] * hit[0] + hit[2] * hit[2])` with y = 0 in front of it, and `(float)(radius + 0.1f)`; which place holds that conversion is ours (`(float)(dist - 0.01f)` gives the same bytes, a named float does not). The first change alone makes it worse or equal: change
the three statements around a tie together (tools/evo.py, some thousand texts in a minute), then let tools/ties.py say what is left; here one hidden conversion in a scheduler region.

### More on the open functions (2026-12-24)

- PROVEN (granny 0x1ee70, 0x278d0, 0x2aa80): the number of variables decides the order of terms far away; method in docs/granny.md, "Order of terms: count the variables".
- 0x14c70: extra variables (integers, vectors, arrays) at twelve places give the same result at every place: only their number counts, and no extra one is best (4 bytes). With `v ^ dir` the numbers are
  dir y 1023, z 1568 and v y 887, z 888: the sum is in the original order, the factors of z and y are exchanged. With `dir ^ v` the factors are right and the sum is not. `V3_DOT` also gives 4 bytes when
  `rgb *= bright`, `rgb *= l`, `c = rgb * dot`, `d -= center` use up the inline budget it frees. NEGATIVE: 2,688 combinations of all orders of the two declarations with all forms of the product.
- 0xd3710: the macro is needed only because of the inline budget. `V3_INC(pos, dir)` frees enough for `dir ^ view`; again 4 bytes. NEGATIVE: about 37,000 variants, also with 1 to 8 more variables.
- 0x3f7d0: with the pointers to halo and shadow behind the colour the scheduler places everything as in the original; only the scratch register of the first colour is one step further (edx for ecx, 28 bytes).
  The original has one more or two more values in scratch registers between the call of `apply_gravity` and the colour, or one less (STRONG, simulated: 0 bytes). NEGATIVE: about 16,000 variants of that stretch.
- PROVEN (0x206a0, solved): the byte sizes of the code and of the passes are members of one local object. That moves the scratch registers behind them by one step; about 34,000 texts with separate variables did not.
  See docs/granny.md, "A local that is a member of a local object".
- 0xd3710 is at 2 bytes instead of 4 (2026-12-24): with references for some uses of `view` and `dir` in the dot product (mixed access) the sum has the original order z, x, y; only the factors of x are exchanged.
  NEGATIVE for those two: 8,160 texts with two references to each vector, 7,560 of the lines in front of it, and 0 to 16 more variables at two places (diagnosis).
- 0x14c70: a dot product written out in place of `v ^ dir` is no test there, it frees the inline budget and changes 779 bytes (6,360 texts).
- NEGATIVE, the same idea: 0x3f7d0 stays at 9 bytes (900 texts of the colour block, 7,260 of the stretch in front of it, 1,092 with the colour components in a struct or array), 0xc270 at 1 (5,600 texts).
