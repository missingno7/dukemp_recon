// Test program for the module granny alone (port/tests/run.py granny): opens models and animations with the functions that skmod.dll imports, in the order skmod does, and
// writes what they give to a file that the test compares with the file format. Commands on standard input, a line each:
//   M name       closes the model before it and opens this one: its parts, textures, vertices at rest, bones
//   A name       plays the animation on the model that is open: bones at five times, the vertices at one of them, bounds of the vertices at all
//   F number     from now on this texture format (session.cpp, TextureLayouts) and no other
// GRANNY_GUARD=n: every block of memory ends at a page that may not be touched, freed blocks stay out of reach, new blocks are full of the byte n.
#include "plugins/granny.h"

static FILE *out;
static int errors;

static void put(const char *tag, const void *data, unsigned int size)
{
	fwrite(tag, 1, 4, out);
	fwrite(&size, 1, 4, out);
	fwrite(data, 1, size, out);
}

static bool good(int error, const char *what)
{
	if (!error)
		return true;
	const char *text = "?";
	GrannyExplainErrorCode(error, &text);
	char line[256];
	sprintf(line, "%s: %s", what, text);
	put("ERRO", line, (unsigned int)strlen(line));
	errors++;
	return false;
}

static int __stdcall file_open(void *, const char *name, void **file) { *file = fopen(name, "rb"); return *file ? 0 : 9; }
static int __stdcall file_close(void *, void *file) { fclose((FILE *)file); return 0; }
static int __stdcall file_seek(void *, void *file, int position) { fseek((FILE *)file, position, SEEK_SET); return 0; }
static int __stdcall file_read(void *, void *file, unsigned int size, void *buffer) { fread(buffer, 1, size, (FILE *)file); return 0; }

static granny_context_t granny;
static granny_model_t model;
static granny_sequence_t sequence;
static bool open_model;
static int format, bones;

static void put_bones(const char *tag)
{
	float *v = (float *)malloc(bones * 12 * sizeof(float));
	for (int i = 0; i < bones; i++) {
		granny_bone_t state;
		if (!good(GrannyGetBoneState(sequence, i, 3, &state), "GrannyGetBoneState"))
			break;
		memcpy(v + i * 12, &state.position, 12);
		memcpy(v + i * 12 + 3, state.axes, 36);
	}
	put(tag, v, bones * 12 * sizeof(float));
	for (int i = 0; i < bones; i++) {
		granny_bone_t state;
		if (!good(GrannyGetBoneState(sequence, i, 0xff, &state), "GrannyGetBoneState"))
			break;
		// session.h, granny_transform_state: number of the parent; rotation as quaternion, scale, both as matrix, radius, box, box of the bone
		float f[1 + 0x8c / 4] = { (float)*(const int *)state.unk_1c };
		memcpy(f + 1, state.unk_50, 0x8c);
		put("BONE", f, sizeof(f));
	}
	free(v);
}

// The parts: all of them once, or only the vertices, or only their bounds
static void put_parts(bool all, bool vertices)
{
	granny_rendering_t rendering;
	unsigned int count = 0;
	float bounds[7] = { 1e30f, 1e30f, 1e30f, -1e30f, -1e30f, -1e30f, 0 };  // the last: numbers that are none
	if (!good(GrannyLockSequenceForRendering(sequence, 0x39, &rendering), "GrannyLockSequenceForRendering"))
		return;
	good(GrannyGetRenderingStatesLeft(rendering, &count), "GrannyGetRenderingStatesLeft");
	for (unsigned int i = 0; i < count; i++) {
		granny_state_t state;
		if (!good(GrannyLockNextRenderingState(rendering, &state), "GrannyLockNextRenderingState"))
			continue;
		if (all) {
			unsigned int head[4] = { (unsigned int)state.texture, state.vertex_count, state.face_count, state.face_size };
			put("PART", head, sizeof(head));
			put("TCOO", state.tcoords, state.vertex_count * 12);
			put("INDX", state.indices, state.face_count * state.face_size * 2);
		}
		if (vertices) {
			put("VERT", state.vertices, state.vertex_count * 12);
			put("NORM", state.normals, state.vertex_count * 12);
		}
		for (unsigned int j = 0; j < state.vertex_count * 3; j++) {
			float f = ((const float *)state.vertices)[j];
			if (!(fabs(f) < 1e30f)) {
				bounds[6]++;
				continue;
			}
			if (f < bounds[j % 3]) bounds[j % 3] = f;
			if (f > bounds[3 + j % 3]) bounds[3 + j % 3] = f;
		}
		good(GrannyUnlockRenderingState(&state), "GrannyUnlockRenderingState");
	}
	good(GrannyUnlockRendering(rendering), "GrannyUnlockRendering");
	put("BNDS", bounds, sizeof(bounds));
}

static void put_vertices(granny_sequence_t s, const char *tag)
{
	granny_rendering_t rendering;
	unsigned int count = 0;
	good(GrannyLockSequenceForRendering(s, 0x39, &rendering), "GrannyLockSequenceForRendering");
	good(GrannyGetRenderingStatesLeft(rendering, &count), "GrannyGetRenderingStatesLeft");
	for (; count; count--) {
		granny_state_t state;
		if (!good(GrannyLockNextRenderingState(rendering, &state), "GrannyLockNextRenderingState"))
			continue;
		put(tag, state.vertices, state.vertex_count * 12);
		good(GrannyUnlockRenderingState(&state), "GrannyUnlockRenderingState");
	}
	good(GrannyUnlockRendering(rendering), "GrannyUnlockRendering");
}

static bool place(granny_sequence_t s, int bone, float *to)
{
	granny_bone_t state;
	if (!good(GrannyGetBoneState(s, bone, 3, &state), "GrannyGetBoneState"))
		return false;
	memcpy(to, &state.position, 12);
	memcpy(to + 3, state.axes, 36);
	return true;
}

// Rays through the middles of some triangles, and a second sequence of the model that hangs on the last bone of the first, wears the first, and has a bone turned by a pose
static void do_rest()
{
	granny_rendering_t rendering;
	unsigned int parts = 0;
	float *rays = 0;
	int count = 0;
	good(GrannyLockSequenceForRendering(sequence, 0x39, &rendering), "GrannyLockSequenceForRendering");
	good(GrannyGetRenderingStatesLeft(rendering, &parts), "GrannyGetRenderingStatesLeft");
	for (unsigned int i = 0; i < parts; i++) {
		granny_state_t state;
		if (!good(GrannyLockNextRenderingState(rendering, &state), "GrannyLockNextRenderingState"))
			continue;
		float *more = (float *)malloc((count + 4) * 24);
		if (rays)
			memcpy(more, rays, count * 24);
		free(rays);
		rays = more;
		for (int k = 0; k < 4 && state.face_size; k++) {
			const unsigned short *c = state.indices + state.face_size * k / 4 * state.face_count;  // the two names are the wrong way round in plugins/granny.h: session.h, granny_state_array
			for (int j = 0; j < 3; j++) {
				const float *a = (const float *)&state.vertices[c[0]], *b = (const float *)&state.vertices[c[1]], *d = (const float *)&state.vertices[c[2]];
				rays[count * 6 + j] = (a[j] + b[j] + d[j]) / 3;
				rays[count * 6 + 3 + j] = (b[(j + 1) % 3] - a[(j + 1) % 3]) * (d[(j + 2) % 3] - a[(j + 2) % 3]) - (b[(j + 2) % 3] - a[(j + 2) % 3]) * (d[(j + 1) % 3] - a[(j + 1) % 3]);
			}
			count++;
		}
		good(GrannyUnlockRenderingState(&state), "GrannyUnlockRenderingState");
	}
	good(GrannyUnlockRendering(rendering), "GrannyUnlockRendering");
	for (int i = 0; i < count; i++) {
		float *v = rays + i * 6, length = sqrtf(v[3] * v[3] + v[4] * v[4] + v[5] * v[5]);
		if (length < 1e-3f)
			continue;
		vec3_t dir, from;
		for (int j = 0; j < 3; j++) {
			dir[j] = -v[3 + j] / length;
			from[j] = v[j] - dir[j];
		}
		granny_rays_t lock;
		unsigned int hits = 0;
		good(GrannyLockSequenceForRayIntersection(sequence, &from, &dir, &lock), "GrannyLockSequenceForRayIntersection");
		good(GrannyGetIntersectionsLeft(lock, &hits), "GrannyGetIntersectionsLeft");
		float *all = (float *)malloc((6 + hits * 9) * sizeof(float)), *to = all + 6;  // the ray; of each hit the point, the normal, entering, distance, bone
		memcpy(all, &from, 12);
		memcpy(all + 3, &dir, 12);
		for (unsigned int k = hits; k; k--, to += 9) {
			granny_intersection_t hit;
			good(GrannyGetNextIntersection(lock, &hit), "GrannyGetNextIntersection");
			const unsigned int *ray = (const unsigned int *)hit.unk_1c;
			memcpy(to, hit.point, 24);  // point and normal
			to[6] = (float)ray[6];
			to[7] = ((const float *)ray)[7];
			to[8] = (float)((const unsigned int *)hit.unk_24)[sizeof(granny_sequence_t) / 4];
		}
		good(GrannyUnlockIntersection(lock), "GrannyUnlockIntersection");
		put("RAYS", all, (6 + hits * 9) * sizeof(float));
		free(all);
	}
	free(rays);

	granny_sequence_t second;
	float v[24];
	if (!good(GrannyOpenSequence(model, &second), "GrannyOpenSequence"))
		return;
	for (int by = 0; by < bones; by += bones > 1 ? bones - 1 : 1) {  // by its root, and by its last bone
		good(GrannyAttachSequence(second, by, sequence, bones - 1, 0x1ff, 0x1ff), "GrannyAttachSequence");
		good(GrannyAdvanceTime(granny, 0.01), "GrannyAdvanceTime");
		if (place(second, by, v) && place(sequence, bones - 1, v + 12))
			put("HANG", v, sizeof(v));
		good(GrannyDetachSequence(second), "GrannyDetachSequence");
	}
	good(GrannyWearSequence(second, sequence), "GrannyWearSequence");
	good(GrannyAdvanceTime(granny, 0.01), "GrannyAdvanceTime");
	put_vertices(second, "WORN");
	put_vertices(sequence, "OWNR");
	good(GrannyStopWearingSequence(second), "GrannyStopWearingSequence");
	granny_bone_t state;
	granny_pose_t pose;
	granny_control_t control;
	if (bones > 1 && good(GrannyOpenPose(granny, 1, &pose), "GrannyOpenPose") && good(GrannyGetBoneState(second, 1, 3, &state), "GrannyGetBoneState")) {
		float q[4] = { 0.0f, 0.0f, sinf(0.25f), cosf(0.25f) };  // half a radian about z
		place(second, 1, v);
		good(GrannySetPoseBoneName(pose, 0, state.name), "GrannySetPoseBoneName");
		good(GrannySetPoseRelative(pose, 1), "GrannySetPoseRelative");
		good(GrannySetPoseBoneOrientationQ(pose, 0, (const quat_t *)q, 0), "GrannySetPoseBoneOrientationQ");
		good(GrannyAddControlledPose(second, pose, 100.0, &control), "GrannyAddControlledPose");
		good(GrannySetControlPriority(control, 1.0f), "GrannySetControlPriority");
		good(GrannyAdvanceTime(granny, 0.01), "GrannyAdvanceTime");
		place(second, 1, v + 12);
		put("TURN", v, sizeof(v));
		good(GrannyRemoveControlledAnimation(control), "GrannyRemoveControlledAnimation");
		good(GrannyClosePose(pose), "GrannyClosePose");
	}
	good(GrannyCloseSequence(second), "GrannyCloseSequence");
}

static float origin[3], axes[9] = { 1, 0, 0, 0, 0, 1, 0, 1, 0 };  // skmod.cpp, base_axes

static void close_model()
{
	if (open_model) {
		good(GrannyCloseSequence(sequence), "GrannyCloseSequence");
		good(GrannyCloseModel(model), "GrannyCloseModel");
	}
	open_model = false;
}

static void do_model(const char *name)
{
	close_model();
	put("MODL", name, (unsigned int)strlen(name));
	if (!good(GrannyOpenModel(granny, name, &model), "GrannyOpenModel") || !good(GrannyTransformModel(model, origin, axes), "GrannyTransformModel"))
		return;
	if (!good(GrannyOpenSequence(model, &sequence), "GrannyOpenSequence"))
		return;
	open_model = true;
	good(GrannyGetBoneCount(sequence, &bones), "GrannyGetBoneCount");
	for (int i = 0; i < bones; i++) {
		granny_bone_t state;
		int index = -1;
		if (good(GrannyGetBoneState(sequence, i, 3, &state), "GrannyGetBoneState"))
			put("NAME", state.name, (unsigned int)strlen(state.name));
		good(GrannyGetBoneIndexFromName(sequence, state.name, &index), "GrannyGetBoneIndexFromName");
		put("FIND", &index, 4);
	}
	int count = 0;
	good(GrannyAllowTextureFormat(granny, format), "GrannyAllowTextureFormat");
	good(GrannyGetNewTexturesLeft(granny, &count), "GrannyGetNewTexturesLeft");
	for (int j = 0; j < count; j++) {
		granny_texture_t texture;
		if (!good(GrannyLockNextNewTexture(granny, &texture), "GrannyLockNextNewTexture"))
			continue;
		put("TEXT", texture.name, (unsigned int)strlen(texture.name));
		const unsigned int *n = (const unsigned int *)texture.unk_10;  // format, width, height, bytes of a pixel, bytes of a row, bytes
		if (n[5])  // else the numbers are what the memory held before
			put("SIZE", n, 24);
		if (n[5])
			put("PIXL", texture.unk_28, n[5]);
		good(GrannyUnlockNewTexture(&texture, j), "GrannyUnlockNewTexture");
	}
	put_bones("REST");
	put_parts(true, true);
	do_rest();
}

static void do_animation(const char *name)
{
	put("ANIM", name, (unsigned int)strlen(name));
	granny_animation_t anim;
	granny_control_t control;
	double value = 0;
	if (!open_model || !good(GrannyOpenAnimation(granny, name, &anim), "GrannyOpenAnimation") || !good(GrannyTransformAnimation(anim, origin, axes), "GrannyTransformAnimation"))
		return;
	if (good(GrannyAddControlledAnimation(sequence, anim, &control), "GrannyAddControlledAnimation")) {
		// session.h: 0 start time, 1 end time, 3 loops, 5 weight at the start, 6 ease in, 7 weight at the end, 8 ease out
		double start = 0;
		good(GrannySetAnimationParameter(control, 3, 1.0), "loops");
		good(GrannySetAnimationParameter(control, 5, 1.0), "weight at the start");
		good(GrannySetAnimationParameter(control, 6, 0.0), "ease in");
		good(GrannySetAnimationParameter(control, 7, 1.0), "weight at the end");
		good(GrannySetAnimationParameter(control, 8, 0.0), "ease out");
		good(GrannyGetAnimationParameter(control, 0, &start), "start time");
		good(GrannyGetAnimationParameter(control, 1, &value), "end time");
		value -= start;
		put("LONG", &value, 8);
		for (int i = 0; i < 5; i++) {
			double step = value * (i ? 0.23 : 0.01);  // 0.01, 0.24, 0.47, 0.70, 0.93 of its length
			good(GrannyAdvanceTime(granny, step), "GrannyAdvanceTime");
			put("TIME", &step, 8);
			put_bones("POSE");
			put_parts(false, i == 2);
		}
		int expired = 0;
		good(GrannyAdvanceTime(granny, value), "GrannyAdvanceTime");
		good(GrannyHasControlExpired(control, &expired), "GrannyHasControlExpired");
		put("OVER", &expired, 4);
		good(GrannyRemoveControlledAnimation(control), "GrannyRemoveControlledAnimation");
	}
	good(GrannyCloseAnimation(anim), "GrannyCloseAnimation");
}

extern "C" int64_t blocks_left;

extern "C" void port_crash_log();

int main(int argc, char **argv)
{
	char line[512];
	out = fopen(argv[1], "wb");
	port_crash_log();
	port_open_module("granny");
	if (!good(GrannyOpenVersion("1.2b", "win32", "10-4-2000", "(C) Copyright 1999-2000 RAD Game Tools, Inc.  All Rights Reserved.", &granny), "GrannyOpenVersion"))
		return 1;
	good(GrannySetFilesytem(granny, file_open, file_close, file_seek, file_read), "GrannySetFilesytem");
	while (fgets(line, sizeof(line), stdin)) {
		line[strcspn(line, "\r\n")] = 0;
		if (*line == 'M')
			do_model(line + 2);
		else if (*line == 'A')
			do_animation(line + 2);
		else if (*line == 'F')
			format = atoi(line + 2);
	}
	close_model();
	good(GrannyResetFilesystem(granny), "GrannyResetFilesystem");
	good(GrannyClose(granny), "GrannyClose");
	put("LEFT", &blocks_left, 8);
	put("DONE", &errors, 4);
	fclose(out);
	return 0;
}
