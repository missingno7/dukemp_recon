// The object behind a "granny" handle. No original name survives; names are ours, except the names of the result codes (table of texts at 0x5f1c8),
// of the handle types (call log) and of the classes with RTTI.
#ifndef GRANNY_SESSION_H
#define GRANNY_SESSION_H
#include "granny/array.h"
#include "granny/call_log.h"
#include "granny/counted.h"
#include "granny/handlers.h"
#include "granny/list.h"
#include "granny/mesh.h"
#include "granny/motion.h"
#include "granny/skeleton.h"
#include "granny/texture.h"
#include "granny/owned_pointer.h"
#include "granny/streams.h"
#include "granny/system_clock.h"
#include "granny/texture_store.h"

enum {                                                           // the type has no name: it is thrown as `.?AW4__unnamed@@`
	GrannyOK = 0,
	GrannyUnknownError = 1,
	GrannyOutOfHandles = 2,
	GrannyOutOfMemory = 3,
	GrannyInvalidCall = 4,
	GrannyInvalidPointer = 5,
	GrannyInvalidHandle = 6,
	GrannyInvalidIndex = 7,
	GrannyInvalidFlags = 8,
	GrannyInvalidString = 9,
	GrannyMismatchedHandles = 10,
	GrannyMismatchedVersions = 11,
	GrannyNoTextureFormats = 12,
	GrannyUnableToReadFromFile = 13,
	GrannyUnableToParseFile = 14,
	GrannyOperationFailure = 18
};

typedef uint32 granny;                                           // type name from the log (0x6e03c)
struct granny_model {                                            // 8 bytes
	granny Granny;
	uint32 Model;
};
struct granny_animation {
	granny Granny;
	uint32 Animation;
};
struct granny_sequence {                                         // 8 bytes (GrannyOpenSequence reports the size to the log)
	granny Granny;
	uint32 Sequence;
};
struct granny_control {                                          // 12 bytes
	granny Granny;
	uint32 Sequence;
	uint32 Control;
};
struct vertex_array {                                            // 0x18 bytes, one array of a mesh for the application
	uint32 Present;                                              // 0x00
	uint32 Type;                                                 // 0x04, 6: real32, 3: uint16
	uint32 ComponentCount;                                       // 0x08
	uint32 Count;                                                // 0x0c
	uint32 field_10;                                             // 0x10, always 0
	void const *Data;                                            // 0x14
};
struct rendering_state {                                         // 0xcc bytes
	granny_sequence Lock;                                        // 0x00
	granny_sequence Sequence;                                    // 0x08
	uint32 Present;                                              // 0x10, what the application asked for
	uint32 TextureUnknown;                                       // 0x14, the application has not taken the texture yet
	uint32 TextureCookie;                                        // 0x18
	uint32 MeshIsNew;                                            // 0x1c, the arrays are not those of the state before
	real32 const *Matrix;                                        // 0x20
	uint32 IsDeformed;                                           // 0x24, 0: the application holds the mesh, only the matrix is needed
	uint32 MeshCookie;                                           // 0x28
	vertex_array Points;                                         // 0x2c
	vertex_array field_44;                                       // 0x44
	vertex_array field_5c;                                       // 0x5c, the same array as the one before
	vertex_array field_74;                                       // 0x74
	vertex_array Normals;                                        // 0x8c
	vertex_array Triangles;                                      // 0xa4
	uint32 SourceBlend;                                          // 0xbc, 6 and 7 with an alpha channel, 1 and 0 without
	uint32 DestinationBlend;                                     // 0xc0
	uint32 field_c4;                                             // 0xc4
	uint32 field_c8;                                             // 0xc8
};

enum {                                                           // the bits of Present in a granny_transform_state
	PositionPresent = 0x1,
	RotationMatrixPresent = 0x2,
	RotationPresent = 0x4,
	ScalePresent = 0x8,
	MatrixPresent = 0x10,
	RadiusPresent = 0x20,
	BoxPresent = 0x40,
	OrientedBoxPresent = 0x80,
	LocalTransform = 0x100                                       // from the parent, not from the root
};
struct granny_transform_state {                                  // 0xdc bytes, the type name is from the log
	granny_sequence Sequence;                                    // 0x00
	uint32 Bone;                                                 // 0x08
	uint32 Present;                                              // 0x0c
	char const *Name;                                            // 0x10
	char const *field_14;                                        // 0x14
	char const *field_18;                                        // 0x18
	uint32 ParentIndex;                                          // 0x1c
	real32 Position[3];                                          // 0x20
	real32 RotationMatrix[9];                                    // 0x2c
	real32 Rotation[4];                                          // 0x50
	real32 Scale[9];                                             // 0x60
	real32 Matrix[9];                                            // 0x84, rotation and scale
	real32 Radius;                                               // 0xa8
	real32 BoxMinimum[3];                                        // 0xac
	real32 BoxMaximum[3];                                        // 0xb8
	real32 OrientedBoxPosition[3];                               // 0xc4
	real32 OrientedBoxExtent[3];                                 // 0xd0
};

struct ray_part {                                                // 0x20 bytes
	real32 Origin[3];                                            // 0x00
	real32 Direction[3];                                         // 0x0c, as it was given
	uint32 Entering;                                             // 0x18, else the ray leaves the mesh here
	real32 Distance;                                             // 0x1c
};
struct bone_part {                                               // 0x0c bytes
	granny_sequence Sequence;                                    // 0x00
	uint32 Bone;                                                 // 0x08
};
struct intersection_info {                                       // 0x28 bytes, what GetNextIntersection gives out
	real32 Position[3];                                          // 0x00
	real32 Normal[3];                                            // 0x0c
	uint32 field_18;                                             // 0x18, always 0
	ray_part const *Ray;                                         // 0x1c
	uint32 field_20;                                             // 0x20, always 1
	bone_part const *Bone;                                       // 0x24
};
struct intersection_record : intersection_info {                 // 0x54 bytes; the two pointers are set to the two parts
	ray_part OwnRay;                                             // 0x28
	bone_part OwnBone;                                           // 0x48
};
struct granny_pose {
	granny Granny;
	uint32 Pose;
};

struct granny_new_texture {                                      // 0x2c bytes, the type name is from the log
	granny Granny;                                               // 0x00
	char const *Name;                                            // 0x04
	char const *FileName;                                        // 0x08
	char const *Description;                                     // 0x0c
	uint32 Format;                                               // 0x10, index into TextureLayouts
	uint32 Width;                                                // 0x14
	uint32 Height;                                               // 0x18
	uint32 PixelSize;                                            // 0x1c
	uint32 Stride;                                               // 0x20
	uint32 Size;                                                 // 0x24
	uint8 const *Pixels;                                         // 0x28
};

class pose;
namespace cas {

class animation_affector;
class rst_controller;                                            // an animation, 0x60 bytes

class bink_texture_handler : public texture_handler {            // 4 bytes, vtable 0x60354, unit 0x3c280; the class has no RTTI, its name is ours
public:
	texture_handler *Find(texture_data const &Source);
	texture_handler *GetLayout(texture_data const &Source, void const *Data, image_layout &Layout);
	texture_handler *GetLayoutAs(texture_data const &Source, void const *Data, image_layout const &Wanted, image_layout &Layout);
	texture_handler *Convert(texture_data const &Source, void const *Data, image_layout const &Wanted, void *To);
	bink_texture_handler();                                      // 0x3c6c0
	~bink_texture_handler();
};

}
class controller;                                                // 0x38 bytes, unit 0x16de0

// The records behind the handles.
struct model_entry {                                             // 0x24 bytes
	model_entry(owned_pointer<skeleton> &NewSkeleton) : Skeleton(NewSkeleton) { MemorySet(UserData, 0, sizeof(UserData)); }

	owned_pointer<skeleton> Skeleton;
	uint32 UserData[8];
};
struct animation_entry {                                         // 0x24 bytes
	animation_entry(reference<cas::rst_controller> const &NewAnimation) : Animation(NewAnimation) { MemorySet(UserData, 0, sizeof(UserData)); }

	reference<cas::rst_controller> Animation;
	uint32 UserData[8];
};
struct sequence_entry {                                          // 0x24 bytes
	sequence_entry(skeleton *NewObject) : Object(NewObject) { MemorySet(UserData, 0, sizeof(UserData)); }
	~sequence_entry() {}
	skeleton *GetObject() const { return Object; }

	skeleton *Object;                                            // the controller owns it
	uint32 UserData[8];
};
struct control_entry {                                           // 0x24 bytes
	control_entry(cas::animation_affector *NewAffector) : Affector(NewAffector) { MemorySet(UserData, 0, sizeof(UserData)); }
	~control_entry() {}
	cas::animation_affector *GetAffector() const { return Affector; }

	cas::animation_affector *Affector;
	uint32 UserData[8];
};
struct pose_entry {                                              // 0x24 bytes
	pose_entry(pose *NewPose) : Pose(NewPose) { MemorySet(UserData, 0, sizeof(UserData)); }
	~pose_entry() {}
	pose *GetPose() const { return Pose; }

	pose *Pose;
	uint32 UserData[8];
};

enum {                                                           // how a new value of a pose goes together with the old one
	ReplaceOperation,
	AddOperation,                                                // the new value after the old one
	TransformOperation                                           // the old transform after the new value
};

enum { TextureFormatCount = 16 };
extern image_layout const TextureLayouts[TextureFormatCount];    // 0x6f658, the pixel formats the application can ask for

enum {                                                           // the numbers of the values of an animation, names ours
	StartTimeParameter,
	EndTimeParameter,
	SpeedParameter,
	LoopCountParameter,
	WeightParameter,
	StartWeightParameter,
	EaseInParameter,
	EndWeightParameter,
	EaseOutParameter
};

// The numbers handed out as handles. PROVEN: the last number (0x6f1d4) and the eight steps (0x6f1d8) stand together in .data. HYPOTHESIS: they are one object,
// and GetLast; with it all eight users of AddHandle are equal (the size of AddHandle decides what the compiler expands in them).
struct handle_source {                                           // 0x24 bytes
	uint32 const &GetLast() const { return Last; }

	uint32 Last;                                                 // 0x00
	uint32 Steps[8];                                             // 0x04
};

extern handle_source Handles;                                    // 0x6f1d4

inline void SetSequence(granny_control &Control, granny_sequence const &Sequence) { Control.Sequence = Sequence.Sequence; }

template <class V> inline bool IsFreeHandle(splay_tree<uint32, V> &Tree, uint32 const &Handle)
{
	return Tree.Search(Handle) == Tree.End();
}

// Gives the object a number that no other object of the tree has; the step depends on where the object lies.
template <class V> inline bool AddHandle(splay_tree<uint32, V> &Tree, uint32 &Handle, V const &Object)
{
	bool Free = false;
	for (uint32 Try = 0; !Free && Try < 0x1000; ++Try) {
		uint32 Address = (uint32)Object;
		uint32 Index = Address >> 2;
		Index &= 7;
		Handles.Last = Handles.GetLast() + Handles.Steps[Index];
		Free = IsFreeHandle(Tree, Handles.GetLast());
	}
	if (Free) {
		Handle = Handles.GetLast();
		Tree.Set(Handle, Object);
	}
	return Free;
}

class session {                                                  // 0x270 bytes
public:
	session(call_log_entry &Call);                                                  // 0x38540
	~session();                                                                     // 0x38c90

	bool ResetFileSystem(void *Context);                                            // 0x38bc0
	granny_result SetFilesystem(open_callback Open, close_callback Close, seek_callback Seek, read_callback Read, call_log_entry &Call);   // 0x32bf0
	granny_result ResetFilesystem(call_log_entry &Call);                            // 0x32c20
	granny_result OpenModel(granny_model *Model, char const *FileName, call_log_entry &Call);       // 0x31f00
	granny_result OpenAnimation(granny_animation *Animation, char const *FileName, call_log_entry &Call);   // 0x32310
	granny_result OpenSequence(granny_sequence *Sequence, granny_model const &Model, call_log_entry &Call);  // 0x326b0
	granny_result CloseSequence(granny_sequence const &Sequence, call_log_entry &Call);     // 0x32b10
	granny_result GetUserData(uint32 *Data, uint32 Index, call_log_entry &Call);    // 0x32c50
	granny_result SetUserData(uint32 Data, uint32 Index, call_log_entry &Call);     // 0x32c70
	granny_result GetModelUserData(uint32 *Data, uint32 Index, granny_model Model, call_log_entry &Call);   // 0x32c90
	granny_result SetModelUserData(uint32 Data, uint32 Index, granny_model Model, call_log_entry &Call);    // 0x32d10
	granny_result GetAnimationUserData(uint32 *Data, uint32 Index, granny_animation Animation, call_log_entry &Call);       // 0x32d90
	granny_result SetAnimationUserData(uint32 Data, uint32 Index, granny_animation Animation, call_log_entry &Call);        // 0x32e10
	granny_result GetSequenceUserData(uint32 *Data, uint32 Index, granny_sequence Sequence, call_log_entry &Call);  // 0x32e90
	granny_result SetSequenceUserData(uint32 Data, uint32 Index, granny_sequence Sequence, call_log_entry &Call);   // 0x32f10
	granny_result GetControlUserData(uint32 *Data, uint32 Index, granny_control Control, call_log_entry &Call);     // 0x32f90
	granny_result OpenPose(granny Granny, uint32 BoneCount, granny_pose *Pose, call_log_entry &Call);       // 0x33010
	granny_result SetPoseRelative(granny_pose const &Pose, uint32 Relative, call_log_entry &Call);  // 0x33280
	granny_result SetPoseBoneName(granny_pose const &Pose, uint32 Bone, char const *Name, call_log_entry &Call);    // 0x33300
	granny_result GetPoseBoneIndexFromName(granny_pose const &Pose, char const *Name, uint32 *Bone, call_log_entry &Call);  // 0x333d0
	granny_result CopyPoseBoneFromSequence(granny_pose const &Pose, granny_sequence const &Sequence, uint32 Bone, call_log_entry &Call);    // 0x334a0
	granny_result CopyPoseBonesFromSequence(granny_pose const &Pose, granny_sequence const &Sequence, call_log_entry &Call);        // 0x33570
	granny_result SetPoseBonePosition(granny_pose const &Pose, uint32 Bone, real32 const *Position, uint32 Operation, call_log_entry &Call);        // 0x33660
	granny_result SetPoseBoneOrientationQ(granny_pose Pose, uint32 Bone, real32 const *Orientation, uint32 Operation, call_log_entry &Call);        // 0x33730
	granny_result AddControlledPose(granny_sequence Sequence, granny_pose Pose, real64 Duration, granny_control *Control, call_log_entry &Call);    // 0x33c00
	granny_result GetSequenceEnabled(uint32 *Enabled, granny_sequence const &Sequence, call_log_entry &Call);       // 0x341a0
	granny_result GetSequenceAccumulating(uint32 *Accumulating, granny_sequence const &Sequence, call_log_entry &Call);     // 0x34280
	granny_result SetSequenceAccumulating(uint32 Accumulating, granny_sequence const &Sequence, call_log_entry &Call);      // 0x342f0
	granny_result AddAnimation(granny_sequence const &Sequence, granny_animation const &Animation, call_log_entry &Call);   // 0x345c0
	granny_result AddControlledAnimation(granny_control *Control, granny_sequence const &Sequence, granny_animation const &Animation, call_log_entry &Call);        // 0x34690
	granny_result RemoveControlledAnimation(granny_control const &Control, call_log_entry &Call);   // 0x34ef0
	granny_result RemoveUncontrolledAnimations(granny_sequence const &Sequence, call_log_entry &Call);      // 0x34ff0
	granny_result GetAnimationParameter(real64 *Value, uint32 Parameter, granny_control const &Control, call_log_entry &Call);      // 0x35060
	granny_result SetAnimationParameter(real64 Value, uint32 Parameter, granny_control const &Control, call_log_entry &Call);       // 0x35200
	granny_result LockNextNewTexture(granny_new_texture *Texture, call_log_entry &Call);    // 0x355c0
	granny_result GetExpiredTexturesLeft(uint32 *Count, call_log_entry &Call);      // 0x356b0
	granny_result GetNextExpiredTextureCookie(uint32 *Cookie, call_log_entry &Call);        // 0x356d0
	granny_result RenewAllTextures(call_log_entry &Call);                           // 0x35750
	granny_result GetPreference(uint32 *Value, uint32 Preference, call_log_entry &Call);    // 0x38350
	granny_result SetPreference(uint32 Value, uint32 Preference, call_log_entry &Call);     // 0x383f0
	granny_result RegisterTextureHandler(cas::texture_handler *Handler, call_log_entry &Call);      // 0x38500
	granny_result RegisterTextureConverter(cas::texture_converter *Converter, call_log_entry &Call);        // 0x38520
	granny_result LockNextRenderingState(rendering_state *State, granny_sequence const &Lock, call_log_entry &Call);       // 0x35fa0
	granny_result TransformModel(granny_model const &Model, real32 const *Move, real32 const *Matrix, call_log_entry &Call);        // 0x368f0
	granny_result TransformAnimation(granny_animation const &Animation, real32 const *Move, real32 const *Matrix, call_log_entry &Call);    // 0x36af0
	granny_result GetBoneState(granny_transform_state *State, granny_sequence const &Sequence, uint32 Bone, uint32 Present, call_log_entry &Call);      // 0x36fa0
	granny_result LockSequenceForRayIntersection(granny_sequence const &Sequence, real32 const *Origin, real32 const *Direction, granny_sequence *Lock, call_log_entry &Call);   // 0x37780
	granny_result OpenInvisibleSequence(granny_sequence *Sequence, call_log_entry &Call);   // 0x328f0
	granny_result GetCurrentTime(real64 *Time, call_log_entry &Call);               // 0x35520
	granny_result AdvanceTime(real32 Time, call_log_entry &Call);                   // 0x35540
	granny_result AllowTextureFormat(uint32 Format, uint32 Allowed, call_log_entry &Call);  // 0x35580
	granny_result GetNewTexturesLeft(uint32 *Count, call_log_entry &Call);          // 0x355a0
	granny_result CloseModel(granny_model const &Model, call_log_entry &Call);      // 0x32210
	granny_result CloseAnimation(granny_animation const &Animation, call_log_entry &Call);   // 0x325b0
	granny_result ClosePose(granny_pose const &Pose, call_log_entry &Call);         // 0x33180
	granny_result LockSequenceForRendering(granny_sequence const &Sequence, uint32 Present, granny_sequence *Lock, call_log_entry &Call);   // 0x35d00
	granny_result UnlockRendering(granny_sequence const &Lock, call_log_entry &Call);   // 0x35dd0
	granny_result GetRenderingStatesLeft(uint32 *Count, granny_sequence const &Lock, call_log_entry &Call);   // 0x35ef0
	granny_result UnlockRenderingState(rendering_state const *State, call_log_entry &Call);   // 0x36640
	granny_result SetControlPriority(granny_control const &Control, real32 Priority, call_log_entry &Call);   // 0x354b0
	granny_result HasControlExpired(uint32 *Expired, granny_control const &Control, call_log_entry &Call);   // 0x34d40
	granny_result SetSequencePosition(granny_sequence const &Sequence, real32 const *Position, call_log_entry &Call);   // 0x37f90
	granny_result SetSequenceEnabled(uint32 Enabled, granny_sequence const &Sequence, call_log_entry &Call);   // 0x34210
	granny_result DetachSequence(granny_sequence const &Sequence, call_log_entry &Call);   // 0x34100
	granny_result WearSequence(granny_sequence const &Wearer, granny_sequence const &Worn, call_log_entry &Call);   // 0x33ee0
	granny_result StopWearingSequence(granny_sequence const &Sequence, call_log_entry &Call);   // 0x33fb0
	granny_result AttachSequence(granny_sequence const &Sequence, uint32 Bone, granny_sequence const &Other, uint32 OtherBone, uint32 Degrees, uint32 OtherDegrees, call_log_entry &Call);   // 0x33fd0
	granny_result GetBoneCount(uint32 *Count, granny_sequence const &Sequence, call_log_entry &Call);   // 0x36e80
	granny_result GetBoneIndexFromName(uint32 *Index, char const *Name, granny_sequence const &Sequence, call_log_entry &Call);   // 0x36f00
	granny_result UnlockNewTexture(granny_new_texture const *Texture, uint32 Cookie, call_log_entry &Call);   // 0x35680
	granny_result FinishNewTexture(granny_new_texture const *Texture, uint32 const &Cookie, call_log_entry &Call);   // 0x394e0
	granny_result GetNextIntersection(granny_sequence const &Sequence, intersection_info *Result, call_log_entry &Call);   // 0x37e70
	granny_result UnlockIntersection(granny_sequence const &Sequence, call_log_entry &Call);   // 0x37f20
	granny_result GetIntersectionsLeft(granny_sequence const &Sequence, uint32 *Count, call_log_entry &Call);   // 0x37e30
	granny_result ReleaseControlledAnimation(granny_control const &Control, call_log_entry &Call);   // 0x34de0
	granny_result LockRenderingStateTexture(granny_new_texture *Texture, rendering_state *State, call_log_entry &Call);   // 0x364e0
	granny_result UnlockRenderingStateTexture(granny_new_texture *Texture, rendering_state *State, uint32 Cookie, call_log_entry &Call);   // 0x36590
	granny_result GetToolCoordinateSystemForModel(granny_model const &Model, real32 *Position, real32 *Orientation, call_log_entry &Call);   // 0x36790
	granny_result GetToolCoordinateSystemForAnimation(granny_animation const &Animation, real32 *Position, real32 *Orientation, call_log_entry &Call);   // 0x36810
	granny_result RecommendTransform(real32 const *First, real32 const *Second, real32 const *Third, real32 const *Fourth, real32 *Rotation, real32 *Translation, call_log_entry &Call);   // 0x36c70
	granny_result GetNewMeshesLeft(uint32 *Count, call_log_entry &Call);   // 0x35770
	granny_result LockNextNewMesh(uint32 Present, rendering_state *State, call_log_entry &Call);   // 0x35810
	granny_result UnlockNewMesh(rendering_state const *State, uint32 Cookie, call_log_entry &Call);   // 0x359c0
	granny_result GetExpiredMeshesLeft(uint32 *Count, call_log_entry &Call);   // 0x35b00
	granny_result GetNextExpiredMeshCookie(uint32 *Cookie, call_log_entry &Call);   // 0x35ba0
	granny_result RenewAllMeshes(call_log_entry &Call);   // 0x35c50
	granny_result AddControlledRebasedAnimation(granny_control *Control, granny_sequence const &Sequence, granny_animation const &Animation, granny_model const &From, granny_model const &To, call_log_entry &Call);   // 0x34860
	granny_result AddControlledIK(granny_control *Control, granny_sequence const &Sequence, uint32 FirstBone, uint32 LastBone, granny_sequence const &Target, uint32 TargetBone, real64 Duration, call_log_entry &Call);   // 0x34a80
	granny_result SetSequenceOrientationQ(granny_sequence const &Sequence, real32 const *Orientation, call_log_entry &Call);   // 0x38020
	granny_result SetSequenceOrientationM(granny_sequence const &Sequence, real32 const *Orientation, call_log_entry &Call);   // 0x38120
	granny_result SetPoseBoneOrientationM(granny_pose Pose, uint32 Bone, real32 const *Orientation, uint32 Operation, call_log_entry &Call);   // 0x33860
	granny_result SetPoseBoneScaleShearM(granny_pose Pose, uint32 Bone, real32 const *ScaleShear, uint32 Operation, call_log_entry &Call);   // 0x33ad0
	granny_result SplitSequence(granny_sequence Sequence, uint32 Bone, granny_sequence *Result, call_log_entry &Call);   // 0x34360
	granny_result GetBoneTreeState(granny_transform_state *State, granny_sequence const &Sequence, uint32 Bone, uint32 Present, call_log_entry &Call);   // 0x37220
	granny_result GetPoseUserData(granny_pose Pose, uint32 *Data, uint32 Index, call_log_entry &Call);   // 0x33e60

private:
	cas::animation_affector *Play(skeleton *Object, animation_entry *Animation, skeleton *From, skeleton *To);      // 0x390b0
	granny_result StartNewTexture(granny_new_texture *Texture, reference<texture> const &Source, call_log_entry &Call);     // 0x391c0
	void WriteMatrix(real32 *To, matrix3 const &From, uint32 Order);                // 0x39660
	void WriteMatrix(real32 (*To)[4], matrix3 const &From, vector3 const &Position, uint32 Order);  // 0x396b0
	void AddBoxCorners(vector3 &Smallest, vector3 &Largest, vector3 const &Position, matrix3 const &Matrix, vector3 const &Extent); // 0x39790
	void WriteBone(granny_transform_state &State, transform const &Local, matrix_transform const &World);       // 0x39cd0
	bool CopyBone(pose *Pose, skeleton *Object, uint32 Bone);                       // 0x3a070
	void Combine(transform const &Old, uint32 Operation, vector3 &Position);        // 0x3a3d0
	void Combine(transform const &Old, uint32 Operation, quaternion &Rotation);     // 0x3a670

	win32_system_clock Clock;                                    // 0x00
	owned_pointer<cas::file_system> FileSystem;                  // 0x10
	cas::raw_motion_handler RawMotionHandler;                    // 0x14
	cas::bspline_motion_handler BsplineMotionHandler;            // 0x18
	cas::motion_handler_proxy MotionHandlers;                    // 0x1c
	cas::texture_converter_proxy TextureConverters;              // 0x30
	cas::arbitrary_texture_converter ArbitraryConverter;         // 0x44
	cas::texture_handler_proxy TextureHandlers;                  // 0x48
	cas::raw_texture_handler RawTextureHandler;                  // 0x5c
	cas::bink_texture_handler BinkTextureHandler;                // 0x60
	cas::s3_texture_handler S3TextureHandler;                    // 0x64
	owned_pointer<collection<texture> > Textures;                // 0x68
	owned_pointer<texture_store> TextureStore;                   // 0x6c
	owned_pointer<collection<mesh> > Meshes;                     // 0x70
	owned_pointer<collection<cas::rst_controller> > Animations;            // 0x74
	owned_pointer<controller> Controller;                        // 0x78
	splay_tree<uint32, model_entry *> Models;                    // 0x7c
	splay_tree<uint32, animation_entry *> AnimationEntries;      // 0x88
	splay_tree<uint32, sequence_entry *> Sequences;              // 0x94
	splay_tree<uint32, control_entry *> Controls;                // 0xa0
	splay_tree<uint32, pose_entry *> Poses;                      // 0xac
	granny_sequence *Intersected;                                // 0xb8, the lock of the application
	intersection_record Intersection;                            // 0xbc, the one given out last
	list<intersection_record> Intersections;                     // 0x110
	granny_new_texture const *PendingTexture;                    // 0x170
	owned_pointer<uint8> TexturePixels;                          // 0x174
	owned_pointer<read_lock<texture> > TextureLock;                   // 0x178
	skeleton *Rendering;                                         // 0x17c, the object of the rendering lock
	uint32 RenderingPresent;                                     // 0x180
	uint32 StatesLeft;                                           // 0x184
	skeleton_mesh *RenderingMesh;                                // 0x188
	uint32 RenderingTriangles;                                   // 0x18c
	rendering_state *LockedState;                                // 0x190
	owned_pointer<read_lock<mesh> > MeshLock;                         // 0x194
	array<uint16> field_198;                                     // 0x198, never filled
	array<mesh_point> DeformedPoints;                            // 0x1a0, of the locked mesh
	array<mesh_point> DeformedNormals;                           // 0x1a8
	real32 RigidMatrix[4][4];                                    // 0x1b0, of a mesh with one bone
	uint32 NewMeshTriangles;                                     // 0x1f0, triangle lists of the first new mesh that are done
	rendering_state *LockedNewMesh;                              // 0x1f4
	owned_pointer<read_lock<mesh> > NewMeshLock;                 // 0x1f8
	uint32 ExpiredMeshTriangles;                                 // 0x1fc
	uint32 TextureFormats[TextureFormatCount];                   // 0x200, not 0: the application takes textures of this format
	uint32 InputOrder;                                           // 0x240, the four preferences; order of matrices that come in, 1: columns
	uint32 OutputOrder;                                          // 0x244, of matrices that go out
	uint32 RigidOrder;                                           // 0x248, of the matrix of a rigid mesh
	uint32 NormalizeNormals;                                     // 0x24c
	uint32 UserData[8];                                          // 0x250
};

#endif
