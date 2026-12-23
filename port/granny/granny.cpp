// STAND-IN for granny.dll (Granny 1.2b, RAD Game Tools), the library for skinned models. It has no source in this project yet, and this file does
// not read a single model or animation. Whatever the engine opens is an empty model: one bone that stands still in the origin and one triangle
// without a surface (the engine takes it for granted that a model has a part), so that nothing is drawn; every animation lasts one second and moves nothing. The first call says so in the output of the program.
// The interface is that of src/include/plugins/granny.h, the 52 functions that skmod.dll imports. The real library takes the place of this file.
#include "plugins/granny.h"
#include <stdio.h>

enum { NOT_AVAILABLE = 1 };  // number ours
static const char unavailable[] = "not available: the port has no Granny library yet";
static double now;

struct control_t {  // one for each animation that has been started
	double start;
	double parameter[16];  // by the numbers of skmod.cpp: 3 loops, 5 speed
};
static control_t *controls;
static int control_count, control_max;

static control_t *find(granny_control_t c) { return c.control > 0 && c.control <= control_count ? &controls[c.control - 1] : 0; }

static int add(granny_sequence_t sequence, granny_control_t *control)
{
	if (control_count == control_max) {
		control_max += 1024;
		controls = (control_t *)realloc(controls, control_max * sizeof(control_t));
	}
	control_t *c = &controls[control_count++];
	memset(c, 0, sizeof(*c));
	c->start = now;
	c->parameter[3] = c->parameter[5] = c->parameter[8] = 1.0;
	control->context = sequence.context;
	control->sequence = sequence.id;
	control->control = control_count;
	return 0;
}

GRANNY_API GrannyOpenVersion(const char *, const char *, const char *, const char *, granny_context_t *context)
{
	fprintf(stderr, "granny: %s; models with bones are not drawn\n", unavailable);
	*context = (granny_context_t)unavailable;
	return 0;
}

GRANNY_API GrannyClose(granny_context_t)
{
	return 0;
}

GRANNY_API GrannySetFilesytem(granny_context_t, granny_open_t, granny_close_t, granny_seek_t, granny_read_t)
{
	return 0;
}

GRANNY_API GrannyResetFilesystem(granny_context_t)
{
	return 0;
}

GRANNY_API GrannyExplainErrorCode(int error, const char **text)
{
	*text = error == NOT_AVAILABLE ? unavailable : "no error";
	return 0;
}

GRANNY_API GrannyAdvanceTime(granny_context_t, double time)
{
	now = time;
	return 0;
}

GRANNY_API GrannyGetCurrentTime(granny_context_t, double *time)
{
	*time = now;
	return 0;
}

GRANNY_API GrannyAllowTextureFormat(granny_context_t, int)
{
	return 0;
}

GRANNY_API GrannyGetNewTexturesLeft(granny_context_t, int *count)
{
	*count = 1;
	return 0;
}

GRANNY_API GrannyLockNextNewTexture(granny_context_t, granny_texture_t *texture)
{
	memset(texture, 0, sizeof(*texture));
	texture->name = "none";
	return 0;
}

GRANNY_API GrannyUnlockNewTexture(granny_texture_t *, int)
{
	return 0;
}

GRANNY_API GrannyOpenModel(granny_context_t context, const char *, granny_model_t *model)
{
	model->context = context;
	model->id = 1;
	return 0;
}

GRANNY_API GrannyCloseModel(granny_model_t)
{
	return 0;
}

GRANNY_API GrannyTransformModel(granny_model_t, const float *, const float *)
{
	return 0;
}

GRANNY_API GrannyOpenAnimation(granny_context_t context, const char *, granny_animation_t *anim)
{
	anim->context = context;
	anim->id = 1;
	return 0;
}

GRANNY_API GrannyCloseAnimation(granny_animation_t)
{
	return 0;
}

GRANNY_API GrannyTransformAnimation(granny_animation_t, const float *, const float *)
{
	return 0;
}

GRANNY_API GrannyOpenSequence(granny_model_t model, granny_sequence_t *sequence)
{
	static int last;
	sequence->context = model.context;
	sequence->id = ++last;
	return 0;
}

GRANNY_API GrannyCloseSequence(granny_sequence_t)
{
	return 0;
}

GRANNY_API GrannySetSequenceEnabled(granny_sequence_t, int)
{
	return 0;
}

GRANNY_API GrannySetSequencePosition(granny_sequence_t, const vec3_t *)
{
	return 0;
}

GRANNY_API GrannyAttachSequence(granny_sequence_t, int, granny_sequence_t, int, int, int)
{
	return 0;
}

GRANNY_API GrannyDetachSequence(granny_sequence_t)
{
	return 0;
}

GRANNY_API GrannyWearSequence(granny_sequence_t, granny_sequence_t)
{
	return 0;
}

GRANNY_API GrannyStopWearingSequence(granny_sequence_t)
{
	return 0;
}

GRANNY_API GrannyGetBoneIndexFromName(granny_sequence_t, const char *, int *index)
{
	*index = 0;
	return 0;
}

GRANNY_API GrannyGetBoneCount(granny_sequence_t, int *count)
{
	*count = 1;
	return 0;
}

GRANNY_API GrannyGetBoneState(granny_sequence_t, int, int, granny_bone_t *state)
{
	memset(state, 0, sizeof(*state));
	state->name = "";
	state->axes[0] = state->axes[4] = state->axes[8] = 1.0f;
	return 0;
}

GRANNY_API GrannyLockSequenceForRendering(granny_sequence_t sequence, int, granny_rendering_t *rendering)
{
	rendering->context = sequence.context;
	rendering->id = sequence.id;
	return 0;
}

GRANNY_API GrannyUnlockRendering(granny_rendering_t)
{
	return 0;
}

GRANNY_API GrannyGetRenderingStatesLeft(granny_rendering_t, unsigned int *count)
{
	*count = 1;
	return 0;
}

GRANNY_API GrannyLockNextRenderingState(granny_rendering_t, granny_state_t *state)
{
	static const vec3_t points[3];
	static const unsigned short indices[3] = { 0, 1, 2 };

	memset(state, 0, sizeof(*state));
	state->vertex_count = 3;
	state->vertices = state->normals = state->tcoords = points;
	state->face_count = 1;
	state->face_size = 3;
	state->indices = indices;
	return 0;
}

GRANNY_API GrannyUnlockRenderingState(granny_state_t *)
{
	return 0;
}

GRANNY_API GrannyLockSequenceForRayIntersection(granny_sequence_t sequence, const vec3_t *, const vec3_t *, granny_rays_t *rays)
{
	rays->context = sequence.context;
	rays->id = sequence.id;
	return 0;
}

GRANNY_API GrannyGetIntersectionsLeft(granny_rays_t, unsigned int *count)
{
	*count = 0;
	return 0;
}

GRANNY_API GrannyGetNextIntersection(granny_rays_t, granny_intersection_t *hit)
{
	memset(hit, 0, sizeof(*hit));
	return NOT_AVAILABLE;
}

GRANNY_API GrannyUnlockIntersection(granny_rays_t)
{
	return 0;
}

GRANNY_API GrannyAddControlledAnimation(granny_sequence_t sequence, granny_animation_t, granny_control_t *control)
{
	return add(sequence, control);
}

GRANNY_API GrannyReleaseControlledAnimation(granny_control_t)
{
	return 0;
}

GRANNY_API GrannyRemoveControlledAnimation(granny_control_t)
{
	return 0;
}

GRANNY_API GrannyHasControlExpired(granny_control_t control, int *expired)
{
	control_t *c = find(control);
	*expired = !c || (now - c->start) * c->parameter[5] >= c->parameter[3];
	return 0;
}

GRANNY_API GrannySetControlPriority(granny_control_t, float)
{
	return 0;
}

GRANNY_API GrannySetAnimationParameter(granny_control_t control, int parameter, double value)
{
	control_t *c = find(control);
	if (c && parameter >= 0 && parameter < 16)
		c->parameter[parameter] = value;
	return 0;
}

GRANNY_API GrannyGetAnimationParameter(granny_control_t control, int parameter, double *value)
{
	control_t *c = find(control);
	*value = c && parameter >= 0 && parameter < 16 ? c->parameter[parameter] : 0.0;
	return 0;
}

GRANNY_API GrannyOpenPose(granny_context_t context, int, granny_pose_t *pose)
{
	pose->context = context;
	pose->id = 1;
	return 0;
}

GRANNY_API GrannyClosePose(granny_pose_t)
{
	return 0;
}

GRANNY_API GrannySetPoseBoneName(granny_pose_t, int, const char *)
{
	return 0;
}

GRANNY_API GrannySetPoseRelative(granny_pose_t, int)
{
	return 0;
}

GRANNY_API GrannySetPoseBonePosition(granny_pose_t, int, const vec3_t *, int)
{
	return 0;
}

GRANNY_API GrannySetPoseBoneOrientationQ(granny_pose_t, int, const quat_t *, int)
{
	return 0;
}

GRANNY_API GrannyCopyPoseBonesFromSequence(granny_pose_t, granny_sequence_t)
{
	return 0;
}

GRANNY_API GrannyAddControlledPose(granny_sequence_t sequence, granny_pose_t, double, granny_control_t *control)
{
	return add(sequence, control);
}
