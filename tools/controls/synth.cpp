// Synthetic oracle for REVIEW attacks: every construct the installed probes cannot reach. Compiled and linked with the pinned tools.
#define X __declspec(dllexport)
X void (*hook)(int);                                 // unknown callee, so the compiler must keep the exception handling
X void ext0() { static volatile int n; n++; hook(0); }
X void ext1() { static volatile int n; n += 3; hook(3); }
X void ext2(int) { static volatile int n; n += 7; hook(7); }
float gain = 2.5f;                                   // mutable, initialised
extern "C" X void set_gain(float g) { gain = g; }
extern "C" X float amplify(float x) { return x - gain; }
int start_level = 5;                                 // initialised data
extern "C" X int get_level() { return start_level; }
int lo_limit = 10, hi_limit = 20;                    // two initialised globals
extern "C" X int in_range(int x) { return x > lo_limit && x < hi_limit; }
extern "C" X int pick(int x) { switch (x) { case 0: return 11; case 1: ext0(); return 5; case 2: return 29; case 3: ext1(); return 7; case 4: return 3; case 5: return 41; } return 0; }
struct X res_a { int h; res_a(); ~res_a(); };
struct X res_b { int h; res_b(); ~res_b(); };
struct X res_c { int h; res_c(); ~res_c(); };
res_a::res_a() { h = 1; ext0(); } res_a::~res_a() { h = 0; ext1(); }
res_b::res_b() { h = 2; ext0(); } res_b::~res_b() { h = 9; ext1(); }
res_c::res_c() { h = 1; ext0(); } res_c::~res_c() { h = 0; ext1(); }   // both folded with res_a by the linker
X void guarded(int x) { res_a a; hook(x); { res_b b; hook(1); } hook(2); }
X int caught(int x) { try { hook(x); } catch (int) { ext0(); return 1; } return 0; }
struct shape { virtual int area(); virtual int edges(); virtual int corners(); int v; shape(); };
int shape::area() { ext0(); return v; } int shape::edges() { ext1(); return v + 1; } int shape::corners() { ext2(v); return v + 2; }
shape::shape() { v = 1; }
extern "C" X void shape_init(void *p) { shape s; *(shape *)p = s; ext2(s.edges()); }
typedef void (*handler_t)();
static void on_open() { ext0(); ext0(); } static void on_close() { ext1(); ext1(); }
struct entry_t { const char *name; handler_t fn; int flag; };
static entry_t table[] = { { "open", on_open, 1 }, { "close", on_close, 2 }, { 0, 0, 0 } };
extern "C" X entry_t *get_table() { return table; }
extern "C" X const entry_t *next_entry(int i) { return &table[i + 1]; }
#pragma auto_inline(off)
extern "C" X void plain() { hook(4); hook(4); }
extern "C" X void call_plain() { plain(); hook(8); plain(); }
void leaf() { hook(1); hook(2); }                    // not exported
void mid() { leaf(); hook(6); leaf(); }              // not exported
extern "C" X void top() { mid(); hook(9); mid(); }
