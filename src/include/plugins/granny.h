// Granny 1.2b (RAD Game Tools, 10-4-2000), the part skmod.dll uses. Function names and argument sizes come from the
// import table of skmod.dll; parameter lists, structures and their names are inferred from the calls.
#ifndef GRANNY_H
#define GRANNY_H
#include "p3/p3_math.h"

#define GRANNY_API extern "C" __declspec(dllimport) int __stdcall

typedef unsigned int granny_context_t;  // a handle number

struct granny_model_t { granny_context_t context; int id; };
struct granny_animation_t { granny_context_t context; int id; };
struct granny_sequence_t { granny_context_t context; int id; };
struct granny_rendering_t { granny_context_t context; int id; };
struct granny_rays_t { granny_context_t context; int id; };
struct granny_pose_t { granny_context_t context; int id; };
struct granny_control_t { granny_context_t context; int sequence; int control; };

struct granny_state_t {  // size 0xcc
	char unk_00[0x18];
	int texture;               // 0x18
	unsigned int mesh_is_new;  // 0x1c
	const float *matrix;       // 0x20
	unsigned int is_deformed;  // 0x24
	unsigned int mesh_cookie;  // 0x28
	char unk_2c[0xc];
	unsigned int vertex_count; // 0x38
	char unk_3c[4];
	const vec3_t *vertices;    // 0x40
	int unk_44;                // 0x44
	char unk_48[0x10];
	const void *data_58;       // 0x58
	char unk_5c[0x14];
	const void *data_70;       // 0x70
	char unk_74[0x14];
	const vec3_t *tcoords;     // 0x88
	char unk_8c[0x14];
	const vec3_t *normals;     // 0xa0
	char unk_a4[8];
	unsigned int face_size;    // 0xac  indices of a face, 3
	unsigned int face_count;   // 0xb0
	int unk_b4;                // 0xb4
	const unsigned short *indices; // 0xb8
	int unk_bc;
	char unk_c0[0xc];
};

struct granny_texture_t {  // size 0x2c or less
	int unk_0;
	const char *name;          // 0x4
	const char *file_name;     // 0x8
	const char *description;   // 0xc
	char unk_10[0x18];
	const void *pixels;        // 0x28
};

struct granny_intersection_t {  // size 0x28
	float point[3];            // 0x0
	float normal[3];           // 0xc
	int unk_18;
	const void *ray;           // 0x1c
	int unk_20;
	const void *bone;          // 0x24
};

struct granny_bone_t {  // size 0xdc
	char unk_00[0x10];
	const char *name;          // 0x10
	const char *file_name;     // 0x14
	const char *description;   // 0x18
	int parent;                // 0x1c
	vec3_t position;           // 0x20
	float axes[9];             // 0x2c
	char unk_50[0x8c];
};

typedef int (__stdcall *granny_open_t)(void *user, const char *name, void **file);
typedef int (__stdcall *granny_close_t)(void *user, void *file);
typedef int (__stdcall *granny_seek_t)(void *user, void *file, int position);
typedef int (__stdcall *granny_read_t)(void *user, void *file, unsigned int size, void *buffer);

GRANNY_API GrannyOpenVersion(const char *version, const char *platform, const char *date, const char *copyright, granny_context_t *context);
GRANNY_API GrannyClose(granny_context_t context);
GRANNY_API GrannySetFilesytem(granny_context_t context, granny_open_t open, granny_close_t close, granny_seek_t seek, granny_read_t read);
GRANNY_API GrannyResetFilesystem(granny_context_t context);
GRANNY_API GrannyExplainErrorCode(int error, const char **text);
GRANNY_API GrannyAdvanceTime(granny_context_t context, double time);
GRANNY_API GrannyGetCurrentTime(granny_context_t context, double *time);
GRANNY_API GrannyAllowTextureFormat(granny_context_t context, int format);
GRANNY_API GrannyGetNewTexturesLeft(granny_context_t context, int *count);
GRANNY_API GrannyLockNextNewTexture(granny_context_t context, granny_texture_t *texture);
GRANNY_API GrannyUnlockNewTexture(granny_texture_t *texture, int user);

GRANNY_API GrannyOpenModel(granny_context_t context, const char *name, granny_model_t *model);
GRANNY_API GrannyCloseModel(granny_model_t model);
GRANNY_API GrannyTransformModel(granny_model_t model, const float *origin, const float *axes);
GRANNY_API GrannyOpenAnimation(granny_context_t context, const char *name, granny_animation_t *anim);
GRANNY_API GrannyCloseAnimation(granny_animation_t anim);
GRANNY_API GrannyTransformAnimation(granny_animation_t anim, const float *origin, const float *axes);

GRANNY_API GrannyOpenSequence(granny_model_t model, granny_sequence_t *sequence);
GRANNY_API GrannyCloseSequence(granny_sequence_t sequence);
GRANNY_API GrannySetSequenceEnabled(granny_sequence_t sequence, int enabled);
GRANNY_API GrannySetSequencePosition(granny_sequence_t sequence, const vec3_t *position);
GRANNY_API GrannyAttachSequence(granny_sequence_t child, int child_bone, granny_sequence_t parent, int parent_bone, int unk_18, int unk_1c);
GRANNY_API GrannyDetachSequence(granny_sequence_t sequence);
GRANNY_API GrannyWearSequence(granny_sequence_t sequence, granny_sequence_t parent);
GRANNY_API GrannyStopWearingSequence(granny_sequence_t sequence);
GRANNY_API GrannyGetBoneIndexFromName(granny_sequence_t sequence, const char *name, int *index);
GRANNY_API GrannyGetBoneCount(granny_sequence_t sequence, int *count);
GRANNY_API GrannyGetBoneState(granny_sequence_t sequence, int bone, int flags, granny_bone_t *state);

GRANNY_API GrannyLockSequenceForRendering(granny_sequence_t sequence, int flags, granny_rendering_t *rendering);
GRANNY_API GrannyUnlockRendering(granny_rendering_t rendering);
GRANNY_API GrannyGetRenderingStatesLeft(granny_rendering_t rendering, unsigned int *count);
GRANNY_API GrannyLockNextRenderingState(granny_rendering_t rendering, granny_state_t *state);
GRANNY_API GrannyUnlockRenderingState(granny_state_t *state);

GRANNY_API GrannyLockSequenceForRayIntersection(granny_sequence_t sequence, const vec3_t *from, const vec3_t *dir, granny_rays_t *rays);
GRANNY_API GrannyGetIntersectionsLeft(granny_rays_t rays, unsigned int *count);
GRANNY_API GrannyGetNextIntersection(granny_rays_t rays, granny_intersection_t *hit);
GRANNY_API GrannyUnlockIntersection(granny_rays_t rays);

GRANNY_API GrannyAddControlledAnimation(granny_sequence_t sequence, granny_animation_t anim, granny_control_t *control);
GRANNY_API GrannyReleaseControlledAnimation(granny_control_t control);
GRANNY_API GrannyRemoveControlledAnimation(granny_control_t control);
GRANNY_API GrannyHasControlExpired(granny_control_t control, int *expired);
GRANNY_API GrannySetControlPriority(granny_control_t control, float priority);
GRANNY_API GrannySetAnimationParameter(granny_control_t control, int parm, double value);
GRANNY_API GrannyGetAnimationParameter(granny_control_t control, int parm, double *value);

GRANNY_API GrannyOpenPose(granny_context_t context, int bone_count, granny_pose_t *pose);
GRANNY_API GrannyClosePose(granny_pose_t pose);
GRANNY_API GrannySetPoseBoneName(granny_pose_t pose, int bone, const char *name);
GRANNY_API GrannySetPoseRelative(granny_pose_t pose, int relative);
GRANNY_API GrannySetPoseBonePosition(granny_pose_t pose, int bone, const vec3_t *position, int flags);
GRANNY_API GrannySetPoseBoneOrientationQ(granny_pose_t pose, int bone, const quat_t *rotation, int flags);
GRANNY_API GrannyCopyPoseBonesFromSequence(granny_pose_t pose, granny_sequence_t sequence);
GRANNY_API GrannyAddControlledPose(granny_sequence_t sequence, granny_pose_t pose, double time, granny_control_t *control);

#endif
