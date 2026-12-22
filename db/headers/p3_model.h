#ifndef P3_MODEL_H
#define P3_MODEL_H
#include "p3_types.h"
#include "p3_math.h"

struct pmd_packed_data_t {  // size 0x8, CV 0x12b3
    short pos[3];  // 0x0
    unsigned short normal;  // 0x6
};

struct pmd_animation_t {  // size 0x34, CV 0x12c2
    unsigned long num_frames;  // 0x0
    float animation_time;  // 0x4
    char animation_name[32];  // 0x8
    unsigned long pad0;  // 0x28
    long *frames;  // 0x2c
    float *times;  // 0x30
};

struct pmd_part_t {  // size 0x34, CV 0x15ef
    char name[16];  // 0x0
    unsigned long num_triangles;  // 0x10
    unsigned long num_vertices;  // 0x14
    vec3_t center;  // 0x18
    float radius;  // 0x24
    unsigned long flags;  // 0x28
    unsigned long pad0;  // 0x2c
    rpacket_t *rpacket;  // 0x30
    // compiler generated: pmd_part_t, operator=
};

struct pmd_header_t {  // size 0x58, CV 0x1615
    unsigned long version;  // 0x0
    unsigned long num_parts;  // 0x4
    unsigned long num_frames;  // 0x8
    unsigned long num_animations;  // 0xc
    vec3_t min;  // 0x10
    vec3_t max;  // 0x1c
    vec3_t compresion;  // 0x28
    int user_tags_len;  // 0x34
    float pad0;  // 0x38
    pmd_part_t *parts;  // 0x3c
    pmd_animation_t *animations;  // 0x40
    char *user_tags;  // 0x44
    unsigned short **tri_indices;  // 0x48
    unsigned short **tri_tags;  // 0x4c
    vec2_t **texcoords;  // 0x50
    pmd_packed_data_t **frames;  // 0x54
    // compiler generated: pmd_header_t, operator=
};

class model_inst_t {  // size 0x80, CV 0x162b
public:
    model_inst_t(void);
    ~model_inst_t(void);
    unsigned int num_parts;  // 0x0
    pmd_header_t *model_data;  // 0x4
    c_item_t *model_data_item;  // 0x8
    c_item_t *model_item;  // 0xc
    c_item_t **shaders;  // 0x10
    vec3_t **vertices;  // 0x14
    vec3_t **normals;  // 0x18
    vec3_t *centers;  // 0x1c
    float *radiuses;  // 0x20
    unsigned char *part_visible;  // 0x24
    int active_animation;  // 0x28
    float animation_time;  // 0x2c
    int animation_frames;  // 0x30
    double model_time;  // 0x38
    double last_time;  // 0x40
    int first_idx;  // 0x48
    int second_idx;  // 0x4c
    float lerp_coef;  // 0x50
    unsigned char stopped;  // 0x54
    float time_coef;  // 0x58
    unsigned int flags;  // 0x5c
    int col_triangle[3];  // 0x60
    int col_part;  // 0x6c
    vec2_t col_offset;  // 0x70
    unsigned short col_tag;  // 0x78
    void init(void);
    void compute_lerp_data(void);
    void draw_model(void);
    void draw_model_shaders(c_item_t **, bool);
    void draw_model_culled(vptrlist_t *);
    void draw_model_part(int);
    void draw_model_part_shader(int, c_item_t *, bool);
    void draw_model_part_culled(int, vptrlist_t *);
    void draw(int, int, vptrlist_t *, c_item_t *);
    void set_anim_frame(int);
    void lerp_vertices(int);
    void fill_vertices(int);
    bool collide(const vec3_t &, const vec3_t &, vec3_t *);
    bool collide_fast(const vec3_t &, const vec3_t &);
    bool collide_part(int, const vec3_t &, const vec3_t &, vec3_t *);
    bool collide_part_fast(int, const vec3_t &, const vec3_t &);
    void get_collide_triangle(int *, int *, int *, int *, vec2_t *);
    void get_point(int, int, int, int, const vec2_t &, vec3_t *, vec3_t *);
    unsigned short pmd_get_collide_tri_tag(void);
    const char *pmd_get_user_tag(const char *);
    void set_anim_index(unsigned int);
    void set_anim_index_timed(unsigned int, float);
    void play(unsigned int);
    int find_anim_name(const char *);
    int find_part_name(const char *);
    int get_part_count(void);
    const char *get_anim_name(unsigned int);
    const char *get_part_name(unsigned int);
    // compiler generated: operator=, __vecDelDtor
};

#endif
