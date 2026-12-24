# granny.dll: plan for the reconstruction

Goal: matching C++ for the part of `granny.dll` (Granny 1.2b, RAD Game Tools, linked 2001-08-30) that the game needs: what the 52 exports used by `skmod` reach. It is a third-party library: own progress
line, never part of the game's number. GOG, CD and demo have the same file (SHA-256 39af024e...), so there is no second build to compare with.

## Toolchain (PROVEN unless marked)
| Part | Address | Compiler | Flags (profile) |
|---|---|---|---|
| Granny itself, 73 units | 0x1000-0x3c280 and the texture handler at 0x3c280 | VC6 SP5 without Processor Pack, C2 12.00.8966 = `C:/tools/msvc6_sp5` | `-O2 -Ob1 -Ow -G6 -GX -GR -ML` (`granny`) |
| Bink decoder in C | 0x3c6f0-0x4ab90 | VC6 SP4, C2 8799 = `C:/tools/msvc6_sp4` (the build from the Rich header; SP5 not tried on this code) | `-O2 -G6` (`bink`) |
| Bink blitters | 0x4ab90-0x4ff30, probably 0x47cb0 | MASM 6.14.8444, 9 objects; not in C:/tools (6.15.8803 is used) | not reached except 0x4ff30 (upper bound: all) |
| C library | from 0x50000 | LIBC.LIB, single-threaded, 313 functions | not reconstructed |

- Changing one flag on 78 matched functions: `-Ob2` 67, `-Ob0` 54, without `-Ow` 71, `-G5` 47, `-Oy-` 23, `-Op` 73, without `-GX` 64. No effect: `-Ox -Gy`, `-Oa`, `-MD`, `-Gf`.
- `-Ow` is the surprising one: destructors of `list` users match only with it. `-GR`: the word in front of each vtable. The unit at 0x3c280 has none: it was compiled without `-GR` (add the flag `-GR-`).
- No code of the Visual C++ STL (NEGATIVE). The library has its own `list` and splay tree. No function inlining except inline members and templates.
- Inline assembler of the original: `lock inc/dec [eax]` in every export (STRONG), 64-bit multiply and divide in Bink (0x468d0, STRONG), `fistp` in 0x2fd80 (STRONG). Everything else in Granny proper is C++.
- The matching tools `ties.py`, `regs.py`, `slots.py`, `inl.py`, `c2dbg.py` know addresses inside the C2 of the Processor Pack. They do not work for this module. `attempt.py` and `search.py` do.

## Names and borders
- Original class names from RTTI (24, namespace `cas`; `system_clock`, `win32_system_clock` outside it): list in `src/granny/handlers.h` and NOTES of lane GRANNY. Everything else about classes is ours.
- Original names of the 101 exports with argument sizes; type names of arguments from the call log (`granny`, `granny_sequence`, `granny_real64`, ...); error names and texts in the table at 0x5f1c8.
- No source paths, no assertion texts (NEGATIVE). File names are ours. Units seem to be linked in reverse alphabetical order inside groups (HYPOTHESIS): use it only to choose a file name.
- Borders are PROVEN by the initialisers: every file starts with 6 pairs from one header (`granny_types.h`), files with vectors have 9 more (`geometry_constants.h`). Include the right header and the 12 or 30 small
  functions of the file match by themselves. The start of each unit is the first of these initialisers; list in the package table below.
- Style of names: classes and members `lower_case` for types and `CamelCase` for functions, members and variables, as the exports, `cas::` classes and log strings do. Placeholders for unknown fields: `field_1c`.
- Slots of a class are in `handlers.h`, `animation_affector.h`. Add a class to a header as soon as its vtable is used, with the vtable address.

## Scope (functions without filler, `tools/granny_scope.py`)
| | Functions | Bytes |
|---|---:|---:|
| Lower bound: calls, code addresses, vtables of classes that reached code constructs, start-up initialisers | 2,503 | 228,694 |
| of it initialisers and exit stubs | 1,280 | 10,103 |
| of it exception handler thunks (come with their function) | 255 | 2,550 |
| of it Bink | 116 | 54,627 |
| Upper bound: also the blitters reached only through tables that are filled at run time | 2,552 | 253,878 |

- `ik_affector` is never constructed by reached code. The 49 exports the game does not import are outside the scope; write them only if a package is finished early.
- Bink is really needed (PROVEN): `models/e02/world/club_table.grn` holds a texture that starts with `BIKi`, which 0x3c7f0 accepts. It is the only one of 760 models. The lead can leave B1-B4 for last.
- One source text for many functions: 197 functions with identical code up to addresses hold 28,239 bytes, of which 18,560 are repetitions (8 %). With the same shape of code 341 functions, 25,706 bytes of repetition
  (11 %). Initialisers are another 10,103 bytes (4 %). Template members as own functions at 0x3b000-0x3c280: 34 functions, 3,828 bytes. Containers are therefore a small share; the exports repeat most (pattern below).

## Packages (bytes of the lower bound; order = order of work, types become known early)
| Package | Units (start addresses) | Functions | Bytes |
|---|---|---:|---:|
| G1 types, containers, log, clock, streams | 0x10f0 0xebc0 0xf010 0x17f60 0x182d0 0x21da0 0x21ed0 0x2eab0-0x2ff70 0x30f90 0x31400, templates from 0x3ae00 | 371 | 16,246 |
| G2 vectors, matrices, normals | 0xfc80 0xff00 0x10830 0x15240 0x16de0 0x1e770 0x29d60 | 255 | 18,651 |
| G3 handlers, converters, affectors, proxies | 0x11070 0x1b2f0 0x1b3e0 0x1cc80 0x1d020 0x1d360 0x1db70 0x1dd10 0x1f010-0x1fce0 0x29080-0x29a90 0x2b150 0x2dd00 0x2e660 0x3c280 | 406 | 10,513 |
| G4 motions, curves, file sections | 0x1b4d0 0x20080-0x21830 0x22180 0x264d0-0x282d0 0x2dee0 | 472 | 23,217 |
| G5 mesh and skeleton | 0x111d0 | 78 | 15,754 |
| G6 | 0x18640 0x24ff0 0x25a10 | 145 | 13,238 |
| G7 loader, `rst_controller`, `rst_affector` | 0x226b0 0x2b430 0x2d820 | 188 | 18,599 |
| G8 session class, first half | 0x31c60-0x36000 | 72 | 10,851 |
| G9 session class, second half and helpers | 0x36000-0x3ae00 | 29 | 12,884 |
| G10, G11 exports | 0x14c0-0x74c0, 0x74c0-0xebc0 | 68 + 30 | 13,391 + 14,456 |
| G12 S3TC decoder | 0x30060 | 18 | 3,717 |
| B1-B4 Bink | 0x3c370-0x3f280, -0x42280, -0x45280, -0x4ab90 | 39 + 16 + 23 + 37 | 12,013 + 13,067 + 11,514 + 17,972 |

G1 to G3 first and by one or two people, as all others include their headers. Then G4-G7 in parallel. G8 and G9 share one class: one owner for `session.h`. G10/G11 only when the methods of `session` have
their signatures (the exports pass their arguments straight on). G12 and B1-B4 depend on nothing. 0x43830 (4,972 bytes) and 0x11a30 (3,278) are the largest functions. The purposes in the table come from
strings, RTTI and callers (HYPOTHESIS where no class name is given).

## Patterns that match (from the pilot)
- Constructors use initializer lists, also in `list_node`; members assigned in the body give other code. Destructors of list owners: the plainest loop.
- Results of an expression that is used twice go into a named variable (`Shift`, `T`, `Result`). In the exports, failing checks `return` early; nested `else` gives another order of blocks.
- `for (Index = 1; Index < 3; ++Index) Sum += A[Row][Index] * B[Index][Column]` with the first product in front of the loop: all vector code is such small loops. `while (Size--) *To++ = *From++` becomes `rep movs`.
- Exports: `entrance` object (lock inc, wait loop, lock dec), `call_log_entry Call(Log, "Name")`, `if (Call.IsDetailed())` with one `Argument` per parameter, `try { look up the handle; check pointers; call the session }
  catch (...) { return Call.End(GrannyUnknownError); }`. The counter must be `volatile`. `src/granny/granny.cpp` has four; most others are the same frame with other arguments.
- Lookup in a splay tree by value: `bool Get(K Key, V &Result)`; a version that returns the node or a pointer gives other code.
- Static data of a unit: write the original initialiser; the checker compares it.
- Pointers to file data are parameters of the block's own type, not `void const *` with a cast. Loop bounds and row steps get a name before the loops. The last index taken from a shifted word has no mask (0x30060).
- Name the object before calling a method on a returned pointer; without that the argument is pushed first.
- The initialisers of a unit are placed only after its first function is strict. A function in the initialiser block whose body is one `ret` (0x30150) is a file-static object with an empty constructor.
- Open question: 0x1e770 copies 3x3 arguments row by row; every spelling tried became `rep movs`.

## Inlining and writing rules (from G1 and G3)
Inline budget of a caller, STRONG (about 40 functions; `python -I tools/inl.py FILE -f NAME -O2 -Ob1 -Ow -G6 -GX -GR -ML` prints it):
- S is the size of a function in the compiler's units. The budget of a function is max(1000, 2 * S). The call sites of inline functions are taken in the order of evaluation (arguments from right to left).
- A callee is expanded if S <= what is left of the budget, or if S <= 40; expansions with S > 40 cost S. The sites inside an expanded callee share (what is left) / (number of sites left, this one included).
- So a call that the original does not expand tells how many small inline functions (`[]`, getters) follow it. An out-of-line call of a small function means it sits in a wrapper: `BW * AV` calls the wrapper
  `operator*(real32, vector3)`, which calls `operator*(vector3, real32)`; `BV * AW` expands it.
- Members of small classes are read through getters (`GetRest()`, `GetRotation()`, `GetName()`): 0x1df40 and 0x1ce90 need these sites. Braces around one statement count 2, parentheses 1.
Text:
- Braces around every loop and `if` body; `uint32` as index; functions in the order of their addresses, inline members and templates come behind them in the order of first use.
- Constructors of the vector classes write `(*this)[0] = X`, not `E[0] = X`: it changes the order of the instructions in their callers (0x1e470, 0x1e570).
- Parentheses around a product can change the order of the code behind it (0x16b40: only around the squares).
- `for (uint32 Row = H; Row; --Row)` gives `test, je ... dec, jne`; `Row > 0` gives `jbe`. Two counters in one loop: `++Index, ++Bone` in the head, not in the body (0x1ce90).
- Local copies in the order of their use decide the registers (0x1d130). `bool Known = a || b; return Known ? this : 0;` gives `neg, sbb, and`. The order of the cases decides the layout and the budget.
- Empty constructors and destructors are written out; they are folded onto 0x14a0 (`ret`). Getters return directly; a getter with a check has a named `Result` and one `return`.

## Rules from the vector, mesh and skeleton units (G2, G5; STRONG unless marked)
- Budget: a nested expansion gets (left - S(callee)) / (sites left, this one included). A call that stays or vanishes against that sum shows a helper that is not written yet. Data of file sections is read through getters, each a site.
- A function given to the vector constructor iterator that does not return `this` is the default constructor closure `??_F`: the constructor has a default argument (`mesh_point`, 0x13da0).
- A "constructor" that leaves junk in eax is a member that an inline constructor calls (`owned_pointer::Set`, 0x16b10).
- `p->~T()` compiles to a call of the scalar deleting destructor with 0. Placement `new (To) T(From)` in a cdecl helper has an EH frame (`ConstructAt`). The numbers of the EH states follow the source order of the cases;
  an inner block ends the life of a temporary.
- Matrix times vector: `(({M0} * X) + M1 * Y) + M2 * Z`, the matrix reference inside the loop. `++From; ++Weights; ++To;` are separate statements. `To->E[i]` and `(*To)[i]` store in different order.
- `if (Count) { while (Count--) ... }` has its own shape; so has `Next = Index = PointCount++;`. `To = Begin()->E; To += Component;` are two statements.
- `bool Ready = A() && B(); if (!Ready) { return false; }` gives one merged return block (0x113e0).
- `B > A ? B : A` and `A < B ? B : A` compare the other way round.
- The compiler puts the operands of products in expanded code into its own order; it depends on the number of temporaries before it, not on our text of the product (0x11a30, open).
- Symbol numbers carry over between the functions of a file: the text of ReadShape changes the registers of ReadComponent. That is why 0x11a30 stands in `shape_reader.cpp` (our split, not the original's) until it is equal.
- HYPOTHESIS, known only from the budget: `ChangeBasis`, the `Restart` wrapper, `DestroyAt`, `CountTriangles`, `WriteCopies`, the getters of names and of file data.

## Types known so far (all names ours unless RTTI; layouts from use, STRONG)
| Class | Bytes | Header | Note |
|---|---:|---|---|
| `array<T>`, `splay_tree<K, V>` | 8, 12 | `array.h`, `splay_tree.h` | Splay (0x3bdd0, 0x3bf20, 0x3c090) is a near miss |
| `vector3`, `quaternion`, `matrix3` | 12, 16, 36 | `vector_types.h` | operators are free functions, `*=` a member |
| `transform` | 0x40 | `transform.h` | Position, Rotation, Scale |
| `matrix_transform` | 0x40 | `transform.h` | Rotation, Position, Matrix (rotation times scale) |
| `bone` | 0x12c | `skeleton.h` | Rest 0x28, RestMatrix 0x68, Parent 0xa8, Current 0xac, CurrentMatrix 0xec |
| `skeleton` | 0xac | `skeleton.h` | bones 0x10-0x18, Placement 0x1c, meshes 0x60-0x68 (0x30 bytes each) |
| `mesh`, `mesh_bone` | 0x70, 0x7c | `mesh.h` | |
| `mesh_binding` | 0x1c | `mesh_binding.h` | bone of the skeleton for each bone of the mesh and for each point |
| `bone_binding` | 0x10 | `bone_binding.h` | offset and bone for each transform of a pose |
| `pose` | 0x18 | `pose.h` | counted references |
| `cas::animation_affector`, `cas::null_affector`, `cas::pose_affector` | 0x60, 0x68, 0x88 | `animation_affector.h`, `pose_affector.h` | RTTI; vtables 0x5f684, 0x5f6c8, 0x5ffdc |
| `cas::raw_texture_handler`, `cas::s3_texture_handler` | | `handlers.h` | RTTI; vtables 0x5ff0c, 0x5fe18; methods return the handler that did the work |
| `cas::arbitrary_texture_converter` | | `handlers.h` | RTTI; vtable 0x5f610 |
| `texture_data`, `image_layout` | 0x1c, 0x38 | `image_layout.h` | |
| `counted`, `reference<T>`, `lock<T>`, `collection<T>` | | `counted.h` and its users | counted objects; a `lock` gives access through `GetObject()` |
| `growing_array<T>` | 0x0c | `growing_array.h` | Reserve, SetCapacity, Append (`Reserve(GetCount() + 1)`), Last; copies with ConstructAt, destroys with DestroyAt |
| `owned_pointer<T>` | | `owned_pointer.h` | Set(Owned, Array, Pointer) 0x16b10 |
| `skeleton_mesh` | 0x30 | `skeleton.h` | mesh reference 0x04, textures 0x08 |
| `mesh_point` | 12 | `mesh.h` | a vector3 with a default argument `Zero` |
| `mesh_store`, `texture_store`, `texture_map` | | `skeleton_reader.h` | only what the reader uses; texture_map belongs to 0x29790 (G6) |
| `granny_file` | 0xbc | `granny_file.h` | a file of the new kind; members unknown, methods 0x228c0-0x22f90 (G7) |
| `shape`, `point_lists`, `triangle_groups`, `triangle_group` | 0x24, 0x18, 0x0c, 0x18 | `shape.h` | parts of `granny_file`, 0x25150-0x26010; declarations only |
| `section_0505`, `section_0506` | 8, 8 | `section_0505.h` | bones of a file: parent, position, rotation, scale |

## Facts from G4 (motions, bones, transforms, file sections)
Names ours; layouts and offsets PROVEN by strict functions unless marked.
- `motion_handler`: slot 0 `Find(Kind)`, slot 1 `Open(Kind, Size, Data)`. Kind 0 is `raw_motion_handler` (0x2e0f0), kind 1 `bspline_motion_handler` (0x1b6e0).
- `bone::Start` 0x26ec0, `transform::Clear(Keep)` 0x27cb0: one bit per axis that stays (1 position, 8 rotation, 0x40 scale). `matrix_transform` holds rotation, position and matrix, `transform` position, rotation, scale.
- `texture` has 0x6c bytes: three texts, `image_layout` at 0x0c, `texture_data` (starts with the three texts) at 0x44, the owned pixels at 0x60. `texture_store`: textures, handler, converter. `texture_store::Load` 0x28640 takes the pixels as they are or converts them.
- `section_file::Load` 0x204b0: a file position is stored high half first (0x04 high, 0x08 low); size of a block = position of the next entry minus its own.
- Section numbers (STRONG, from the readers): 0304 list of parts with 0f04 numbers, 0305 list of 0303; 0507 list of 0505, 0508 list of 0506 (position, rotation, scale at 0x04, 0x10, 0x20); 0a01 list of parts nobody reads;
  0b01 list of parts with 0f04; 0102 entry of a file with its `file_origin` (1000 four texts, 1001 three texts, 1002 origin and axes, 0200 texts); 0103 entry with the contents (0x22d20).
- Shared helpers: 0x29000 `owned_pointer<uint8>::Exchange`, 0x142c0 `array::Allocate` and 0x14340 `Resize` for 4-byte elements, 0x1cbc0 default constructor closure of `array<real32>`.
- `operator+` and `operator*` of `quaternion` (0x27fc0, 0x28010) are `inline`: `transform::Clear` inlines the second one. They are written only when `transform::Blend` calls them.
- Order of a sum of products (x87): brackets round the whole sum, or a copy of one factor in a named variable, change the order. Without brackets every written order gives the same code.
- Weights of a cubic B-spline (0x1b970, 0x1bc40, 0x1bf60): best with an inline helper that takes the six knots and four references.

## Facts from G6, G7 and the leftovers

Names ours unless RTTI; from strict functions unless marked.
- A getter of a count that the original calls must be defined outside the class (`-Ob1` expands one inside). `Sets[Set].x` written again each time matched `GetCorner`, a reference variable did not.
  `if (...) return p; return 0;` matched `GetPoint` and `GetNormal`, a variable `Result = 0` did not.
- The reader of a list of sections is a function template `ReadList(source, array, First, Wanted)` that indexes with `List[First++]`.
- A class with virtual functions and a `real64` member has its first member at 0x08: no filler word at 0x04.
- `granny_file` 0xbc: string tables at 0 and 0x10, `file_origin` 0x20, ten arrays 0x6c-0xb4; bits 1 to 10 of a flag word choose the sections to read. `shape` 0x24, `triangle_group` 0x18, `point_lists` 0x18, `triangle_set` 0x10.
- `controller` 0x38: time, two `owner_list`s (skeletons, affectors). 0x17a50 is `~frame_scope`. `cas::rst_affector` (RTTI) 0x88. 0x19b50 is `~read_lock<texture>` (it calls `texture::Unload` 0x29b90; STRONG), not of `rst_controller` as first assumed.
- Open with one likely cause, the budget for inline functions in the shared containers: 0x17020, 0x172f0, 0x15600, 0x15af0, 0x16520 and 0x15d20 (both can be equal, but then 0x14150 is not), 0x26020, 0x2da40, 0x31640,
  seven of the unit 0x18640, and 0x26fc0, 0x274f0, 0x278d0, 0x27df0 through `vector_types.h`.

## Facts from G8 (session)

- Session methods often take the output first: `GetBoneCount(count, sequence, Call)`, `GetBoneIndexFromName(index, name, sequence, Call)`, `GetRenderingStatesLeft(count, lock, Call)`, `HasControlExpired(flag, control, Call)`,
  `SetSequenceEnabled(enabled, sequence, Call)`. PROVEN by strict functions, as is `list<intersection_record>` (0x54 bytes each) at 0x110 of the session.
- Two lookups in one function use two variables `entry`. A `vector3` made from the `real32 const *` of an export is a named local.
- Open: `splay_tree::Find` seems to measure about 250-270 inline units and `splay_node::Splay` about 250-450 (trial with dead statements, not kept: nine lookup functions became equal). The source with these sizes is not known.

## The shared inline functions (containers, vector types)

Sizes are inline units of cl 12 (diagnostic: each empty statement `0;` adds 2). Caller budget 1000; a callee up to 40 is free, a larger one is charged when expanded.

### PROVEN texts (each by accepted users)
- `owned_pointer::Free`: `T *Old = (T *)(Bits &= ~(OwnedBit | ArrayBit)); delete Old;`. `splay_tree::Search` with `if (Root != 0)`, at most 86 units. `Splay`/`Locate`: `int Result = 0; Result = ...;` (57; window 57-65).
- `owner_list` holds an `owner_ring<T>` (node, count, own destructor); `Add` returns the iterator of the new node; `Remove` = copy the value, `Erase`.
- `splay_node` holds a `splay_pair<K, V> Pair`.
- `Inverse(matrix3)` keeps the factor in two variables (found by GR17): 0x26fc0, 0x2c0c0, 0x2a580. The caller 0x2e2c0 then declares its matrix first and assigns it.
- `growing_array`: `T &Append` returns `Data[Count++]` (0x16520); `Restart` destroys through `DestroyAt`; copy constructor `operator=(Other)`; loops of `Restart` and `operator=` without braces and `Capacity != 0 ? ...` in `Reserve` (0x15d20 and 0x14150 together: in 0x14150 the copy of the textures must charge 401-446 units, in 0x15d20 the pool of the second Append must reach 72).
  `SetCapacity` names the size in bytes: 237 units or more are needed for SetCount<bone> 0x168b0 (710 - 2S < S); it is equal in a diagnostic trial, but emitted only when 0x15af0 calls it.
- granny.cpp: the table of sessions (0x73280) has a constructor (0x17a0, first function of the file) and destructor that are not inline: STRONG. Derived from splay_tree: HYPOTHESIS.
- The 30 header initialisers of granny.cpp and of quaternion.cpp are bound by position in config/symbols_granny_GR10.json.

### Open, cause measured (all bodies in src are complete)
- collection::Release 0x18a60, 0x19580, 0x19e40 and ~lock/~read_lock 0x19060, 0x19220, 0x19b50, 0x1a180, 0x1a310: call structure explained by an inline `Unload` of counted (49 units), a named iterator for the first Search, and one more free inline call between the third Search and the end of the removed temporary (unknown). After that only the registers of `this` and the second list are exchanged. The diagnostic is not in src.
- 0x15600: constructors of transform(). 0x26020: Resize 0x263d0. 0x2caf0, 0x2c9d0, 0x2ba00, 0x2b7a0: see the comments in rst_controller.cpp.

## Facts from GR17

### PROVEN texts (each by strict users)
- `Inverse(matrix3)` keeps the factor in two variables: 0x26fc0, 0x2c0c0, 0x2a580.
- `ChangePositionBasis` 0x1e980, `ChangeRotationBasis` 0x1ea80, `ChangeScaleBasis` 0x1ecd0 and `ChangeBasis` 0x1ee30 take plain numbers (`real32 *`, `real32 const *`), not the
  vector classes. An inline `Normalize(quaternion &, real32 &Length)` stands between the caller and the division. `Multiply(matrix3, matrix3)` 0x16c70 is inline in vector_types.h.
- `AddHandle` has the step in its body and reads the last handle through `handle_source::GetLast()`: 158 units. This makes 0x31f00 and 0x33c00 strict, all other users stay strict.
- A lookup is `FindNode` = one inline layer around `Search`: 0x31860, 0x29790. `splay_tree::Remove` writes `Root->Parent = 0` in both branches: ~texture_map 0x29810.
- `collection::Delete` 0x18c30, 0x19740 reaches the list through an accessor (`GetFirst`).
- Unit 0x2ff70-0x30057 (unit_2ff70.cpp): 12 initialisers and a pointer to a zero record at 0x75fb0 (49 to 56 bytes). It proves the table that `IsDigit` 0x2ff20 reads.
  `HandleSteps` lies in .data, so it is not const.

### Rules
- STRONG: when the original calls a function that ours expands (or the reverse) and all statements agree, one small inline layer is missing or too many. Search for an accessor
  or a wrapper first; changing the size of the large function was the wrong direction in every solved case.
- STRONG: a reference to a parameter's part or an element (`vector3 const &PointA = (*Points)[A];`) fixes the order in which the addresses are computed (0x37780: 1,088 -> 954).
- Limits: `ToMatrix` at most 454 units (441 now; 0x39cd0 expands it twice). `growing_array::Reserve` at least 97. `vector3` constructor between 52 and 88.
  `transform()` 0x1df40 breaks at 117, 0x3a3d0 at 125.

### 0x37780 (4 of 1,710 bytes, body complete)
- Needed: references to the three points and the three normals in the order A, B, C before Position; `(real32)(1.0f - U - V)`; the handle copied field by field (`Granny`, `Sequence`);
  one more small inline call after the division of the normal. Without that call operator/ has a pool of 92 units and expands operator* (90). STRONG that it exists.
  HYPOTHESIS that it is the comparison of two records (`IsFurther`): 12 other places give the same code.
- Left: at the end of the loop over the triangles the original reloads edi, ebx, ebp; ours edi, ebp, ebx. NEGATIVE: about 300 spellings (pairs of 19 changes of locals and references, 9 forms of the comparison).

### Open, body complete, cause
- 0x2ba00 GetMotion: `transform()` is called for Start and Stop, but `Inverse(transform)` is expanded behind them. Needs transform() <= 116 while Inverse has >= 122. NEGATIVE: every set of sizes that keeps the strict users.
- 0x2c770 ReadBones: `~owner_node` without locals (45 units) and `T *Place = To;` in ConstructAt give all calls; then one stack slot is missing. Neither may stay: the first breaks 0x18db0, 0x19890,
  0x19ff0, 0x1ae90, the second 0x2d2e0.
- 0x2caf0 ReadFile: inlining of array<motion *>::Allocate; best trial 340 bytes, 1,200 spellings.
- 0x15600 Attach: the parts for the root bone stand in an inline helper whose pool is 451-487 units; no text found, best trial about 590 bytes.
- 0x2b7a0 (7), 0x1ee70 (2, order of M[J][I] and M[I][J], 850 spellings), 0xf860 (1 byte of the unwinding code, 1,000 spellings).
- collection::Release 0x18a60, 0x19580, 0x19e40 (69 each) and ~lock/~read_lock 0x19060, 0x19220, 0x19b50, 0x1a180, 0x1a310 (42 each): only the registers of `this` and the second list are exchanged. 12,000 spellings NEGATIVE.

## Facts from GR19

Equal since the sections before were written: 0x274f0, 0x27df0, 0x2ce60, 0x3a070, 0x3a3d0, 0x3a670, 0x26020, 0x28b90, 0x2a050, 0x1b970, 0x1bc40, 0x1bf60, 0x1c410, 0x11a30, 0x14c60.

### The small vector types are templates (STRONG)
- PROVEN by experiment: cl 12 writes the body of an ordinary inline function directly behind its first user; only instances of templates (and bodies defined after the use)
  come behind the last function of the unit. No compiler option changes this.
- In the original the bodies of the vector3, quaternion and matrix3 functions stand behind the last function of their units (bone_binding, matrix_multiply, rst_controller,
  skeleton_reader). So `tvector3<T>`, `tvector4<T>`, `tquaternion<T>`, `tmatrix3<T>` with typedefs. 49 names changed (config/renames.json).
- Consequence: a body compiled earlier is known not to throw, and the unwinding state round `new mesh_point[]` in later functions disappears. That made ReadComponent 0x135f0
  and ReadShape 0x11a30 equal in one unit.
- HYPOTHESIS: operator+ and operator* of the quaternion (0x27fc0, 0x28010), the constructor of transform 0x2d160 and Conjugate 0x2d530 stand late in the original too.

### What moves operands and slots of the FPU code
All of these change no value and no size. Each was the last step of an accepted function.
- Parentheses round a whole sum of products, and a result in a local variable of its own: 0x1b970, 0x1bc40, 0x1bf60, 0x274f0.
- `X = X + Y` instead of `X += Y`: 0x274f0. In 0x2aa80 `+=` is the nearer one.
- A named reference to an element or member (`real32 const &Low = From[Axis]`): 0x11a30.
- A `real64` local for a scale that is made from floats, with `(real32)Scale` at its uses: 0x27df0 (`NormalizeFast` in vector_types.h). A `real64` sum before the constants is
  NEGATIVE: it turns the constants into doubles.
- The TYPE of the pointers of a product (`vector3 *` for rows or `real32 *`) decides registers and size: 0x278d0 went from 672 to 701 bytes, 0x2aa80 from 859 to 856.
  The order of terms and factors in the text of such a product has no effect (NEGATIVE, all 6 orders and 8 swaps in 0x2aa80 and 0x278d0).

### PROVEN texts (each by strict users)
- `array::operator=`: `GetCount() != Other.GetCount()`, `Allocate(Other.Count, false)`, then a local count for the copy (0x14c60).
- `ReadParts`, a function template for the lists of 0x26020.
- `NormalizeFast(quaternion)`: `SquareLength(Q)` in a function of its own, `real64 Scale = (3.0f - SquareLength(Q)) * 0.5f`.
- ReadShape belongs to the unit of the skeleton reader (one unit makes `Zero` and the bodies agree).

### Open, body in src complete
| function | differs | cause, what is excluded |
|---|---|---|
Another attempt is justified by a new fact about the type or the unit of the helpers, not by more spellings.

## Facts from GR21 (newest: its list of open functions replaces those in the sections before)

Equal now: 0x18a60, 0x19060, 0x19220, 0x19580, 0x19b50, 0x19e40, 0x1a180, 0x1a310, 0x2c770, 0x2caf0, 0x2ba00, 0x15600, 0x2b7a0, 0xf860.

### Order in which cl 12 writes bodies (PROVEN by own test units)
- Ordinary inline functions and implicit members: directly behind the first function that needs them out of line.
- Instances of templates: behind the last function of the unit, in passes. Pass 1 holds what ordinary code or an explicit instantiation refers to, pass 2 what only
  bodies of pass 1 refer to, and so on. Within a pass by entity: a class instance at the place where the class was completed, a function template at its first use;
  within a class in the order of the declarations. `??_E`/`??_G` stand behind their pass. An explicit instantiation writes the non-inline members in class order.
- Whether a member is defined in the class or behind it changed no byte of code here. A copy kept by the linker's folding is weak evidence for an order.

### Templates (STRONG, by that order)
- `ttransform<T>` with Conjugate, Inverse and Multiply; operator+ and operator* of the quaternion (0x27fc0, 0x28010).
- ConstructAt and DestroyAt are static members of growing_array: they stand in pairs with Reserve (0x13de0/0x13f30, 0x14020/0x14150, 0x143b0/0x144f0, 0x14540/0x14680,
  0x14800/0x14950, 0x2d1b0/0x2d2e0, 0x2d3a0/0x2d4e0).
- The collections are explicit instantiations for each type. Order of the members: Add, GetCount, GetFirst, Hold(reference), Hold(counted), Release, GetUnusedCount, GetUnused,
  Delete, Restore, constructor, destructor, Move.
- `key_list` and `list<T>` are one template: `rst_track : list<rst_key>`. All users are strict with it. key_list.h is deleted.
- Seen in the order, not applied (no code depends on it): skeleton.h before mesh.h, owned_pointer::Exchange before the destructor, `~splay_tree` and `~owner_list` implicit.

### What solved the functions (each tested against all users)
- 0x18a60, 0x19580, 0x19e40, 0x19060, 0x19220, 0x19b50, 0x1a180, 0x1a310: `operator++() { return *this = iterator(Node->Next); }` of the owner_list iterator.
- 0x2c770: `T const &Source = From; new (To) T(Source);` in growing_array::ConstructAt, with the common list<T>.
- 0x2caf0: the common list<T>; the assignment of the opened motion stands in the condition; `Numbers` of section_0b01 is read directly.
- 0x2ba00, 0x15600: a small inline function round `transform()` (`IdentityTransform`, STRONG from the budget; the name is ours). 0x15600 also needs `skeleton::GetRoot()`
  (HYPOTHESIS from the budget); SetPosition 0x159e0 must keep `GetBone(RootIndex)`.
- 0x2b7a0: the second test of After stands behind the wrap, not in an else. Behaviour is the same.
- 0xf860: `array::Resize` has no local for the count of the copy. STRONG: the unwinding code of 0xf860 holds a stale slot number, 0x64 without the local and 0x6c with it.
  Without the local Resize must still have a size of about 240-242, because pose::pose 0x2ee20 changes at 238: `&Data[0]` or `&NewData[0]` gives that (HYPOTHESIS which one).
  With it ReadShape 0x11a30 is equal without its two reference locals.
- Method: the inliner tests a site against the remaining budget (max(1000, 2S)), and the pool of a nested site is the rest divided by the sites left. The calls that the
  original keeps therefore count the small inline layers that the source must have.
- Method: a wrong stale slot number in unwinding code tells the number of locals of an inlined function, even when the code is equal.

### Open, cause measured
| function | differs | cause, what is excluded |
|---|---|---|
| 0x37780 | 4 | order of the reloads at the end of the loop: original edi, ebx, ebp. 208 more combinations NEGATIVE |

## The session class (0x31c60-0x3c280)

All names are ours (inferred) unless said otherwise.

- PROVEN The layout of `session` is the one in `session.h`; constructor 0x38540 and destructor 0x38c90 agree with it.
- PROVEN `list_node` has one constructor (predecessor, value); it serves both forms of `Insert` (0x3b000 strict).
- PROVEN 0x31c60-0x31ec0 are 17 pairs of static initialisers of the session unit, in the order of `granny_types.h`,
  `geometry_constants.h` and the two vectors 0x76f18 / 0x76f30. The first vector takes its values from the inline function
  `Largest(real32)` (loaded through the FPU), the second is its negative.
- PROVEN The threshold of the animation parameters (0x35200) and of the ray length (0x37780) is the double 1e-05 at 0x60328.
- PROVEN `LockSequenceForRayIntersection` leaves the word +0x1c of the record alone; `GetNextIntersection` sets both pointers.
- PROVEN (submitted by GR10) The node of the splay tree holds key and value as a pair with its own constructor: Set 0x31ac0 becomes strict, 28 other
  spellings do not.

### How inline sizes decide here

- A site inside an expanded callee gets (left - S(callee)) / (sites left in the caller). A call in the original next to an expanded
  use of the same function therefore means: this use sits in a small wrapper. Examples: `Length(vector3)` around `Dot`,
  `Scale * Vector` around `Vector * Scale`, `/=` and `/` around the products (0x37780).
- Accessors count as sites: `Entry->GetObject()` and `Absolute()` in GetBoneState, `GetField64()` / `GetField68()` of the texture
  in LockNextRenderingState.
- Test and removal are one method with a bool result (`Take`, `TakeFirst`); a separate test of the count is NEGATIVE.
- `return Call.End(GrannyOK);` in every `case` keeps the jump table aligned (0x35200).

### Not equal yet (all bodies complete)

| Function | State | What decides |
|---|---|---|
| LockSequenceForRayIntersection 0x37780 | 4 of 1710 | reload order of two registers, see "Facts from GR17" |

The trials used padded headers in build/x only; nothing of them is in src.

NEGATIVE: an iterator used directly in AddHandle (140-153 units), if/else around Free, early return, step functions that return the
step; for GetBoneState other places of `Present`, a local for the parent, other orders of the two box vectors.

## Facts from G7 (rst_controller)
Class name RTTI, vtable 0x5fe84; all other names ours. Layout PROVEN by strict constructor 0x2c2e0 and destructor 0x2c3c0, 0x60 bytes:
`Duration` real64 0x08, `Tracks` growing_array<rst_track> 0x10 (file of the old kind), `Names` growing_array<string> 0x1c (bone count = its count),
`Motions` array<motion *> 0x28 (file of the new kind), `Origin` vector3 0x30, `Axes` matrix3 0x3c.
`rst_track` 0x50: a list of `rst_key` {Time real32, transform} (node 0x4c), sorted by time. The list has a copy constructor `*this = Other`, so it is its
own class here (key_list.h). HYPOTHESIS: it is owner_list with a copy constructor and operator= (request to the owner of owner_list.h: add them there).
Files: Load 0x2c4e0 takes a file system, a name and the motion handler. A first entry of type 0xca5e0100 is the old kind (sections 0200 texts, 0400 bone
count, 0500 bone name, 0501 key: time, bone, position, quaternion, 3x3 scale); else a granny_file read with flags 0x40e, motions from section_1200 part 1.
`motion::Sample` takes (real64, bool Loop, transform &): the bool is passed on without extension (renames.json).

Proven patterns:
- `bool Result = false; if (X) { ...; Result = true; } return Result;` and early `return true` give other code (0x2c080).
- `Found = Insert(..); (*Found).Time = Time; } return *Found;` gives `mov [eax+8]; add eax,8` and two epilogues (0x2b640).
- A copy constructor that calls operator= is one inline layer: the default value of the list head is then still expanded (0x2d2e0).
- A reader of a list expanded into its caller is a template with `(source, array, First, Wanted)`, the same text as ReadList (0x10a00 STRICT).
- Empty destructors visible in front of a function remove the unwinding of its `new T[n]`: define them behind it (section_1200.cpp).

## Facts from the exports

- All exports: `entrance` object, `call_log_entry Call(Log, "Name")`, `if (Call.IsDetailed())` with one Argument per parameter, try { [IsPointer of inputs used for the key]; lookup with
  splay_tree::Get; mismatched handles (10), flags (8), index (7), pointers (5); store of the handle into the output; return Session->Method(...) } catch (...) { return Call.End(1); }.
- `match.py granny FILE` without `--profile granny` uses the dll profile: all exports then look wrong.
- Handle copy compared with a second handle: `granny Granny = X.Granny;` before the lookup. A bool passed to a uint32 parameter: `V ? true : false` (setne + and 0xff).
- Original behaviour: GrannySetControlUserData and GrannySetPoseUserData call the getter with the address of the value; nothing is stored.
- `GrannySetControlUserData` and `GrannySetPoseUserData` checked in the original: the calls at 0xdfc0 and 0xe430 go to 0x32f90 and 0x33e60, as those of the getters do.

## Facts from the leftovers

- A unit with 6 pairs of initialisers must not pull `vector_types.h` (which brings geometry_constants.h): a forward declaration `struct vector3;` and plain `real32 [3]` members are enough (section_0c00.h). `weight_word` is now in `weight_word.h`,
  `texture_map` in `texture_map.h`. This placed the 12 initialisers of 0xf010, 0x24ff0, 0x25a10, 0x296a0. The match of the functions of those files was unchanged.
- EH handler stubs and funclets are never listed in config/accepted.json (0 of 322): they are checked with their owner. 204 of the 255 "open" thunks behind 0x50000 belong to strict functions.

## The Bink decoder linked into granny.dll (packages B1, B2)

**Units** (all names are ours):
- `src/granny/bink/bink_texture_handler.cpp` 0x3c280-0x3c6d0, profile `granny`, `-GR-` (PROVEN: strict; the original class has no RTTI). The memory functions
  0x3c370/0x3c3f0 stand between the initialisers of the file and the class, so they are in the same object (STRONG); `rad_memory.c` is gone.
- `src/granny/bink/bink_decode.c` 0x3c6f0-0x3e7f0, profile `bink` (sp4 `-O2 -G6`, PROVEN by strict functions).
- `src/granny/bink/fft.c` 0x3e810-0x3f070 and `fft_butterflies.c` 0x3f380-0x42010, profile `bink` (PROVEN). The boundary between the two is STRONG only.
  The transform has the shape of a well-known free package (HYPOTHESIS, from memory; nothing was copied, all code was written from the disassembly).

**Proven patterns:** a tail call of a function to itself becomes a loop (transform_recursive is written recursively); float copies `a[i] = a[j]` in the
reorder functions need every source in a local first (x0r = a[..]), then the stores; a butterfly function matches when written as load sums into x0r..x3i,
store, rotate through x0r/x0i; declaring locals inside the innermost block changes register allocation (bink_decode_frame, feed_sound).

**Inline assembly of the original:** `multiply_divide` (mul with div of the 64-bit product) in `bink_assembly.h`; `lock_increment` and `lock_decrement` in `src/granny/lock_counter.h`,
used by Granny's own code too (evidence and sites: `config/assembly.json`). The file reader uses them at 0x468d0 (mul/div) and 0x46570, 0x46960, 0x469c0, 0x46a40, 0x46aa0 (lock).
A constant or a value that is written to the stack and read back at once, in a function that has a frame pointer without need, is their sign.

**For B3 and B4:** names and offsets of the file reader (`struct bink_io`) are in `bink_internal.h` with their evidence: the reader is 0x464b0-0x46c30
(open 0x464b0, header 0x46570, frame 0x46620, round 0x46960, set buffer 0x469c0, close 0x46a40, read ahead 0x46aa0, throttle 0x468d0: it sleeps so that
reads do not exceed bytes_per_second). The reader has no `volatile` proof for read_error and the time sums yet: check there. The rest of the transform
(0x42710 transform_8, 0x42940, 0x42bb0, 0x42c60, 0x42d10, 0x42d40, 0x42e00) is bound by name in config/symbols_granny.json and follows
transform_16 in style; `real_transform` 0x3e810 is used from 0x43830.

**Limit of the checker:** `??1bink_texture_handler` and `??_Gtexture_handler` compare as MISMATCH because with `-GR-` our unit emits a base vtable without
RTTI; both are duplicates of functions placed elsewhere.

## The first half of the Bink picture and sound decoder

- A unit of which the game reaches no own function still has its header initialisers in the lower bound (0x11070: 12, 0x1f280: 30). Without a first function they cannot be placed by position: unit_11070.cpp,
  unit_1f280.cpp contain only the includes, the initialisers are bound by hand (config/symbols_granny_GR15.json). 0x1f490-0x1fc80 (growing array of 128-byte elements) is not in the scope:
  only 0x1ff00 calls 0x1f490, and nothing reached leads there (HYPOTHESIS: ik_affector).
- Bink units: 0x3e810-0x42ec0 transform (fft.c, fft_butterflies.c, fft_small.c), 0x42ec0-0x435b0 audio (sound_decompress.c), 0x435b0-0x454b0 bundles and planes (expand.c).
- Audio decompressor 0x2688 bytes + samples + work buffer: size 0, scale 4, overlap 8, work 0x0c, samples 0x10, first 0x14, bands 0x18, limits 0x1c, ip 0x84, w 0x484, last samples 0x2484.
- Video bundle 0x30 bytes: read 0, end 4, element bits 8, sign bit 0x0c, 16 symbols 0x10, code bits 0x20, code table 0x24, length bits 0x28, data 0x2c. Bit stream: next, start, bits, count.
  16 code tables at 0x607f8 (pointers 0x6fd98, lengths 0x60bd0), runs 4, 8, 12, 32 at 0x60be0, scan patterns 16 x 64 at 0x603f0, pixel masks 0x60be4, 0x60c24, 0x60c64, 0x60c74.
  There are 8 zero bytes behind the last code table: it is declared with 136 entries in expand.c (HYPOTHESIS).
- Proven patterns (bink profile): a test `if (table[i] >= limit) break;` with `half = size >> 1` assigned before the other uses of size; `value = (float)unsigned; value = (float)(value * table[..])` gives the
  registers of 0x43490; `if (n > 0) { p = ...; for (...) }` puts the load of p behind the guard (0x42fe0). A multiplication by 0x7fffffff before `shl 1` is `a * 2 - b * 2` with unsigned values.
- Genuine inline assembly: `convert_samples` 0x434d0 (in src, evidence in `config/assembly.json`) and the block copies in 0x43830 (`mov ebp, [ebp+0x18]` at 0x43b11 overwrites the
  frame pointer; six places, 0x43b07-0x44564). C versions for the 64-bit port: `near/bink/convert_samples.c`, `near/bink/expand_plane.c`.
- `fistp` gives the smallest integer for NaN and for values out of range, so such samples become -32768. The copies load two rows before they store them: that matters where source and target overlap.

## The Bink file reader, bundle readers and blitters (package B4)
- `src/granny/bink/bink_file.c` 0x46400-0x46c08 (profile `bink`, PROVEN). `struct bink_io` (bink_internal.h): all private fields and the timing fields are
  `volatile` except most_buffered; each removal loses a strict function. Pattern: one DWORD reused for "used" and "remaining"; the second memcpy stands in both branches.
- `src/granny/bink/bink_blit.c`: wrappers 0x47830, 0x48000, 0x48610, 0x48670, 0x48bf0, 0x48c40 call draw_picture 0x47880 with a table; 0x47cc0 sets the
  routines. `struct blit_table` (bink_blit.h, 0x64 bytes). The descriptor tables 0x6fde8-0x6fff0 are extern: they hold pointers to MASM routines.
- Video readers: `bink_expand.h` holds struct bundle, bit_stream, color_trees. Residue (0x49660) and coefficients (0x48c90) keep a list of bytes
  (place << 2 | kind) that grows both ways from the middle of an array; blocks of both are read in one fixed order, the same for both (in the drafts).
- IDCT 0x49ee0: whole numbers, factors 2896, 3784, -5352, 2217 (>> 11), rounding + 0x7f >> 8; tables 0x60fc8 (and 0x62fc8 for blocks of motion), 64 ints per quantizer.

Origin (evidence level STRONG unless marked)
- 0x46400-0x46aa0 file reader: C with the approved inline asm (lock inc/dec, mul/div). PROVEN: all nine strict.
- 0x454b0-0x45e70, 0x47880, 0x47cc0, the six blitter wrappers, 0x48c90, 0x49660, 0x49ba0, 0x49ee0, 0x4a2a0, 0x4a2d0, 0x4a300, 0x4a770: compiler C
  (no MMX, compiler frames and jump tables; 0x49640-0x49660 is the two jump tables of 0x48c90). Strict among them: 0x47cc0, wrappers, 0x4a2a0, 0x4a2d0.
- 0x46c30: compiler C (table builder; __ftol-free integer code, compiler frame).
- 0x460d0: C with inline asm: `cld`, `rep stosd` + `rep stosw` with the count saved in bl, operands in frame slots, in a function with a frame pointer
  (the only one among the bundle readers).
- 0x47300: C with __try and inline `rdtsc`, STRICT (filter 0x47344 and handler 0x4734a belong to it; the census joins such parts through the scope table). 0x47cb0 `emms; ret`, 0x47f00, 0x47f50 (rdtsc):
  C with inline asm; they lie between C functions of the blitter.
- 0x4ff30 (has MMX): a MASM file, STRICT as src/granny/bink/has_mmx.asm. Proof: tools/masm.py. The object goes on behind the last ret with the text "Bink / Copyright (C) 1998-1999 RAD Game Tools" (0x4ff6d, 58 bytes); the file has it too.

#### State and findings of GR18 (all bodies are in src), VC6 SP4 -O2 -G6
- `-Oa` is the switch of fft.c, bink_residue.c, expand.c, expand_plane.c, bink_read.c, bink_coefficients.c and bink_idct.c (PROVEN by the bytes; `-Ow` gives the same code everywhere tested). Not of bink_decode.c and the blit unit.
- Stack slots go by weight, and the weight is the number of references in the text. Block-scoped locals in every `case` give all slots of expand_plane; function-wide variables do not. Homes of parameters are reused for locals.
- The number of block-scoped symbols in front of a place changes the order of operands (expand_plane, case 8: exact after `bit` was dropped).
- `x << 2` and `x * 4` are different expressions for the common subexpression search.
- `8 x 8` rows: `next_row = row + pitch` stands between reading the pattern and the stores.
- SEH: VC6 copies the epilogue into the `__try` path only for the first function of a unit. test_time_stamp alone gives 124 bytes, behind blit_46c30 in the same unit the 106 of the original. So 0x46c30 and 0x47300 are one unit (STRONG).
- .rdata: scan_patterns 0x603f0, codes_* 0x607f8 and the masks 0x60be4 stand together; the bit tables 0x60ca0-0x60fc8 are behind the SEH record 0x60c88, so in another unit. symbol_lengths and symbol_codes are read by nothing.
- Behind scan_patterns and codes_15 stand 8 bytes of zero that nothing reads (arrays of 1032 and 136 elements in src; the original declaration is unknown).
- `/FAcs` (cc.build(..., asm=True)) names the variable of each stack slot: the best tool for stack questions.
- Trap: a comparison that masks relocations calls a function equal although it takes the wrong table. The two colours of a doubled pattern block were exchanged that way; only the full check found it.

### Open functions, what is excluded
- 0x3def0 bink_decode_frame, 8 bytes: order of two loads at +0x2f0. Excluded: about 4800 variants, also scopes of all locals and shapes of the wrap branch.
- 0x3c460 GetLayout (5 bytes) and 0x3c510 GetLayoutAs (3 bytes): the register of Height. Excluded: about 10000 variants, functions and declarations in front, 16 switches.

### Assembly
expand_plane 0x43830, read_dc_values 0x460d0 and end_mmx 0x47cb0 are STRICT with their entries in config/assembly.json. The same in C for the port: near/bink/expand_plane.c, near/bink/bink_read.c.

### Proposal: proof for the assembler file(s) 0x4ab90-0x4fe60 and 0x4ff30
| Sign | assembler 0x4ab90-0x4fe60 | Bink C 0x3c280-0x4ab90 | Granny C++ 0x1000-0x3c280 |
|---|---|---|---|
| `lea esp,[esp+0]` with 7 bytes | 46 | 0 | 0 |
| `lea ebx,[ebx+0]` with 6 bytes | 21, all end at a multiple of 16 | 0 | 0 |
| `lea esp,[esp-12]` as frame | 12 | 0 | 0 |
| four `nop` in a row | 0 | yes | yes |
A test could ask: every filler is one of the `align 16` fillers of MASM and ends at a multiple of 16; the frame is made with `lea esp`; no filler of nops. 0x4ff30: `int3` in front as filler, push ds / push es, pushfd / popfd,
cpuid. The Rich header names MASM 6.14.8444 with 9 objects. C:/tools has only 6.15.8803; it gives the bytes of 0x4ff30.
Done for 0x4ff30 with other signs (tools/masm.py). The blitters 0x4ab90-0x4fe60 are not reached by the game and have no such proof: open.

## What the game's own Granny files use (GOG, all 760 .grn files of the archives; PROVEN by reading them)

- Image entries (section 0xca5e0303, 460 in 177 files; three words width, height, encoding, then the pixels; the data begin at 0x1b8 + offset): 450 are empty (encoding 7, the picture is a file of the
  game), 9 are raw 32-bit pixels (8 with encoding 0, one with 1), and **one** is Bink (encoding 4): 8 x 8 pixels, 140 bytes, one frame, `models/e02/world/club_table.grn`. No other encoding occurs.
- So sound, motion between frames and the MMX blitters of the Bink part never run in the game. The one picture is the test for the decoder in the port.

## Avoid
- Names from later Granny versions (2.x) or from memory of the SDK. Only what this file or `skmod` proves counts as original.
- `-Ob2` habits of the game's code: a helper that is called in the original is not `inline` here.
- Trusting the library name `basic_string::~basic_string` at 0x14a0: it is one `ret`, shared by all empty destructors (false hit of `libident.py`).
- Binding a folded function to one class only: 0x1f100, 0x1f130, 0x1f170, 0x29650 serve three list types.

## Checker
The rules that only this module needs are in `tools/match.py` (RTTI word in front of a vtable, also behind the own numbers of the unit in one gap: both parts are compared, the numbers must end exactly at the word, `place_by_unit`), `tools/cc.py` (compiler by profile) and `tools/asmlist.py` (lock prefix); `tools/attacks.py granny` tests them. In the main tree since 2026-12-23, approved by the owner of the project.

## GR21, second round: the same datum reached in two ways

STRICT now (2026-12-23):
- 0x13790 ReadTriangles: the mesh through the local pointer everywhere, no local pointer to the corners: `Mesh->field_38[Index] = (uint16)Value[Index]` in the loop. That alone gives the mesh two registers.
  In the second case `Data.Count` and `*Triangle` are read directly each time; a local copy of the count or of the triangle number is NEGATIVE.
- 0x36fa0 GetBoneState: `matrix_transform const &World = Source->CurrentMatrix;` used for WriteBone and `World.Position`, but `Source->CurrentMatrix.Matrix` for the two uses of the matrix.
  World (or Source->CurrentMatrix) in all places is NEGATIVE, a reference to the position only too.

Nearer:
- 0x47880 draw_picture: 6 of 1059 (was 225). The registers of the loop are solved: `rest` is a variable of the function, `rest = left; left = (~blit_align_mask >> 2) & (left >> 2); rest -= left << 2;`,
  left then counts the runs; `source_x += left * 4;` stands in front of the last blit_part. Left: the original loads from_y and multiplies by from_pitch, ours the other way round
  (0x47988). NEGATIVE: 512 spellings of the two products, a local for the offset, `row` instead of from_y, order of the seven lines around it, type of from_pitch, spelling of its assignment (about 2,400).

Open:
- 0x3c460 / 0x3c510 GetLayout: Height gets edx as in the original as soon as `Layout.Width` and `Layout.Height` are stored before the stride is computed (the order of the raw and S3 handlers) and the stride goes
  through `uint32 &Stride = Layout.Stride`. One difference is then left in 0x3c510: Height is loaded before the product instead of behind the store of Width (13 bytes move, so src keeps the text with 3 bytes).
  In 0x3c460 the same difference (8 bytes) is left with Height and Stride as references. About 9,000 more texts NEGATIVE.
- 0x3def0 bink_decode_frame: 359 more texts of the wrap branch (local start, pointer to sound_write, out reused, casts, write through sound_write first) NEGATIVE.
- Method: tools/evo.py takes no .c unit and is slow for bink_texture_handler.cpp; compiling the whole unit for every text (about 20 to 35 per second) was enough.

## Order of terms: count the variables (2026-12-24)

0x1ee70 ToQuaternion, 0x278d0 transform::Multiply and 0x2aa80 mesh::Deform are strict now. All three had the right instructions with terms or factors in another order, and tens of
thousands of spellings of the product itself had not helped. The rows above that call this NEGATIVE changed the wrong place.

- PROVEN The order depends on how many variables the function has, inline parameters and locals of inlined helpers included, not on the text of the product.
- PROVEN 0x1ee70: one counter `I` for both loops, used again for the largest element. Its number is then below those of J and K.
- PROVEN 0x278d0: three references `AX, AY, AZ` to the first quaternion in `MultiplyNormalized`, as in 0x1e570. Four references to the results give the same bytes, so which one the author wrote is open.
- PROVEN 0x2aa80: `Nowhere` set member by member and names for two parts (`Now`, `Rows`). 51 of 576 combinations give the same bytes; the choice of the names is ours.
- Method: put k unused variables at the start of the function and into every inline helper (diagnosis only, never in src), k = 1 to 8. If one count gives the original order, look for a natural
  spelling with that many names. If none does, search the spellings around the product together with k, then replace the unused variables by names that are used.
- NEGATIVE: 1 to 8 more variables give nothing better in 0x37780 and 0x3c510, nor at the start of 0x47880 and 0x3def0.
- 0x3c510: Height gets ecx because its value and the one of Width are never alive together; the original (edx) needs both alive when registers are given (STRONG, traced with the Processor Pack back end, which
  gives the same 3 bytes).
- The back end of the Processor Pack makes nearly the same code as the one of Granny, so the trace tools for it (`tools/ties.py`, `tools/regs.py`) can be used for a diagnosis here; only a compile with Granny's own compiler counts.
- NEGATIVE: 0x47880 (6 bytes, the original loads from_y before it multiplies by from_pitch): all orders of the five statements of the first branch, all orders of the five declaration lines and 130 forms of
  the two offsets; every one that keeps the size of the function loads from_pitch first. The trace tools do not help: the Processor Pack back end makes other code from this file.

## A local that is a member of a local object (2026-12-24)

- PROVEN (0x30e70 MakeTables, p3shared 0x206a0): the compiler treats a local variable differently when it is a member at a non-zero offset of a local object, that is the second or a later member of a struct or
  element 1 or higher of an array. Such a counter is not turned into a second counter for `-Index` (0x30e70), and such a value takes other scratch registers (0x206a0), although no byte of the object is in memory.
- In 0x30e70 the counter must be that member. First member, a class with a constructor, union, reference and parameters of an inline function do not have the effect.
- In 0x206a0 64 of 324 texts are exact. They share that the byte size of the passes has a name and that two of the three sizes are in one struct or array. The order of the members and which third size joins do not matter.
- What the object was is not known in either case: the bytes prove that there was one, not its type or its names. Ours are marked in the source.
- NEGATIVE: 0x3c510 (3 bytes), about 4,500 texts with Width, Height and Stride as members, references or a chained assignment: Height stays in ecx.

## Small members with a constructor, and mixed access (2026-12-24)

- PROVEN (0x15af0 skeleton(), strict): one small member behind `Meshes` has a constructor of its own. With it the first store of the array (0x60) moves in front of the one to field_5c, as in the original, and the
  budget for inline functions fits without a helper of ours. A constructor on the member at 0x5c moves that store instead. It is open which member it is: the two switches, field_70, field_74 or field_78.
- Method: compile every layout with a listing and look only at the order of the stores. That shows what a constructor in a place does, also when the byte count gets no better.
- PROVEN (0x27650 transform::Blend, strict): the nine sums of Scale do not all have the same form. Some go through `Mix` (reference and a named sum), others stand directly. 168 of the 512 ways to split them are
  exact; about 150 forms that treat all nine alike are not. The first one has to be a `Mix`. Ours: the first row through `Mix`; which split the author had is open.
- NEGATIVE: 0x37780 stays at 4 bytes (2,460 texts with references for some uses of `Mesh`, its binding, the list and the counter).
