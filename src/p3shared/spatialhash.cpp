// Spatial hash over axis aligned boxes: several grids, each with cells `factor' times larger than the one before. An object is
// entered into every cell it covers, of its own level and of the levels below. File name ours.
#define P3_API __declspec(dllexport)
#define P3_SPATIALHASH_LAYOUT
#include <string.h>
#include <malloc.h>
#include <math.h>
#include <new.h>
#include "p3/p3_list.h"
#include "p3/p3_math.h"
#include "p3/p3_containers.h"
#include "p3/p3_asm.h"
#include "p3/p3_checksum.h"
#include "p3/p3_system.h"
#include "heap.h"
#include "spatialhash.h"

// What the table of objects holds. Names ours.
struct spatialhash_object_t {
	void *key;   // 0x0
	vec3_t min;  // 0x4
	vec3_t max;  // 0x10
	int level;   // 0x1c
};

typedef unsigned long (*hash_func_t)(const void *, unsigned int);

static hash_func_t hash_funcs[] = { crc16, crc14, crc12, crc10, crc8 };
static int hash_bits[] = { 16, 14, 12, 10, 8 };

// One grid: the buckets are runs of one common list, each sorted by key and closed by a NULL entry. Names ours.
class spatialhash_level_t {  // size 0x3c
public:
	float limit;       // 0x0; a box fits if its largest side is at most this many cells
	vec4_t origin;     // 0x4; the fourth value is the scale, 1 / cell size
	float fit_scale;   // 0x14; the same
	hash_func_t hash;  // 0x18
	vptrlist_t list;   // 0x1c
	unsigned int size;           // 0x30
	vptrlist_t::node_t **table;  // 0x34
	int index;                   // 0x38

	spatialhash_level_t(bmem_manager *mm, float cell_size, float max_cells, int level, int hash_kind);
	~spatialhash_level_t();
	void clear();
	bool fits(vec3_t min, vec3_t max);
	void insert(const vec3_t *min, const vec3_t *max, spatialhash_object_t *obj);
	void remove(const vec3_t *min, const vec3_t *max, spatialhash_object_t *obj);
	void update(const vec3_t *min, const vec3_t *max, const vec3_t *old_min, const vec3_t *old_max, spatialhash_object_t *obj);
	void query(const vec3_t *min, const vec3_t *max, vptrlist_t *result, bool check_level);

	void get_cell(int *cell, const vec3_t &v)
	{
		const float *o = origin.dp();
		const float *p = v.dp();
		float t;
		t = (o[0] + p[0]) * o[3];
		cell[0] = round_int(t);
		t = (o[1] + p[1]) * o[3];
		cell[1] = round_int(t);
		t = (o[2] + p[2]) * o[3];
		cell[2] = round_int(t);
	}

	void insert_cell(unsigned int h, spatialhash_object_t *obj)
	{
		if (!table[h]) {
			table[h] = list.append(NULL);
			table[h] = list.insert(table[h], obj);
			return;
		}
		vptrlist_t::node_t *node = table[h];
		do {
			spatialhash_object_t *other = (spatialhash_object_t *)vptrlist_t::get_ptr(node);
			if (other->key > obj->key)
				break;
			if (other->key == obj->key)
				return;
			node = list.get_next(node);
		} while (vptrlist_t::get_ptr(node));
		if (node == table[h])
			table[h] = list.insert(node, obj);
		else
			list.insert(node, obj);
	}

	void remove_cell(unsigned int h, spatialhash_object_t *obj)
	{
		vptrlist_t::node_t *head = table[h];
		if (!head)
			return;
		vptrlist_t::node_t *node = table[h];
		void *key = obj->key;
		do {
			spatialhash_object_t *other = (spatialhash_object_t *)vptrlist_t::get_ptr(node);
			if (other->key > key)
				return;
			if (other->key == key) {
				if (head == node)
					table[h] = list.get_next(node);
				if (!vptrlist_t::get_ptr(table[h])) {
					list.remove_pos(table[h]);
					table[h] = NULL;
				}
				list.remove_pos(node);
				return;
			}
			node = list.get_next(node);
		} while (vptrlist_t::get_ptr(node));
	}
};

spatialhash_level_t::spatialhash_level_t(bmem_manager *mm, float cell_size, float max_cells, int level, int hash_kind)
{
	index = level;
	hash = hash_funcs[hash_kind];
	origin.set(0.0f, 0.0f, 0.0f, 1.0f / cell_size);
	fit_scale = 1.0f / cell_size;
	limit = max_cells;
	size = 1 << hash_bits[hash_kind];
	table = (vptrlist_t::node_t **)mem_sys_alloc(size * sizeof(*table));
	for (unsigned int i = 0; i < size; i++)
		table[i] = NULL;
	list.init_mm(mm);
}

spatialhash_level_t::~spatialhash_level_t()
{
	clear();
	if (table) {
		mem_sys_free(table);
		table = NULL;
	}
}

void spatialhash_level_t::clear()
{
	list.remove_all();
	for (unsigned int i = 0; i < size; i++)
		table[i] = NULL;
}

bool spatialhash_level_t::fits(vec3_t min, vec3_t max)
{
	max -= min;
	return v_max(max[0], v_max(max[1], max[2])) * fit_scale <= limit;
}

void spatialhash_level_t::insert(const vec3_t *min, const vec3_t *max, spatialhash_object_t *obj)
{
	int cell0[3], cell1[3];
	get_cell(cell0, *min);
	get_cell(cell1, *max);
	for (int x = cell0[0]; x <= cell1[0]; x++) {
		for (int y = cell0[1]; y <= cell1[1]; y++) {
			for (int z = cell0[2]; z <= cell1[2]; z++) {
				int cell[3];
				cell[0] = x;
				cell[1] = y;
				cell[2] = z;
				insert_cell(hash(cell, sizeof(cell)), obj);
			}
		}
	}
}

void spatialhash_level_t::remove(const vec3_t *min, const vec3_t *max, spatialhash_object_t *obj)
{
	int cell0[3], cell1[3];
	get_cell(cell0, *min);
	get_cell(cell1, *max);
	for (int x = cell0[0]; x <= cell1[0]; x++) {
		for (int y = cell0[1]; y <= cell1[1]; y++) {
			for (int z = cell0[2]; z <= cell1[2]; z++) {
				int cell[3];
				cell[0] = x;
				cell[1] = y;
				cell[2] = z;
				remove_cell(hash(cell, sizeof(cell)), obj);
			}
		}
	}
}

// The second loop walks the cells of the new box again, so that it never removes anything: the original does the same.
static inline bool outside(int x, int y, int z, const int *lo, const int *hi)
{
	return x < lo[0] || x > hi[0] || y < lo[1] || y > hi[1] || z < lo[2] || z > hi[2];
}

void spatialhash_level_t::update(const vec3_t *min, const vec3_t *max, const vec3_t *old_min, const vec3_t *old_max, spatialhash_object_t *obj)
{
	bool changed = false;
	int cell0[3], cell1[3], old0[3], old1[3];
	get_cell(cell0, *min);
	get_cell(cell1, *max);
	get_cell(old0, *old_min);
	get_cell(old1, *old_max);
	for (int i = 0; i < 3 && !changed; i++)
		changed = (cell1[i] != old1[i]) | (cell0[i] != old0[i]);
	if (!changed)
		return;
	int x, y, z;
	for (x = cell0[0]; x <= cell1[0]; x++) {
		for (y = cell0[1]; y <= cell1[1]; y++) {
			for (z = cell0[2]; z <= cell1[2]; z++) {
				if (outside(x, y, z, old0, old1)) {
					int cell[3];
					cell[0] = x;
					cell[1] = y;
					cell[2] = z;
					insert_cell(hash(cell, sizeof(cell)), obj);
				}
			}
		}
	}
	for (x = cell0[0]; x <= cell1[0]; x++) {
		for (int y2 = cell0[1]; y2 <= cell1[1]; y2++) {
			for (z = cell0[2]; z <= cell1[2]; z++) {
				if (outside(x, y2, z, cell0, cell1)) {
					int cell[3];
					cell[0] = x;
					cell[1] = y2;
					cell[2] = z;
					remove_cell(hash(cell, sizeof(cell)), obj);
				}
			}
		}
	}
}

// Does not match yet (0x25270, 51 bytes).
void spatialhash_level_t::query(const vec3_t *min, const vec3_t *max, vptrlist_t *result, bool check_level)
{
	int cell0[3], cell1[3];
	get_cell(cell0, *min);
	get_cell(cell1, *max);
	for (int x = cell0[0]; x <= cell1[0]; x++) {
		for (int y = cell0[1]; y <= cell1[1]; y++) {
			for (int z = cell0[2]; z <= cell1[2]; z++) {
				int cell[3];
				cell[0] = x;
				cell[1] = y;
				cell[2] = z;
				vptrlist_t::node_t *node = table[hash(cell, sizeof(cell))];
				if (!node)
					continue;
				if (result->get_count()) {
					vptrlist_t::node_t *pos = result->get_first();
					do {
						if (!check_level || ((spatialhash_object_t *)vptrlist_t::get_ptr(node))->level == index) {
							spatialhash_object_t *obj = (spatialhash_object_t *)vptrlist_t::get_ptr(node);
							if (obj->key < vptrlist_t::get_ptr(pos)) {
								vec3_t obj_min, obj_max;
								obj_min = obj->min;
								obj_max = obj->max;
								if (!(obj_min[0] > (*max)[0] || obj_min[2] > (*max)[2] || obj_max[0] < (*min)[0]
										|| obj_max[2] < (*min)[2] || obj_min[1] > (*max)[1] || obj_max[1] < (*min)[1]))
									result->insert(pos, obj->key);
							} else if (obj->key > vptrlist_t::get_ptr(pos)) {
								pos = result->get_next(pos);
								continue;
							}
						}
						node = list.get_next(node);
					} while (pos && vptrlist_t::get_ptr(node));
					while (vptrlist_t::get_ptr(node)) {
						result->append(((spatialhash_object_t *)vptrlist_t::get_ptr(node))->key);
						node = list.get_next(node);
					}
				} else {
					do {
						if (!check_level || ((spatialhash_object_t *)vptrlist_t::get_ptr(node))->level == index)
							result->append(((spatialhash_object_t *)vptrlist_t::get_ptr(node))->key);
						node = list.get_next(node);
					} while (vptrlist_t::get_ptr(node));
				}
			}
		}
	}
}

static bmem_manager node_mm;
static bmem_manager object_mm;

static inline void init_node_mm()
{
	static bool ready;
	if (!ready) {
		vptrlist_t::init_mm_only(16, &node_mm);
		ready = true;
	}
}

static inline void init_object_mm()
{
	static bool ready;
	if (!ready) {
		vdatalist_t::init_mm_only(sizeof(spatialhash_object_t), 16, &object_mm);
		ready = true;
	}
}

spatialhash_t::spatialhash_t(float cell_size, float factor, unsigned int count, float max_cells)
{
	unsigned int n = count % 5;
	float *sizes = (float *)_alloca((n + 1) * sizeof(float));
	sizes[n] = -1.0f;
	float size = cell_size;
	for (int i = n - 1; i >= 0; i--) {
		sizes[i] = size;
		size *= factor;
	}
	init(sizes, max_cells);
}

spatialhash_t::spatialhash_t(float *sizes, float max_cells)
{
	init(sizes, max_cells);
}

void spatialhash_t::init(float *sizes, float max_cells)
{
	unsigned int n;
	for (n = 0; sizes[n] > 0.0f; n++)
		;
	n %= 5;
	init_node_mm();
	init_object_mm();
	for (unsigned int j = 0; j < 0x1000; j++)
		table[j] = NULL;
	level_count = n;
	objects.init_mm(&object_mm);
	result.init_mm(&node_mm);
	levels = (spatialhash_level_t *)mem_sys_alloc(n * sizeof(spatialhash_level_t));
	for (unsigned int i = 0; i < level_count; i++)
		new (levels + i) spatialhash_level_t(&node_mm, sizes[i], max_cells, i, level_count - i - 1);
}

spatialhash_t::~spatialhash_t()
{
	clear();
	result.remove_all();
	for (unsigned int i = 0; i < level_count; i++)
		levels[i].~spatialhash_level_t();
	if (levels) {
		mem_sys_free(levels);
		levels = NULL;
	}
}

void spatialhash_t::clear()
{
	objects.remove_all();
	for (unsigned int i = 0; i < level_count; i++)
		levels[i].clear();
	for (unsigned int j = 0; j < 0x1000; j++)
		table[j] = NULL;
}

vdatalist_t::node_t *spatialhash_t::find(void *key)
{
	unsigned int h = crc12(&key, sizeof(key));
	vdatalist_t::node_t *node = table[h];
	while (node) {
		spatialhash_object_t *obj = (spatialhash_object_t *)objects.get_data(node);
		if (obj->key == key)
			return node;
		if (crc12(&obj->key, sizeof(obj->key)) != h)
			break;
		node = objects.get_next(node);
	}
	return NULL;
}

vdatalist_t::node_t *spatialhash_t::add(void *key)
{
	unsigned int h = crc12(&key, sizeof(key));
	table[h] = objects.insert(table[h]);
	((spatialhash_object_t *)objects.get_data(table[h]))->key = key;
	return table[h];
}

void spatialhash_t::erase(vdatalist_t::node_t *node)
{
	spatialhash_object_t *obj = (spatialhash_object_t *)objects.get_data(node);
	unsigned int h = crc12(&obj->key, sizeof(obj->key));
	if (table[h] == node)
		table[h] = objects.get_next(node);
	objects.remove_pos(node);
}

void spatialhash_t::insert(vec3_t min, vec3_t max, void *key)
{
	spatialhash_object_t *obj = (spatialhash_object_t *)objects.get_data(add(key));
	obj->min = min;
	obj->min.minimum(max);
	obj->max = min;
	obj->max.maximum(max);
	int i;
	for (i = level_count - 1; i; i--) {
		if (levels[i].fits(obj->min, obj->max))
			break;
	}
	obj->level = i;
	for (; i >= 0; i--)
		levels[i].insert(&obj->min, &obj->max, obj);
}

bool spatialhash_t::remove(void *key)
{
	vdatalist_t::node_t *node = find(key);
	if (!node)
		return false;
	spatialhash_object_t *obj = (spatialhash_object_t *)objects.get_data(node);
	for (int i = obj->level; i >= 0; i--)
		levels[i].remove(&obj->min, &obj->max, obj);
	erase(node);
	return true;
}

static inline float square(float x)
{
	return x * x;
}

// Zero if the box of the object did not change.
static inline float moved(const spatialhash_object_t *obj, const vec3_t &min, const vec3_t &max)
{
	vec3_t d, e;
	vec3_sub(&d, obj->min, min);
	vec3_sub(&e, obj->max, max);
	return square(d[0]) + square(d[1]) + square(d[2]) + square(e[0]) + square(e[1]) + square(e[2]);
}

bool spatialhash_t::update(void *key, vec3_t min, vec3_t max)
{
	vdatalist_t::node_t *node = find(key);
	if (!node)
		return false;
	spatialhash_object_t *obj = (spatialhash_object_t *)objects.get_data(node);
	vec3_t first;
	first = min;
	min.minimum(max);
	max.maximum(first);
	if (moved(obj, min, max) == 0.0f)
		return true;
	obj = (spatialhash_object_t *)objects.get_data(node);
	for (int i = obj->level; i >= 0; i--)
		levels[i].update(&min, &max, &obj->min, &obj->max, obj);
	obj->min = min;
	obj->max = max;
	return true;
}

const vptrlist_t &spatialhash_t::query(vec3_t min, vec3_t max)
{
	result.remove_all();
	vec3_t first;
	first = min;
	min.minimum(max);
	max.maximum(first);
	int top;
	for (top = level_count - 1; top; top--) {
		if (levels[top].fits(min, max))
			break;
	}
	for (int i = top; i >= 0; i--)
		levels[i].query(&min, &max, &result, i != top);
	return result;
}
