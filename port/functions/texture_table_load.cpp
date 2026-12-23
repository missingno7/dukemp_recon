// unit: src/duke_base/map_resources.cpp
// replaces: void *texture_table_load(c_item_t *item)
// The original reads the file straight into the table: number, then entries of 64 characters and room for a pointer of 4 bytes.
// With wider pointers the entries are spread one by one.
void *texture_table_load(c_item_t *item)
{
	const int file_entry = 64 + 4;
	texture_table_t *table = 0;
	struct _stat st;

	void *file = vfs_open(item->name, 0, 0666);
	if (!file)
		return 0;
	if (!vfs_fstat(file, &st)) {
		char *data = (char *)mm_alloc_mem(st.st_size);
		if (vfs_read(file, data, st.st_size) == (int)st.st_size) {
			int count = *(int *)data;
			table = (texture_table_t *)ci_alloc_mem(item, offsetof(texture_table_t, entries) + count * sizeof(texture_entry_t));
			table->count = count;
			for (int i = 0; i < count; i++) {
				memcpy(table->entries[i].name, data + sizeof(int) + i * file_entry, sizeof(table->entries[i].name));
				table->entries[i].item = 0;
			}
			item->flags |= CIF_MEM_VALID;
			ci_mlru_add(item);
			item->flags |= CIF_MEM_READY;
		}
		mm_free_mem(data);
	}
	vfs_close(file);
	if (!table)
		return 0;
	ci_lock(item);
	for (int i = 0; i < table->count; i++)
		table->entries[i].item = mm_precache(table->entries[i].name);
	ci_unlock(item);
	return table;
}
