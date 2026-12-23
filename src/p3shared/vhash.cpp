// Hash table of pointers (0x277c0-0x27cc0). The table of data items is in vdatahash.cpp.
#define P3_API __declspec(dllexport)
#include "p3/p3_containers.h"
#include "p3/if_mm.h"
#include "vhash.h"
#include <string.h>

// crc.cpp
unsigned int crc4_hash(const void *, unsigned int);
unsigned int crc6_hash(const void *, unsigned int);
unsigned int crc8_hash(const void *, unsigned int);
unsigned int crc10_hash(const void *, unsigned int);
unsigned int crc12_hash(const void *, unsigned int);
unsigned int crc14_hash(const void *, unsigned int);
unsigned int crc16_hash(const void *, unsigned int);

unsigned int (*hash_func[7])(const void *, unsigned int) = {
	crc4_hash, crc6_hash, crc8_hash, crc10_hash, crc12_hash, crc14_hash, crc16_hash,
};
int hash_bits[7] = { 4, 6, 8, 10, 12, 14, 16 };

bmem_manager key_mm;
bmem_manager ptr_mm;
int mem_used;
bool key_mm_ready;
bool ptr_mm_ready;

vptrhash_t::vptrhash_t()
{
	if (!key_mm_ready) {
		vdatalist_t::init_mm_only(sizeof(hash_key_t), 4, &key_mm);
		key_mm_ready = true;
	}
	if (!ptr_mm_ready) {
		vptrlist_t::init_mm_only(4, &ptr_mm);
		ptr_mm_ready = true;
	}
	keys.init_mm(&key_mm);
	ptrs.init_mm(&ptr_mm);
	table = NULL;
	level = -1;
	mem_used += sizeof(*this);
}

vptrhash_t::~vptrhash_t()
{
	clear();
	if (table) {
		mem_used -= TABLE_SIZE;
		mem_sys_free(table);
		table = NULL;
	}
}

void vptrhash_t::grow()
{
	if (level < 7) {
		int i;
		if (table) {
			mem_sys_free(table);
			mem_used -= TABLE_SIZE;
		}
		level++;
		table = (vdatalist_t::node_t **)mem_sys_alloc(TABLE_SIZE * sizeof(*table));
		mem_used += TABLE_SIZE;
		for (i = 0; i < TABLE_SIZE; i++)
			table[i] = NULL;
		vdatalist_t::node_t *next = keys.get_first();
		while (next) {
			vdatalist_t::node_t *n = next;
			next = keys.get_next(n);
			hash_key_t *k = (hash_key_t *)vdatalist_t::get_data(n);
			k->hash = hash_func[level](k->key, k->length);
			if (table[k->hash]) {
				keys.tremove_pos(n);
				keys.tinsert(table[k->hash], n);
			}
			table[k->hash] = n;
		}
	}
}

vdatalist_t::node_t *vptrhash_t::find_key(const void *key, unsigned int length)
{
	if (!table)
		return NULL;
	length = length < 64 ? length : 64;
	unsigned int hash = hash_func[level](key, length);
	vdatalist_t::node_t *n;
	for (n = table[hash]; n; n = keys.get_next(n)) {
		hash_key_t *k = (hash_key_t *)vdatalist_t::get_data(n);
		if (k->hash != hash) {
			n = NULL;
			break;
		}
		if (k->length == length && !memcmp(k->key, key, length))
			break;
	}
	return n;
}

void vptrhash_t::remove_node(vdatalist_t::node_t *n)
{
	hash_key_t *k = (hash_key_t *)vdatalist_t::get_data(n);
	vptrlist_t::node_t *value = k->ptr_node;
	if (table[k->hash] == n) {
		vdatalist_t::node_t *next = keys.get_next(n);
		table[k->hash] = next && ((hash_key_t *)vdatalist_t::get_data(next))->hash == k->hash ? next : NULL;
	}
	keys.remove_pos(n);
	mem_used -= sizeof(hash_key_t);
	ptrs.remove_pos(value);
}

void vptrhash_t::clear()
{
	if (table) {
		for (int i = 0; i < TABLE_SIZE; i++)
			table[i] = NULL;
		mem_used -= keys.get_count() * sizeof(hash_key_t);
		keys.remove_all();
		ptrs.remove_all();
	}
}

void vptrhash_t::put(const void *key, unsigned int length, void *ptr)
{
	if (!table)
		grow();
	length = length < 64 ? length : 64;
	vdatalist_t::node_t *n = find_key(key, length);
	if (n) {
		((hash_key_t *)vdatalist_t::get_data(n))->ptr_node->ptr = ptr;
		return;
	}
	unsigned short count = 0;
	unsigned int hash = hash_func[level](key, length);
	for (n = table[hash]; n; n = keys.get_next(n)) {
		if (((hash_key_t *)vdatalist_t::get_data(n))->hash != hash)
			break;
		count++;
	}
	if (count >= 4) {
		grow();
		hash = hash_func[level](key, length);
	}
	n = keys.insert(table[hash]);
	table[hash] = n;
	hash_key_t *k = (hash_key_t *)vdatalist_t::get_data(n);
	k->hash = hash;
	k->ptr_node = ptrs.append(ptr);
	k->length = length;
	memcpy(k->key, key, length);
	mem_used += sizeof(hash_key_t);
}

void *vptrhash_t::remove_key(const void *key, unsigned int length)
{
	void *ptr = NULL;
	vdatalist_t::node_t *n = find_key(key, length);
	if (n) {
		ptr = ((hash_key_t *)vdatalist_t::get_data(n))->ptr_node->ptr;
		remove_node(n);
	}
	return ptr;
}

bool vptrhash_t::remove_ptr(void *ptr)
{
	for (vdatalist_t::node_t *n = keys.get_first(); n; n = keys.get_next(n)) {
		if (((hash_key_t *)vdatalist_t::get_data(n))->ptr_node->ptr == ptr) {
			remove_node(n);
			return true;
		}
	}
	return false;
}

void *vptrhash_t::find(const void *key, unsigned int length)
{
	void *ptr = NULL;
	vdatalist_t::node_t *n = find_key(key, length);
	if (n)
		ptr = ((hash_key_t *)vdatalist_t::get_data(n))->ptr_node->ptr;
	return ptr;
}
