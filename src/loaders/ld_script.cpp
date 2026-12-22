// Scripts, preprocessed unless they start with #!NOPROCESS.
#include <malloc.h>
#include "plugins/loaders.h"

void *ld_script_load(c_item_t *item);

c_item_ops ld_script_ops = { ld_script_load, 0, 0, 0, 0, ld_destroy, -1, -1 };

// Runs the preprocessor over a script; false if `out' is too small.
bool script_process(char *src, int size, char *out, int *out_size, int max_size);

// Runs the preprocessor over a script; false if `out' is too small.
bool script_process(char *src, int size, char *out, int *out_size, int max_size);

// Runs the preprocessor over a script; false if `out' is too small.
bool script_process(char *src, int size, char *out, int *out_size, int max_size);

// Runs the preprocessor over a script; false if `out' is too small.
bool script_process(char *src, int size, char *out, int *out_size, int max_size);

void *ld_script_load(c_item_t *item)
{
	char *mem = 0;
	void *file = vfs_open(item->name, 0, 0666);
	if (!file) {
		error("can't read script %s (%s)", item->name, v_strerror(v_errno()));
		return 0;
	}
	const char *mark = "#!NOPROCESS";
	int mark_size = strlen(mark);
	struct _stat st;
	vfs_fstat(file, &st);
	int size = st.st_size;
	char *head = (char *)_alloca(mark_size + 1);
	head[mark_size] = 0;
	int count = vfs_read(file, head, mark_size);
	if (count == mark_size && !strcmp(head, "#!NOPROCESS")) {
		mem = (char *)ci_alloc_mem(item, size);
		memcpy(mem, head, count);
		vfs_read(file, mem + count, size - count);
	} else {
		char *data = (char *)mm_alloc_mem(size);
		memcpy(data, head, count);
		vfs_read(file, data + count, size - count);
		int max_size = size + 1;
		bool ok;
		do {
			char *out = (char *)mm_alloc_mem(max_size);
			int out_size;
			ok = script_process(data, size, out, &out_size, max_size);
			if (ok) {
				mem = (char *)ci_alloc_mem(item, out_size);
				memcpy(mem, out, out_size);
				message("script %s read OK", item->name);
			} else {
				message("<script> increasing memory buffer allocated for script %s", item->name);
				max_size = max_size * 120 / 100;
			}
			mm_free_mem(out);
		} while (!ok);
		mm_free_mem(data);
	}
	item->flags |= CIF_MEM_VALID;
	ci_mlru_add(item);
	vfs_close(file);
	return mem;
}

void ld_script_init()
{
	ci_makeup_ops(&ld_script_ops);
}

c_item_t *ld_script_register(void *user, memory_manager *manager, const char *name)
{
	char ext[256];
	v_fnsplit(name, 0, 0, ext);
	if (strcmp(ext, "scr") && strcmp(ext, "sc"))
		return 0;
	c_item_t *item = mm_get_new_item();
	item->ci_ops = &ld_script_ops;
	item->manager = manager;
	ci_set_name(item, name);
	loaders_lock();
	return item;
}
