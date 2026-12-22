// Collision object made of triangle meshes (0x6b60-0x821f). File name: ours.
#define P3_API __declspec(dllexport)
#include "p3/p3_math.h"
#include "p3/p3_collide.h"
#include "p3/p3_system.h"
#include "p3/if_message.h"
#include "heap.h"

cd_mesh_t::cd_mesh_t(float a, int b, unsigned int grow)
{
	tree = NULL;
	field_a0 = a;
	field_a4 = b;
	mesh_grow = grow;
	meshes = NULL;
	mesh_count = 0;
	mesh_limit = 0;
	build_begin(false);
}

cd_mesh_t::~cd_mesh_t()
{
	if (tree) {
		mem_sys_free(tree);
		tree = NULL;
	}
	if (mesh_limit) {
		if (copy_points) {
			for (unsigned int i = 0; i < mesh_count; i++)
				mem_sys_free(meshes[i].points);
		}
		mem_sys_free(meshes);
		meshes = NULL;
		mesh_count = 0;
		mesh_limit = 0;
	}
}

kdop_node_t *cd_mesh_t::get_tree()
{
	return tree;
}

void cd_mesh_t::build_begin(bool copy)
{
	if (tree) {
		mem_sys_free(tree);
		tree = NULL;
	}
	if (copy_points) {
		for (unsigned int i = 0; i < mesh_count; i++)
			mem_sys_free(meshes[i].points);
	}
	mesh_count = 0;
	built = false;
	copy_points = copy;
}

bool cd_mesh_t::build_mesh(vec3_t *points, unsigned int count, unsigned long *indices, unsigned int num_indices)
{
	if (built) {
		message("<cd_mesh_t> error: cannot build mesh, missing build_begin");
		return false;
	}
	if (mesh_count == 0xfff) {
		message("<cd_mesh_t> error: cannot build another mesh, mesh limit (0xfff) hit");
		return false;
	}
	if (mesh_limit == mesh_count) {
		cd_mesh_entry_t *more = (cd_mesh_entry_t *)mem_sys_alloc((mesh_limit + mesh_grow) * sizeof(cd_mesh_entry_t));
		if (!more) {
			message("<cd_mesh_t> error: cannot allocate enough memory for mesh");
			return false;
		}
		mesh_limit += mesh_grow;
		memcpy(more, meshes, mesh_count * sizeof(cd_mesh_entry_t));
		mem_sys_free(meshes);
		meshes = more;
	}
	meshes[mesh_count].source = points;
	meshes[mesh_count].count = count;
	meshes[mesh_count].indices = indices;
	meshes[mesh_count].num_indices = num_indices;
	if (copy_points) {
		unsigned int size = count * sizeof(vec3_t);
		meshes[mesh_count].points = (vec3_t *)mem_sys_alloc(size);
		mm_memcpy(meshes[mesh_count].points, meshes[mesh_count].source, size);
	} else
		meshes[mesh_count].points = meshes[mesh_count].source;
	mesh_count++;
	return true;
}

void cd_mesh_t::get_trinfo(int index, cd_trinfo_t *info, bool global)
{
	if (global && parent) {
		parent->get_trinfo(index, info, global);
		return;
	}
	info->quad = false;
	int mesh = index >> 20;
	int first = index & 0xfffff;
	vec3_t *points = meshes[mesh].points;
	unsigned long *indices = meshes[mesh].indices;
	if (info->request & cd_trinfo_t::POINTS) {
		info->point[0] = &points[indices[first]];
		info->point[1] = &points[indices[first + 1]];
		info->point[2] = &points[indices[first + 2]];
	}
	if (info->request & cd_trinfo_t::MATERIAL)
		info->material = -1;
	if (info->request & cd_trinfo_t::PLANE)
		points_compute_equation(points[indices[first]], points[indices[first + 2]], points[indices[first + 1]], &info->plane, 0.0f);
	info->index = index;
}

int cd_mesh_t::check_plane(const vec4_t &plane)
{
	int left = 0, right = 0;
	for (unsigned int i = 0; i < mesh_count; i++) {
		for (unsigned int j = 0; j < meshes[i].count; j++) {
			if (left && right)
				break;
			if (point_right(meshes[i].points[j], plane, 0.0001f))
				right++;
			else if (point_left(meshes[i].points[j], plane, 0.0001f))
				left++;
			else
				return 0;
		}
	}
	if (!left)
		return 1;
	return right ? 0 : -1;
}

void cd_mesh_t::rotate_tree(const quat_t &q)
{
	unsigned int i;
	if (copy_points) {
		if (!(q[3] >= 0.9999999999)) {
			matrix_t m;
			q.get_matrix(&m);
			for (i = 0; i < mesh_count; i++)
				mult_point_matrix(meshes[i].points, meshes[i].source, &m, meshes[i].count, sizeof(vec3_t), sizeof(vec3_t));
		} else {
			for (i = 0; i < mesh_count; i++)
				mm_memcpy(meshes[i].points, meshes[i].source, meshes[i].count * sizeof(vec3_t));
		}
		recomp_tree(tree);
	} else
		message("WARNING: cd_mesh_t collision data rotation not supported");
}
