// Names and data of the surface materials. File name: ours. Function names with material_: export table.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include <string.h>
#include "prism3d/vfs.h"
#include "prism3d/material.h"
#include "p3/p3_containers.h"
#include "p3/p3_system.h"
#include "p3/p3_defs.h"

#define MATERIAL_FILE "materials/materials.db"

enum { MATERIAL_COUNT = 256, MATERIAL_UNUSED = 0xff };

struct material_entry_t {  // size 0x48; names ours
	unsigned char hash;    // 0x0  MATERIAL_UNUSED: free
	char name[64];         // 0x1
	material_t *data;      // 0x44
};

static material_entry_t materials[MATERIAL_COUNT];
static material_t default_material;
static material_t *default_data;
static int references;

int material_hash(const char *name)
{
	int h = 0;

	while (*name)
		h = h * 131 + *name++;
	return h % 256;
}

P3_EXPORT int material_db_request()
{
	if (references++ == 0) {
		default_data = &default_material;
		for (int i = 0; i < MATERIAL_COUNT; i++) {
			materials[i].data = 0;
			materials[i].name[0] = 0;
			materials[i].hash = MATERIAL_UNUSED;
		}

		text_parser_t parser;
		void *file = vfs_open(MATERIAL_FILE, 0, 0666);
		if (!file) {
			error("can't read material file %s", MATERIAL_FILE);
			return 0;
		}
		struct _stat st;
		vfs_fstat(file, &st);
		int size = st.st_size;
		void *text = mem_sys_alloc(size);
		vfs_read(file, text, size);
		parser.set_buffer(text, size);

		int rc = 1;
		while (!parser.finished_reading()) {
			char line[256];
			if (parser.read_line(line, sizeof(line))) {
				arg_t arg;
				arg.separate(line, ':', -1, true, false);
				if (arg.argc != 2) {
					error("error in material file %s at line %d [bad syntax]", MATERIAL_FILE, parser.report_current_line());
					rc = 0;
				} else {
					int idx = v_atoi(arg.argv[0]);
					if (idx >= 0 && idx < MATERIAL_COUNT) {
						*v_stpncpy(materials[idx].name, arg.argv[1], sizeof(materials[idx].name) - 1) = 0;
						materials[idx].hash = material_hash(materials[idx].name);
					} else {
						error("error in material file %s at line %d [bad index]", MATERIAL_FILE, parser.report_current_line());
						rc = 0;
					}
				}
			}
		}
		mem_sys_free(text);
		vfs_close(file);
		return rc;
	}
	return 1;
}

P3_EXPORT void material_db_release()
{
	references--;
}

P3_EXPORT const char *material_idx2name(unsigned short idx)
{
	if (idx >= MATERIAL_COUNT || materials[idx].hash == MATERIAL_UNUSED)
		return "default";
	return materials[idx].name;
}

P3_EXPORT unsigned short material_name2idx(const char *name)
{
	unsigned char hash = material_hash(name);

	for (int i = 0; i < MATERIAL_COUNT; i++) {
		if (materials[i].hash != MATERIAL_UNUSED && materials[i].hash == hash && !_stricmp(materials[i].name, name))
			return i;
	}
	return 0;
}

P3_EXPORT material_t *material_get_data(unsigned short idx)
{
	if (idx >= MATERIAL_COUNT || materials[idx].hash == MATERIAL_UNUSED)
		return default_data;
	return materials[idx].data;
}

P3_EXPORT void material_set_data(unsigned short idx, material_t *data)
{
	if (idx < MATERIAL_COUNT)
		materials[idx].data = data;
	else
		default_data = data;
}

P3_EXPORT void material_set_default_data(material_t *data)
{
	default_data = data;
}
