// Decals in a saved state or a demo. The original writes decal_shard_t and pmd_shard_t as they lie in its memory, so the file holds the structures with 32 bits: a head with four pointers and
// the parent, which nobody reads back, then the four arrays. This is the format of the demos on the disc, and the port writes the same.
// Versions 0.1 to 0.12 of the port wrote as many bytes of the structure with 64 bits: the head is 20 bytes longer, so the last 20 bytes of the indexes are not in the file.
#ifndef PORT_DECAL_FILE_H
#define PORT_DECAL_FILE_H
#include <stddef.h>
#include <string.h>

struct decal_shard_file_t {
	unsigned int pointers[4];
	unsigned int point_count, index_count, parent;
	float radius;
	unsigned int permanent;  // one byte, and three that say nothing
};
struct pmd_shard_file_t {
	float place[9];  // position, direction, rotation
	unsigned int parent;
	unsigned int permanent;
};
_Static_assert(sizeof(decal_shard_file_t) == 36 && sizeof(pmd_shard_file_t) == 44, "structures of the original");
enum { DECAL_POINT_BYTES = 30, DECAL_POINT_INDEXES = 3 };  // vec3_t, vec2_t, colour, three indexes

template <class shard_t> void decal_shard_to_file(char *file, const shard_t *shard, unsigned int max_points)
{
	decal_shard_file_t head;
	memset(&head, 0, sizeof(head));
	head.point_count = shard->point_count;
	head.index_count = shard->index_count;
	head.radius = shard->radius;
	head.permanent = shard->permanent;
	memcpy(file, &head, sizeof(head));
	memcpy(file + sizeof(head), shard + 1, max_points * DECAL_POINT_BYTES);
}

// The pointers of the shard and its parent are the caller's. false: the record makes no sense, and the shard draws nothing.
template <class shard_t> bool decal_shard_from_file(shard_t *shard, const char *file, unsigned int max_points)
{
	unsigned int arrays = max_points * DECAL_POINT_BYTES;
	size_t p[4];  // the head of an old state of the port: the arrays follow one another in its memory
	memcpy(p, file, sizeof(p));
	if (p[0] && p[1] - p[0] == (size_t)max_points * 12 && p[2] - p[1] == (size_t)max_points * 8 && p[3] - p[2] == (size_t)max_points * 4) {
		unsigned int lost = sizeof(shard_t) - sizeof(decal_shard_file_t), kept = max_points * DECAL_POINT_INDEXES - lost / 2;
		shard_t head;
		memcpy((void *)&head, file, sizeof(head));
		shard->point_count = head.point_count;
		shard->index_count = head.index_count < kept ? head.index_count : kept / 3 * 3;
		shard->radius = head.radius;
		shard->permanent = head.permanent;
		memcpy((void *)(shard + 1), file + sizeof(head), arrays - lost);
		memset((char *)(shard + 1) + arrays - lost, 0, lost);
	} else {
		decal_shard_file_t head;
		memcpy(&head, file, sizeof(head));
		shard->point_count = head.point_count;
		shard->index_count = head.index_count;
		shard->radius = head.radius;
		shard->permanent = (head.permanent & 0xff) != 0;
		memcpy((void *)(shard + 1), file + sizeof(head), arrays);
	}
	if (shard->point_count <= max_points && shard->index_count <= max_points * DECAL_POINT_INDEXES)
		return true;
	shard->point_count = shard->index_count = 0;
	return false;
}

template <class shard_t> void pmd_shard_to_file(char *file, const shard_t *shard)
{
	pmd_shard_file_t f;
	memcpy(f.place, &shard->position, sizeof(f.place));
	f.parent = 0;
	f.permanent = shard->permanent;
	memcpy(file, &f, sizeof(f));
}

template <class shard_t> void pmd_shard_from_file(shard_t *shard, const char *file)
{
	pmd_shard_file_t f;
	memcpy(&f, file, sizeof(f));
	memcpy((void *)&shard->position, f.place, sizeof(f.place));
	shard->permanent = (f.permanent & 0xff) != 0;
}

#endif
