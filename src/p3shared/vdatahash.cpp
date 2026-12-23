// Hash table of data items (0x27cd0-0x28170). Its constructor and destructor have no unwind frame although both lists have a destructor:
// it was compiled without -GX, unlike vhash.cpp. File name: ours.
#define P3_API __declspec(dllexport)
#include "p3/p3_containers.h"
#include "p3/if_mm.h"
#include "vhash.h"
#include <string.h>

void vdatahash_t::init_mm_only(int size, int num, bmem_manager *mm)
{
	vdatalist_t::init_mm_only(size, num, mm);
}

void vdatahash_t::init_mm(int size, int num, bmem_manager *mm)
{
	data.init_mm(size, num, mm);
}

void vdatahash_t::init_mm(bmem_manager *mm)
{
	data.init_mm(mm);
}

vdatahash_t::vdatahash_t()
{
	if (!key_mm_ready) {
		vdatalist_t::init_mm_only(sizeof(hash_key_t), 16, &key_mm);
		key_mm_ready = true;
	}
	keys.init_mm(&key_mm);
	table = NULL;
	level = -1;
}

vdatahash_t::~vdatahash_t()
{
	clear();
	if (table) {
		mem_used -= TABLE_SIZE;
		mem_sys_free(table);
		table = NULL;
	}
}

void vdatahash_t::grow()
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

vdatalist_t::node_t *vdatahash_t::find_key(const void *key, unsigned int length)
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

void vdatahash_t::remove_node(vdatalist_t::node_t *n)
{
	hash_key_t *k = (hash_key_t *)vdatalist_t::get_data(n);
	vdatalist_t::node_t *value = k->data_node;
	if (table[k->hash] == n) {
		vdatalist_t::node_t *next = keys.get_next(n);
		table[k->hash] = next && ((hash_key_t *)vdatalist_t::get_data(next))->hash == k->hash ? next : NULL;
	}
	keys.remove_pos(n);
	mem_used -= sizeof(hash_key_t);
	data.remove_pos(value);
}

void vdatahash_t::clear()
{
	if (table) {
		for (int i = 0; i < TABLE_SIZE; i++)
			table[i] = NULL;
		mem_used -= keys.get_count() * sizeof(hash_key_t);
		keys.remove_all();
		data.remove_all();
	}
}

void *vdatahash_t::put(const void *key, unsigned int length)
{
	if (!table)
		grow();
	length = length < 64 ? length : 64;
	vdatalist_t::node_t *n = find_key(key, length);
	if (!n) {
		unsigned int count = 0;
		unsigned int hash = hash_func[level](key, length);
		for (vdatalist_t::node_t *p = table[hash]; p; p = keys.get_next(p)) {
			if (((hash_key_t *)vdatalist_t::get_data(p))->hash != hash)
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
		k->data_node = data.append();
		k->length = length;
		memcpy(k->key, key, length);
		mem_used += sizeof(hash_key_t);
	}
	return vdatalist_t::get_data(((hash_key_t *)vdatalist_t::get_data(n))->data_node);
}

bool vdatahash_t::remove_key(const void *key, unsigned int length)
{
	bool found = false;
	vdatalist_t::node_t *n = find_key(key, length);
	if (n) {
		remove_node(n);
		found = true;
	}
	return found;
}

void *vdatahash_t::find(const void *key, unsigned int length)
{
	void *p = NULL;
	vdatalist_t::node_t *n = find_key(key, length);
	if (n)
		p = vdatalist_t::get_data(((hash_key_t *)vdatalist_t::get_data(n))->data_node);
	return p;
}
