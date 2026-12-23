// not matched: 2 of 417 bytes. Behaviour: same instructions as the original, only base and index of an address change places
// unit: src/duke_base/classes/actor_proj_mduke_ray_e.cpp
// before: void actor_proj_mduke_ray_e::touch(colldesc_t *desc)
void actor_proj_mduke_ray_e::sub_49650()
{
	ray_shaders[0] = mm_precache("models/e08/monst/mechnukem_ray1.shd");
	ray_shaders[1] = mm_precache("models/e08/monst/mechnukem_ray2.shd");
	max_length = 1450.0f;
	for (int m = 0; m < 2; m++) {
		
		meshes[m].width = 25.0f;
		meshes[m].spacing = 50.0f;
		meshes[m].segments = 30;
		meshes[m].vertex_count = 60;
		meshes[m].index_count = 174;
		meshes[m].points = new vec3_t[60];
		meshes[m].waved = new vec3_t[meshes[m].vertex_count];
		meshes[m].uvs = new vec2_t[meshes[m].vertex_count];
		meshes[m].indices = new unsigned short[meshes[m].index_count];
		for (int i = 0; i < 30; i++) {
			int v = i * 2;
			float z = i * 50.0f;
			meshes[m].points[v].set(0.0f, 25.0f, z);
			meshes[m].points[v + 1].set(0.0f, -25.0f, z);
			float u = z * 0.02f;
			meshes[m].uvs[v].set(u, 0.0f);
			meshes[m].uvs[v + 1].set(u, 1.0f);
			if (i < 29) {
				int k = i * 6;
				meshes[m].indices[k] = v;
				meshes[m].indices[k + 1] = v + 3;
				meshes[m].indices[k + 2] = v + 1;
				meshes[m].indices[k + 3] = v;
				meshes[m].indices[k + 4] = v + 2;
				meshes[m].indices[k + 5] = v + 3;
			}
		}
	}
}
