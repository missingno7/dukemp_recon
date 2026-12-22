// Entity property records. Types, field and enumerator names: CodeView of pmd.dll. Accessor names: p3shared exports.
#ifndef ENTITY_EVALUE_H
#define ENTITY_EVALUE_H

#ifdef P3SHARED_EXPORTS
#define P3SHARED __declspec(dllexport)
#else
#define P3SHARED __declspec(dllimport)
#endif

typedef unsigned int uint;
struct evalue_def_t;

enum evalue_type_t {
    ET_STRUCT, ET_BASIC, ET_BOOL, ET_INT, ET_UNSIGNED, ET_U32, ET_REAL, ET_POINT, ET_ANGLEPOINT, ET_WAYPOINT, ET_WAYROT, ET_STRING,
    ET_RECT, ET_SOUND, ET_COLOR, ET_ENUM, ET_MUSIC, ET_PMD, ET_PSM, ET_SHADER, ET_FILE, ET_SKIN, ET_SKMOD, ET_DENUM
};

typedef long write_fn(void *, const void *, uint);
typedef long read_fn(void *, void *, uint);

struct evalue_def_t {
    evalue_def_t *next;
    const char *name;
    uint name_hash;
    const void *orig;                   // default value
    evalue_type_t type;
    int type_flags;
    uint evalue_size;
    int max_table_size;                 // -1: not a table
    long offs, offs_flags, offs_table_size;
    evalue_def_t *overrides;
    uint (*get)(const void *, evalue_def_t *, uint, char *, uint);
    bool (*set)(void *, evalue_def_t *, uint, const char *);
    void (*remove)(void *, evalue_def_t *, uint, uint);
    bool (*insert)(void *, evalue_def_t *, uint, uint);
    void (*realloc)(void *, evalue_def_t *, uint);
    bool (*diff_orig)(const void *, evalue_def_t *, uint);
    void (*constr)(void *, evalue_def_t *, uint, uint);
    void (*destr)(void *, evalue_def_t *, uint, uint);
    void (*bstore)(void *, evalue_def_t *, uint, void *, write_fn *);
    void (*brestore)(void *, evalue_def_t *, uint, void *, read_fn *);
    void *extra;                        // ET_ENUM: name/value table, ET_FILE: "extension|directory", ET_DENUM: callback
};

#define ME_ACCESS(T) \
    P3SHARED uint me_##T##_get(const void *, evalue_def_t *, uint, char *, uint); \
    P3SHARED bool me_##T##_set(void *, evalue_def_t *, uint, const char *); \
    P3SHARED bool me_##T##_diff_orig(const void *, evalue_def_t *, uint); \
    P3SHARED void me_##T##_bstore(void *, evalue_def_t *, uint, void *, write_fn *); \
    P3SHARED void me_##T##_brestore(void *, evalue_def_t *, uint, void *, read_fn *);
#define ME_CONSTR(T) P3SHARED void me_##T##_constr(void *, evalue_def_t *, uint, uint);
#define ME_DESTR(T)  P3SHARED void me_##T##_destr(void *, evalue_def_t *, uint, uint);
ME_ACCESS(bool) ME_ACCESS(int) ME_ACCESS(u32) ME_ACCESS(real) ME_ACCESS(point) ME_ACCESS(rect) ME_ACCESS(string) ME_ACCESS(dstring)
ME_CONSTR(gen) ME_CONSTR(string) ME_CONSTR(dstring)
ME_DESTR(gen) ME_DESTR(dstring)
P3SHARED void me_invalid_call();
P3SHARED void me_gen_remove(void *, evalue_def_t *, uint, uint);
P3SHARED bool me_gen_insert(void *, evalue_def_t *, uint, uint);
P3SHARED void me_gen_realloc(void *, evalue_def_t *, uint);

// The ten accessors of a value kind (our macro names; every record in duke_base uses one of these eight sets).
#define ME_OPS(T, C, D) me_##T##_get, me_##T##_set, me_gen_remove, me_gen_insert, me_gen_realloc, me_##T##_diff_orig, me_##C##_constr, me_##D##_destr, me_##T##_bstore, me_##T##_brestore
// ET_STRUCT records only group other records (extra lists their names), so every accessor is the trap function.
#define ME_GROUP (uint (*)(const void *, evalue_def_t *, uint, char *, uint))me_invalid_call, (bool (*)(void *, evalue_def_t *, uint, const char *))me_invalid_call, \
    (void (*)(void *, evalue_def_t *, uint, uint))me_invalid_call, (bool (*)(void *, evalue_def_t *, uint, uint))me_invalid_call, (void (*)(void *, evalue_def_t *, uint))me_invalid_call, \
    (bool (*)(const void *, evalue_def_t *, uint))me_invalid_call, (void (*)(void *, evalue_def_t *, uint, uint))me_invalid_call, (void (*)(void *, evalue_def_t *, uint, uint))me_invalid_call, \
    (void (*)(void *, evalue_def_t *, uint, void *, write_fn *))me_invalid_call, (void (*)(void *, evalue_def_t *, uint, void *, read_fn *))me_invalid_call
#define ME_BOOL    ME_OPS(bool, gen, gen)
#define ME_INT     ME_OPS(int, gen, gen)
#define ME_U32     ME_OPS(u32, gen, gen)
#define ME_REAL    ME_OPS(real, gen, gen)
#define ME_POINT   ME_OPS(point, gen, gen)
#define ME_RECT    ME_OPS(rect, gen, gen)
#define ME_STRING  ME_OPS(string, string, gen)
#define ME_DSTRING ME_OPS(dstring, dstring, dstring)
#endif
