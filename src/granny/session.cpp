// granny.dll 0x31c60-0x3ae00: the object behind a "granny" handle. The file name is ours.
#include <math.h>
#include <windows.h>
#undef GetCurrentTime
#include "granny/geometry_constants.h"
#include "granny/session.h"
#include "granny/controller.h"
#include "granny/pose.h"
#include "granny/animation_affector.h"
#include "granny/skeleton.h"
#include "granny/motion.h"
#include "granny/pose_affector.h"
#include "granny/rst_affector.h"
#include "granny/section_file.h"
#include "granny/skeleton_reader.h"

bool ReadSkeleton(mesh_store &Meshes, skeleton &Skeleton, texture_store &Textures, section_file &File);         // 0x113e0

bool IntersectTriangle(vector3 const &Origin, vector3 const &Direction, vector3 const &A, vector3 const &B, vector3 const &C, real32 &T, real32 &U, real32 &V);        // 0x311a0

static real32 const IdentityMatrix[16] = {                       // 0x6f618
	1.0f, 0.0f, 0.0f, 0.0f,
	0.0f, 1.0f, 0.0f, 0.0f,
	0.0f, 0.0f, 1.0f, 0.0f,
	0.0f, 0.0f, 0.0f, 1.0f
};

// Only kind, pixel size, shifts and bits count here; the order is that of the format numbers of the application.
image_layout const TextureLayouts[TextureFormatCount] = {        // 0x6f658
	{0, 0, 0, 0, 0, 0, {0, 0, 0, 0}, {0, 0, 0, 0}},
	{0, 0, 0, 0, 0, 4, {0, 8, 16, 24}, {8, 8, 8, 8}},
	{0, 0, 0, 0, 0, 2, {0, 5, 10, 15}, {5, 5, 5, 1}},
	{0, 0, 0, 0, 0, 2, {0, 4, 8, 12}, {4, 4, 4, 4}},
	{0, 0, 0, 0, 0, 3, {0, 8, 16, 0}, {8, 8, 8, 0}},
	{0, 0, 0, 0, 0, 2, {0, 5, 11, 0}, {5, 6, 5, 0}},
	{0, 0, 0, 0, 0, 2, {0, 5, 10, 0}, {5, 5, 5, 0}},
	{0, 0, 0, 0, 0, 4, {16, 8, 0, 24}, {8, 8, 8, 8}},
	{0, 0, 0, 0, 0, 2, {10, 5, 0, 15}, {5, 5, 5, 1}},
	{0, 0, 0, 0, 0, 2, {8, 4, 0, 12}, {4, 4, 4, 4}},
	{0, 0, 0, 0, 0, 3, {16, 8, 0, 0}, {8, 8, 8, 0}},
	{0, 0, 0, 0, 0, 2, {11, 5, 0, 0}, {5, 6, 5, 0}},
	{0, 0, 0, 0, 0, 2, {10, 5, 0, 0}, {5, 5, 5, 0}},
	{0, 0, 0, 0, 2, 4, {16, 8, 0, 24}, {8, 8, 8, 8}},
	{0, 0, 0, 0, 3, 4, {16, 8, 0, 24}, {8, 8, 8, 8}},
	{0, 0, 0, 0, 4, 4, {16, 8, 0, 24}, {8, 8, 8, 8}}
};

static vector3 const LargestVector(Largest(0.0f), Largest(0.0f), Largest(0.0f));
static vector3 const SmallestVector = -LargestVector;

template <class T> inline T Minimum(T A, T B)
{
	return A < B ? A : B;
}

template <class T> inline T Maximum(T A, T B)
{
	return A > B ? A : B;
}

inline vector3 &operator+=(vector3 &A, vector3 const &B)
{
	for (uint32 Index = 0; Index < 3; ++Index) {
		A[Index] += B[Index];
	}
	return A;
}

inline vector3 GetColumn(matrix3 const &A, uint32 Column)
{
	vector3 Result;
	for (uint32 Row = 0; Row < 3; ++Row) {
		Result[Row] = A[Row][Column];
	}
	return Result;
}

inline real32 Length(quaternion const &Q)
{
	real32 Sum = Q[0] * Q[0];
	for (uint32 Index = 1; Index < 4; ++Index) {
		Sum += Q[Index] * Q[Index];
	}
	return (real32)sqrt(Sum);
}

inline quaternion &operator*=(quaternion &Q, real32 Scale)
{
	for (uint32 Index = 0; Index < 4; ++Index) {
		Q[Index] *= Scale;
	}
	return Q;
}

static bool IsOrder(uint32 Value);
static uint32 __stdcall OpenDefaultFile(void *Context, char const *Name, void **File);
static uint32 __stdcall CloseDefaultFile(void *Context, void *File);
static uint32 __stdcall SeekDefaultFile(void *Context, void *File, uint32 Position);
static uint32 __stdcall ReadDefaultFile(void *Context, void *File, uint32 Size, void *Buffer);

handle_source Handles = {0x82ca5e28, {5, 13, 2, 17, 1, 7, 11, 3}};

inline bool IsPositive(real64 Value) { return Value > 0.00001; }

inline real32 Absolute(real32 Value) { return (real32)fabs(Value); }

inline real32 Length(vector3 const &A) { return (real32)sqrt(Dot(A, A)); }
inline vector3 &operator/=(vector3 &A, real32 B) { return A *= 1.0f / B; }
inline vector3 operator/(vector3 const &A, real32 B) { return A * (1.0f / B); }

granny_result session::OpenModel(granny_model *Model, char const *FileName, call_log_entry &Call)
{
	owned_pointer<skeleton> Skeleton(true, false, new skeleton);
	if (Skeleton.GetPointer()) {
		owned_pointer<cas::read_stream> Stream(FileSystem.GetPointer()->Open(FileName));
		if (Stream.GetPointer()) {
			section_file File(Stream.GetPointer());
			if (ReadSkeleton((mesh_store &)*Controller.GetPointer(), *Skeleton.GetPointer(), *TextureStore.GetPointer(), File)) {
				model_entry *Entry = new model_entry(Skeleton);
				if (AddHandle(Models, Model->Model, Entry)) {
					return Call.End(GrannyOK);
				}
				delete Entry;
				return Call.End(GrannyOutOfHandles);
			} else {
				return Call.End(GrannyUnableToParseFile);
			}
		} else {
			return Call.End(GrannyUnableToReadFromFile);
		}
	} else {
		return Call.End(GrannyOutOfMemory);
	}
}

granny_result session::CloseModel(granny_model const &Model, call_log_entry &Call)
{
	model_entry *Entry;
	if (Models.Take(Model.Model, Entry)) {
		delete Entry;
		return Call.End(GrannyOK);
	}
	return Call.End(GrannyInvalidHandle);
}

granny_result session::OpenAnimation(granny_animation *Animation, char const *FileName, call_log_entry &Call)
{
	owned_pointer<cas::rst_controller> New(true, false, new cas::rst_controller);
	if (New.GetPointer()) {
		if (New.GetPointer()->Load(*FileSystem.GetPointer(), FileName, MotionHandlers)) {
			animation_entry *Entry = new animation_entry(Animations.GetPointer()->Add(New));
			if (AddHandle(AnimationEntries, Animation->Animation, Entry)) {
				return Call.End(GrannyOK);
			}
			delete Entry;
			return Call.End(GrannyOutOfHandles);
		} else {
			return Call.End(GrannyUnableToReadFromFile);
		}
	} else {
		return Call.End(GrannyOutOfMemory);
	}
}

granny_result session::CloseAnimation(granny_animation const &Animation, call_log_entry &Call)
{
	animation_entry *Entry;
	if (AnimationEntries.Take(Animation.Animation, Entry)) {
		delete Entry;
		return Call.End(GrannyOK);
	}
	return Call.End(GrannyInvalidHandle);
}

granny_result session::OpenSequence(granny_sequence *Sequence, granny_model const &Model, call_log_entry &Call)
{
	model_entry *Source;
	if (!Models.Get(Model.Model, Source)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *Original = Source->Skeleton.GetPointer();
	owned_pointer<skeleton> Object(Original->Copy(*Controller.GetPointer()));
	if (Object.GetPointer()) {
		if (Controller.GetPointer()->Add(Object)) {
			sequence_entry *Entry = new sequence_entry(Object.GetPointer());
			if (AddHandle(Sequences, Sequence->Sequence, Entry)) {
				return Call.End(GrannyOK);
			}
			return Call.End(GrannyOutOfHandles);
		} else {
			return Call.End(GrannyOutOfMemory);
		}
	} else {
		return Call.End(GrannyOutOfMemory);
	}
}

granny_result session::OpenInvisibleSequence(granny_sequence *Sequence, call_log_entry &Call)
{
	owned_pointer<skeleton> Object(true, false, new skeleton);
	if (Object.GetPointer()) {
		if (Controller.GetPointer()->Add(Object)) {
			sequence_entry *Entry = new sequence_entry(Object.GetPointer());
			if (AddHandle(Sequences, Sequence->Sequence, Entry)) {
				return Call.End(GrannyOK);
			}
			return Call.End(GrannyOutOfHandles);
		} else {
			return Call.End(GrannyOutOfMemory);
		}
	} else {
		return Call.End(GrannyOutOfMemory);
	}
}

granny_result session::CloseSequence(granny_sequence const &Sequence, call_log_entry &Call)
{
	sequence_entry *Entry;
	if (Sequences.Take(Sequence.Sequence, Entry)) {
		Controller.GetPointer()->RemoveSkeleton(Entry->Object);
		delete Entry;
		return Call.End(GrannyOK);
	}
	return Call.End(GrannyInvalidHandle);
}

granny_result session::SetFilesystem(open_callback Open, close_callback Close, seek_callback Seek, read_callback Read, call_log_entry &Call)
{
	((cas::callback_file_system *)FileSystem.GetPointer())->SetCallbacks(Open, Close, Seek, Read);
	return Call.End(GrannyOK);
}

granny_result session::ResetFilesystem(call_log_entry &Call)
{
	((cas::callback_file_system *)FileSystem.GetPointer())->SetCallbacks(OpenDefaultFile, CloseDefaultFile, SeekDefaultFile, ReadDefaultFile);
	return Call.End(GrannyOK);
}

granny_result session::GetUserData(uint32 *Data, uint32 Index, call_log_entry &Call)
{
	*Data = UserData[Index];
	return Call.End(GrannyOK);
}

granny_result session::SetUserData(uint32 Data, uint32 Index, call_log_entry &Call)
{
	UserData[Index] = Data;
	return Call.End(GrannyOK);
}

granny_result session::GetModelUserData(uint32 *Data, uint32 Index, granny_model Model, call_log_entry &Call)
{
	model_entry *Entry;
	if (!Models.Get(Model.Model, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	*Data = Entry->UserData[Index];
	return Call.End(GrannyOK);
}

granny_result session::SetModelUserData(uint32 Data, uint32 Index, granny_model Model, call_log_entry &Call)
{
	model_entry *Entry;
	if (!Models.Get(Model.Model, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	Entry->UserData[Index] = Data;
	return Call.End(GrannyOK);
}

granny_result session::GetAnimationUserData(uint32 *Data, uint32 Index, granny_animation Animation, call_log_entry &Call)
{
	animation_entry *Entry;
	if (!AnimationEntries.Get(Animation.Animation, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	*Data = Entry->UserData[Index];
	return Call.End(GrannyOK);
}

granny_result session::SetAnimationUserData(uint32 Data, uint32 Index, granny_animation Animation, call_log_entry &Call)
{
	animation_entry *Entry;
	if (!AnimationEntries.Get(Animation.Animation, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	Entry->UserData[Index] = Data;
	return Call.End(GrannyOK);
}

granny_result session::GetSequenceUserData(uint32 *Data, uint32 Index, granny_sequence Sequence, call_log_entry &Call)
{
	sequence_entry *Entry;
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	*Data = Entry->UserData[Index];
	return Call.End(GrannyOK);
}

granny_result session::SetSequenceUserData(uint32 Data, uint32 Index, granny_sequence Sequence, call_log_entry &Call)
{
	sequence_entry *Entry;
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	Entry->UserData[Index] = Data;
	return Call.End(GrannyOK);
}

// GrannySetControlUserData calls this one, too.
granny_result session::GetControlUserData(uint32 *Data, uint32 Index, granny_control Control, call_log_entry &Call)
{
	control_entry *Entry;
	if (!Controls.Get(Control.Control, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	*Data = Entry->UserData[Index];
	return Call.End(GrannyOK);
}

granny_result session::OpenPose(granny Granny, uint32 BoneCount, granny_pose *Pose, call_log_entry &Call)
{
	pose *New = new pose(BoneCount);
	pose_entry *Entry = new pose_entry(New);
	if (AddHandle(Poses, Pose->Pose, Entry)) {
		Entry->GetPose()->AddReference();
		return Call.End(GrannyOK);
	}
	delete Entry;
	delete New;
	return Call.End(GrannyOutOfHandles);
}

granny_result session::ClosePose(granny_pose const &Pose, call_log_entry &Call)
{
	pose_entry *Entry;
	if (Poses.Take(Pose.Pose, Entry)) {
		Entry->Pose->Release();
		delete Entry;
		return Call.End(GrannyOK);
	}
	return Call.End(GrannyInvalidHandle);
}

granny_result session::SetPoseRelative(granny_pose const &Pose, uint32 Relative, call_log_entry &Call)
{
	pose_entry *Entry;
	if (!Poses.Get(Pose.Pose, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	Entry->Pose->Set4(Relative != 0);
	return Call.End(GrannyOK);
}

granny_result session::SetPoseBoneName(granny_pose const &Pose, uint32 Bone, char const *Name, call_log_entry &Call)
{
	pose_entry *Entry;
	if (!Poses.Get(Pose.Pose, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	if (Bone >= Entry->Pose->GetCount()) {
		return Call.End(GrannyInvalidIndex);
	}
	Entry->Pose->SetName(Bone, Name);
	return Call.End(GrannyOK);
}

granny_result session::GetPoseBoneIndexFromName(granny_pose const &Pose, char const *Name, uint32 *Bone, call_log_entry &Call)
{
	pose_entry *Entry;
	if (!Poses.Get(Pose.Pose, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	if (!Entry->Pose->Find(Name, *Bone)) {
		return Call.End(GrannyInvalidString);
	}
	return Call.End(GrannyOK);
}

granny_result session::CopyPoseBoneFromSequence(granny_pose const &Pose, granny_sequence const &Sequence, uint32 Bone, call_log_entry &Call)
{
	pose_entry *Entry;
	sequence_entry *Second;
	if (!Poses.Get(Pose.Pose, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	if (!Sequences.Get(Sequence.Sequence, Second)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *Object = Second->Object;
	if (CopyBone(Entry->Pose, Object, Bone)) {
		return Call.End(GrannyOK);
	}
	return Call.End(GrannyInvalidString);
}

granny_result session::CopyPoseBonesFromSequence(granny_pose const &Pose, granny_sequence const &Sequence, call_log_entry &Call)
{
	pose_entry *Entry;
	sequence_entry *Second;
	if (!Poses.Get(Pose.Pose, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	if (!Sequences.Get(Sequence.Sequence, Second)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *Object = Second->Object;
	granny_result Result = GrannyOK;
	for (uint32 Bone = 0; Bone < Entry->Pose->GetCount() && Result == GrannyOK; ++Bone) {
		if (!CopyBone(Entry->Pose, Object, Bone)) {
			Result = GrannyInvalidString;
		}
	}
	return Call.End(Result);
}

granny_result session::SetPoseBonePosition(granny_pose const &Pose, uint32 Bone, real32 const *Position, uint32 Operation, call_log_entry &Call)
{
	pose_entry *Entry;
	if (!Poses.Get(Pose.Pose, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	if (Bone >= Entry->Pose->GetCount()) {
		return Call.End(GrannyInvalidIndex);
	}
	vector3 NewPosition(Position);
	Combine(Entry->Pose->GetTransform(Bone), Operation, NewPosition);
	Entry->Pose->SetPosition(Bone, NewPosition);
	return Call.End(GrannyOK);
}

granny_result session::SetPoseBoneOrientationQ(granny_pose Pose, uint32 Bone, real32 const *Orientation, uint32 Operation, call_log_entry &Call)
{
	pose_entry *Entry;
	if (!Poses.Get(Pose.Pose, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	if (Bone >= Entry->Pose->GetCount()) {
		return Call.End(GrannyInvalidIndex);
	}
	quaternion Rotation(Orientation);
	real32 Size = Length(Rotation);
	if (Size > 0.0f && Size < Infinity32) {
		Rotation *= 1.0f / Size;
		Combine(Entry->Pose->GetTransform(Bone), Operation, Rotation);
		Entry->Pose->SetRotation(Bone, Rotation);
	}
	return Call.End(GrannyOK);
}

granny_result session::AddControlledPose(granny_sequence Sequence, granny_pose Pose, real64 Duration, granny_control *Control, call_log_entry &Call)
{
	sequence_entry *First;
	if (!Sequences.Get(Sequence.Sequence, First)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *Object = First->Object;
	pose_entry *Second;
	if (!Poses.Get(Pose.Pose, Second)) {
		return Call.End(GrannyInvalidHandle);
	}
	owned_pointer<cas::animation_affector> Affector(true, false, new cas::pose_affector(Second->Pose, Duration, *Object, *Object, Object));
	Affector.GetPointer()->SetStartTime(Controller.GetPointer()->GetTime());
	Controller.GetPointer()->AddAffector(Affector);
	control_entry *Entry = new control_entry(Affector.GetPointer());
	if (AddHandle(Controls, Control->Control, Entry)) {
		Affector.GetPointer()->SetUncontrolled(false);
		Control->Sequence = Sequence.Sequence;
		return Call.End(GrannyOK);
	} else {
		delete Entry;
		return Call.End(GrannyOutOfHandles);
	}
}

// GrannySetPoseUserData calls this one, too.
granny_result session::GetPoseUserData(granny_pose Pose, uint32 *Data, uint32 Index, call_log_entry &Call)
{
	pose_entry *Entry;
	if (!Poses.Get(Pose.Pose, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	*Data = Entry->UserData[Index];
	return Call.End(GrannyOK);
}

granny_result session::WearSequence(granny_sequence const &Wearer, granny_sequence const &Worn, call_log_entry &Call)
{
	sequence_entry *Entry;
	sequence_entry *Second;
	if (!Sequences.Get(Wearer.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *Object = Entry->Object;
	if (!Sequences.Get(Worn.Sequence, Second)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *OtherObject = Second->Object;
	if (!Object->SetMaster(*Controller.GetPointer(), OtherObject)) {
		return Call.End(GrannyOperationFailure);
	}
	return Call.End(GrannyOK);
}

granny_result session::StopWearingSequence(granny_sequence const &Sequence, call_log_entry &Call)
{
	return WearSequence(Sequence, Sequence, Call);
}

granny_result session::AttachSequence(granny_sequence const &Sequence, uint32 Bone, granny_sequence const &Other, uint32 OtherBone, uint32 Degrees, uint32 OtherDegrees, call_log_entry &Call)
{
	sequence_entry *Entry;
	sequence_entry *Second;
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *Object = Entry->Object;
	if (!Sequences.Get(Other.Sequence, Second)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *OtherObject = Second->Object;
	if (Object->field_74 && !Object->Detach(*Controller.GetPointer())) {
		return Call.End(GrannyOperationFailure);
	}
	if (Bone >= Object->GetBoneCount()) {
		return Call.End(GrannyInvalidIndex);
	}
	if (OtherBone >= OtherObject->GetBoneCount()) {
		return Call.End(GrannyInvalidIndex);
	}
	if (!Object->Attach(*Controller.GetPointer(), OtherObject, OtherBone, Bone, Degrees, OtherDegrees)) {
		return Call.End(GrannyOperationFailure);
	}
	return Call.End(GrannyOK);
}

granny_result session::DetachSequence(granny_sequence const &Sequence, call_log_entry &Call)
{
	sequence_entry *Entry;
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	if (!Entry->Object->field_74) {
		return Call.End(GrannyInvalidCall);
	}
	if (!Entry->Object->Detach(*Controller.GetPointer())) {
		return Call.End(GrannyOperationFailure);
	}
	return Call.End(GrannyOK);
}

granny_result session::GetSequenceEnabled(uint32 *Enabled, granny_sequence const &Sequence, call_log_entry &Call)
{
	sequence_entry *Entry;
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	*Enabled = Entry->Object->IsEnabled();
	return Call.End(GrannyOK);
}

granny_result session::SetSequenceEnabled(uint32 Enabled, granny_sequence const &Sequence, call_log_entry &Call)
{
	sequence_entry *Entry;
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	Entry->Object->SetEnabled(Enabled != 0);
	return Call.End(GrannyOK);
}

granny_result session::GetSequenceAccumulating(uint32 *Accumulating, granny_sequence const &Sequence, call_log_entry &Call)
{
	sequence_entry *Entry;
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	*Accumulating = Entry->Object->IsAccumulating();
	return Call.End(GrannyOK);
}

granny_result session::SetSequenceAccumulating(uint32 Accumulating, granny_sequence const &Sequence, call_log_entry &Call)
{
	sequence_entry *Entry;
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	Entry->Object->SetAccumulating(Accumulating != 0);
	return Call.End(GrannyOK);
}

granny_result session::AddAnimation(granny_sequence const &Sequence, granny_animation const &Animation, call_log_entry &Call)
{
	sequence_entry *Entry;
	animation_entry *Second;
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *Object = Entry->Object;
	if (!AnimationEntries.Get(Animation.Animation, Second)) {
		return Call.End(GrannyInvalidHandle);
	}
	cas::animation_affector *Affector = Play(Object, Second, Object, Object);
	if (Affector) {
		Affector->SetUncontrolled(true);
		return Call.End(GrannyOK);
	}
	return Call.End(GrannyOperationFailure);
}

granny_result session::AddControlledAnimation(granny_control *Control, granny_sequence const &Sequence, granny_animation const &Animation, call_log_entry &Call)
{
	sequence_entry *First;
	animation_entry *Second;
	if (!Sequences.Get(Sequence.Sequence, First)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *Object = First->Object;
	if (!AnimationEntries.Get(Animation.Animation, Second)) {
		return Call.End(GrannyInvalidHandle);
	}
	cas::animation_affector *Affector = Play(Object, Second, Object, Object);
	if (Affector) {
		control_entry *Entry = new control_entry(Affector);
		if (AddHandle(Controls, Control->Control, Entry)) {
			Affector->SetUncontrolled(false);
			SetSequence(*Control, Sequence);
			return Call.End(GrannyOK);
		}
		delete Entry;
		return Call.End(GrannyOutOfHandles);
	}
	return Call.End(GrannyOperationFailure);
}

granny_result session::HasControlExpired(uint32 *Expired, granny_control const &Control, call_log_entry &Call)
{
	control_entry *Entry;
	if (!Controls.Get(Control.Control, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	cas::animation_affector *Affector = Entry->Affector;
	*Expired = Affector->GetEndTime() < Controller.GetPointer()->GetTime();
	return Call.End(GrannyOK);
}

granny_result session::ReleaseControlledAnimation(granny_control const &Control, call_log_entry &Call)
{
	control_entry *Entry;
	if (Controls.Take(Control.Control, Entry)) {
		Entry->Affector->SetUncontrolled(true);
		delete Entry;
		return Call.End(GrannyOK);
	}
	return Call.End(GrannyInvalidHandle);
}

granny_result session::RemoveControlledAnimation(granny_control const &Control, call_log_entry &Call)
{
	sequence_entry *First;
	control_entry *Entry;
	if (Sequences.Get(Control.Sequence, First) && Controls.Take(Control.Control, Entry)) {
		Controller.GetPointer()->RemoveAffector(Entry->Affector);
		delete Entry;
		return Call.End(GrannyOK);
	}
	return Call.End(GrannyInvalidHandle);
}

granny_result session::RemoveUncontrolledAnimations(granny_sequence const &Sequence, call_log_entry &Call)
{
	sequence_entry *Entry;
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	Controller.GetPointer()->NotifyRemoved(Entry->Object, true);
	return Call.End(GrannyOK);
}

granny_result session::GetAnimationParameter(real64 *Value, uint32 Parameter, granny_control const &Control, call_log_entry &Call)
{
	control_entry *Entry;
	if (!Controls.Get(Control.Control, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	cas::animation_affector *Affector = Entry->Affector;
	switch (Parameter) {
		case StartTimeParameter:
			*Value = Affector->GetStartTime();
			break;
		case EndTimeParameter:
			*Value = Affector->GetEndTime();
			break;
		case SpeedParameter:
			*Value = Affector->GetSpeed();
			break;
		case LoopCountParameter:
			*Value = Affector->GetLoopCount();
			break;
		case WeightParameter:
			*Value = Affector->GetWeight();
			break;
		case StartWeightParameter:
			*Value = Affector->GetStartWeight();
			break;
		case EaseInParameter:
			*Value = Affector->GetEaseIn();
			break;
		case EndWeightParameter:
			*Value = Affector->GetEndWeight();
			break;
		case EaseOutParameter:
			*Value = Affector->GetEaseOut();
			break;
		default:
			return Call.End(GrannyInvalidIndex);
	}
	return Call.End(GrannyOK);
}

// A new speed keeps the place in the animation: the start is moved.
granny_result session::SetAnimationParameter(real64 Value, uint32 Parameter, granny_control const &Control, call_log_entry &Call)
{
	control_entry *Entry;
	if (!Controls.Get(Control.Control, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	cas::animation_affector *Affector = Entry->GetAffector();
	switch (Parameter) {
		case StartTimeParameter:
			Affector->SetStartTime(Value);
			return Call.End(GrannyOK);
		case EndTimeParameter:
			Affector->SetEndTime(Value);
			return Call.End(GrannyOK);
		case SpeedParameter: {
			real64 OldSpeed = Affector->GetSpeed();
			real64 Start = Affector->GetStartTime();
			real64 OldDuration = Affector->GetTotalDuration();
			real64 Now = Controller.GetPointer()->GetTime();
			Affector->SetSpeed(Value);
			bool WasMoving = IsPositive(OldDuration) && IsPositive(OldSpeed);
			if (IsPositive(Value)) {
				real64 NewDuration = Affector->GetTotalDuration();
				if (WasMoving) {
					Affector->SetStartTime((Now - Start) / OldDuration * (OldDuration - NewDuration) + Start);
				} else {
					real64 Last = Affector->GetLastTime();
					Affector->SetStartTime(Affector->GetStartTime() - (Last - Now));
				}
			}
			return Call.End(GrannyOK);
		}
		case LoopCountParameter:
			Affector->SetLoopCount(Value);
			return Call.End(GrannyOK);
		case WeightParameter:
			Affector->SetWeight((real32)Value);
			return Call.End(GrannyOK);
		case StartWeightParameter:
			Affector->SetStartWeight((real32)Value);
			return Call.End(GrannyOK);
		case EaseInParameter:
			Affector->SetEaseIn(Value);
			return Call.End(GrannyOK);
		case EndWeightParameter:
			Affector->SetEndWeight((real32)Value);
			return Call.End(GrannyOK);
		case EaseOutParameter:
			Affector->SetEaseOut(Value);
			return Call.End(GrannyOK);
		default:
			return Call.End(GrannyInvalidIndex);
	}
}

granny_result session::SetControlPriority(granny_control const &Control, real32 Priority, call_log_entry &Call)
{
	control_entry *Entry;
	if (!Controls.Get(Control.Control, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	Controller.GetPointer()->SetPriority(Entry->Affector, Priority);
	return Call.End(GrannyOK);
}

granny_result session::GetCurrentTime(real64 *Time, call_log_entry &Call)
{
	*Time = Controller.GetPointer()->GetTime();
	return Call.End(GrannyOK);
}

granny_result session::AdvanceTime(real32 Time, call_log_entry &Call)
{
	if (Controller.GetPointer()->AddTime(Time)) {
		return Call.End(GrannyOK);
	}
	return Call.End(GrannyOperationFailure);
}

granny_result session::AllowTextureFormat(uint32 Format, uint32 Allowed, call_log_entry &Call)
{
	TextureFormats[Format] = Allowed;
	return Call.End(GrannyOK);
}

granny_result session::GetNewTexturesLeft(uint32 *Count, call_log_entry &Call)
{
	*Count = Textures.GetPointer()->GetCount();
	return Call.End(GrannyOK);
}

granny_result session::LockNextNewTexture(granny_new_texture *Texture, call_log_entry &Call)
{
	if (Textures.GetPointer()->GetCount() == 0) {
		return Call.End(GrannyInvalidCall);
	}
	if (Rendering) {
		return Call.End(GrannyInvalidCall);
	}
	return StartNewTexture(Texture, Textures.GetPointer()->GetFirst(), Call);
}

granny_result session::UnlockNewTexture(granny_new_texture const *Texture, uint32 Cookie, call_log_entry &Call)
{
	if (Rendering) {
		return Call.End(GrannyInvalidCall);
	}
	return FinishNewTexture(Texture, Cookie, Call);
}

granny_result session::GetExpiredTexturesLeft(uint32 *Count, call_log_entry &Call)
{
	*Count = Textures.GetPointer()->GetUnusedCount();
	return Call.End(GrannyOK);
}

granny_result session::RenewAllTextures(call_log_entry &Call)
{
	Textures.GetPointer()->Restore();
	return Call.End(GrannyOK);
}

granny_result session::LockSequenceForRendering(granny_sequence const &Sequence, uint32 Present, granny_sequence *Lock, call_log_entry &Call)
{
	sequence_entry *Entry;
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *Object = Entry->Object;
	if (Rendering) {
		return Call.End(GrannyInvalidCall);
	}
	Rendering = Object;
	RenderingPresent = Present;
	StatesLeft = Object->GetTriangleListCount();
	RenderingMesh = Object->GetFirstMesh();
	RenderingTriangles = 0;
	LockedState = 0;
	*Lock = Sequence;
	return Call.End(GrannyOK);
}

granny_result session::UnlockRendering(granny_sequence const &Lock, call_log_entry &Call)
{
	sequence_entry *Entry;
	if (!Sequences.Get(Lock.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *Object = Entry->Object;
	if (!Rendering) {
		return Call.End(GrannyInvalidCall);
	}
	if (Rendering != Object) {
		return Call.End(GrannyMismatchedHandles);
	}
	if (LockedState) {
		return Call.End(GrannyInvalidCall);
	}
	if (MeshLock.GetPointer()) {
		MeshLock.Exchange(0, false);
	}
	Rendering = 0;
	return Call.End(GrannyOK);
}

granny_result session::GetRenderingStatesLeft(uint32 *Count, granny_sequence const &Lock, call_log_entry &Call)
{
	sequence_entry *Entry;
	if (!Sequences.Get(Lock.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *Object = Entry->Object;
	if (!Rendering) {
		return Call.End(GrannyInvalidCall);
	}
	if (Rendering != Object) {
		return Call.End(GrannyMismatchedHandles);
	}
	*Count = StatesLeft;
	return Call.End(GrannyOK);
}

granny_result session::LockNextRenderingState(rendering_state *State, granny_sequence const &Lock, call_log_entry &Call)
{
	granny_sequence Sequence = Lock;
	sequence_entry *Entry;
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *Object = Entry->Object;
	if (!Rendering) {
		return Call.End(GrannyInvalidCall);
	}
	if (Rendering != Object) {
		return Call.End(GrannyMismatchedHandles);
	}
	if (LockedState) {
		return Call.End(GrannyInvalidCall);
	}
	if (StatesLeft == 0) {
		return Call.End(GrannyInvalidCall);
	}
	LockedState = State;
	State->Lock = Lock;
	State->Sequence = Sequence;
	State->Present = RenderingPresent;
	bool PointsWanted = (RenderingPresent & 1) != 0;
	bool NormalsWanted = (RenderingPresent & 0x10) != 0;
	bool MeshIsNew = false;
	bool IsDeformed = true;
	uint32 MeshCookie;
	if (!MeshLock.GetPointer()) {
		MeshIsNew = true;
		MeshLock.Exchange(new read_lock<mesh>(RenderingMesh->Mesh), false);
		if (!MeshLock.GetPointer()) {
			return Call.End(GrannyOutOfMemory);
		}
		mesh *Mesh = MeshLock.GetPointer()->GetObject();
		MeshCookie = Mesh->field_68[RenderingTriangles];
		if (Mesh->IsRigid() && MeshCookie) {
			IsDeformed = false;
		} else {
			Mesh->Deform(RenderingMesh->Binding, DeformedPoints, PointsWanted, DeformedNormals, NormalsWanted, NormalizeNormals != 0);
		}
	}
	mesh *Mesh = MeshLock.GetPointer()->GetObject();
	MeshCookie = Mesh->field_68[RenderingTriangles];
	if (Mesh->IsRigid() && MeshCookie) {
		IsDeformed = false;
	}
	bool TextureKnown;
	bool HasAlpha;
	if (RenderingTriangles < RenderingMesh->Textures.GetCount()) {
		read_lock<texture> Texture(RenderingMesh->Textures[RenderingTriangles]);
		State->TextureCookie = Texture.GetObject()->GetField64();
		TextureKnown = Texture.GetObject()->GetField68();
		HasAlpha = Texture.GetObject()->HasAlpha();
	} else {
		State->TextureCookie = 0;
		TextureKnown = true;
		HasAlpha = false;
	}
	State->TextureUnknown = !TextureKnown;
	State->IsDeformed = IsDeformed;
	State->MeshCookie = MeshCookie;
	if (IsDeformed) {
		State->MeshIsNew = MeshIsNew;
		State->Matrix = IdentityMatrix;
		State->Points.Present = MeshIsNew && PointsWanted;
		State->Points.Type = 6;
		State->Points.ComponentCount = 3;
		State->Points.Count = Mesh->Points.GetCount();
		State->Points.field_10 = 0;
		State->Points.Data = DeformedPoints.Begin();
		State->field_44.Present = MeshIsNew;
		State->field_44.Type = 6;
		State->field_44.ComponentCount = 3;
		State->field_44.Count = Mesh->field_30.GetCount();
		State->field_44.field_10 = 0;
		State->field_44.Data = Mesh->field_30.Begin();
		State->field_5c.Present = MeshIsNew && (State->Present & 4);
		State->field_5c.Type = 6;
		State->field_5c.ComponentCount = 3;
		State->field_5c.Count = Mesh->field_30.GetCount();
		State->field_5c.field_10 = 0;
		State->field_5c.Data = Mesh->field_30.Begin();
		State->field_74.Present = MeshIsNew && (State->Present & 8);
		State->field_74.Type = 6;
		State->field_74.ComponentCount = 3;
		State->field_74.Count = Mesh->field_28.GetCount();
		State->field_74.field_10 = 0;
		State->field_74.Data = Mesh->field_28.Begin();
		State->Normals.Present = MeshIsNew && NormalsWanted;
		State->Normals.Type = 6;
		State->Normals.ComponentCount = 3;
		State->Normals.Count = Mesh->Normals.GetCount();
		State->Normals.field_10 = 0;
		State->Normals.Data = DeformedNormals.Begin();
		State->Triangles.Present = MeshIsNew && (State->Present & 0x20);
		State->Triangles.Type = 3;
		State->Triangles.ComponentCount = 3;
		State->Triangles.field_10 = 0;
		if (RenderingTriangles < Mesh->Triangles.GetCount()) {
			State->Triangles.Count = Mesh->Triangles[RenderingTriangles].GetCount() / 3;
			State->Triangles.Data = Mesh->Triangles[RenderingTriangles].Begin();
		} else {
			State->Triangles.Count = 0;
			State->Triangles.Data = 0;
		}
	} else {
		State->MeshIsNew = true;
		State->Matrix = RigidMatrix[0];
		Mesh->Deform(RenderingMesh->Binding, DeformedPoints, false, DeformedNormals, false, false);
		mesh_bone *Bone = Mesh->GetBones();
		WriteMatrix(RigidMatrix, Bone->Matrix, Bone->Position, RigidOrder);
		State->Points.Present = 0;
		State->Points.Type = 0;
		State->Points.ComponentCount = 0;
		State->Points.Count = 0;
		State->Points.field_10 = 0;
		State->Points.Data = 0;
		State->field_44.Present = 0;
		State->field_44.Type = 0;
		State->field_44.ComponentCount = 0;
		State->field_44.Count = 0;
		State->field_44.field_10 = 0;
		State->field_44.Data = 0;
		State->field_5c.Present = 0;
		State->field_5c.Type = 0;
		State->field_5c.ComponentCount = 0;
		State->field_5c.Count = 0;
		State->field_5c.field_10 = 0;
		State->field_5c.Data = 0;
		State->field_74.Present = 0;
		State->field_74.Type = 0;
		State->field_74.ComponentCount = 0;
		State->field_74.Count = 0;
		State->field_74.field_10 = 0;
		State->field_74.Data = 0;
		State->Normals.Present = 0;
		State->Normals.Type = 0;
		State->Normals.ComponentCount = 0;
		State->Normals.Count = 0;
		State->Normals.field_10 = 0;
		State->Normals.Data = 0;
		State->Triangles.Present = 0;
		State->Triangles.Type = 0;
		State->Triangles.ComponentCount = 0;
		State->Triangles.field_10 = 0;
		State->Triangles.Count = 0;
		State->Triangles.Data = 0;
	}
	if (HasAlpha) {
		State->SourceBlend = 6;
		State->DestinationBlend = 7;
	} else {
		State->SourceBlend = 1;
		State->DestinationBlend = 0;
	}
	State->field_c4 = 0;
	State->field_c8 = 0;
	return Call.End(GrannyOK);
}

granny_result session::UnlockRenderingState(rendering_state const *State, call_log_entry &Call)
{
	if (State != LockedState) {
		return Call.End(GrannyInvalidPointer);
	}
	sequence_entry *Entry;
	if (!Sequences.Get(State->Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *Object = Entry->Object;
	if (!Rendering) {
		return Call.End(GrannyInvalidCall);
	}
	if (Rendering != Object) {
		return Call.End(GrannyMismatchedHandles);
	}
	uint32 Count = MeshLock.GetPointer()->GetObject()->Triangles.GetCount();
	LockedState = 0;
	if (++RenderingTriangles >= Count) {
		MeshLock.Exchange(0, false);
		++RenderingMesh;
		RenderingTriangles = 0;
	}
	--StatesLeft;
	return Call.End(GrannyOK);
}

granny_result session::TransformModel(granny_model const &Model, real32 const *Move, real32 const *Matrix, call_log_entry &Call)
{
	model_entry *Entry;
	if (!Models.Get(Model.Model, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	vector3 Offset(Move);
	matrix3 Turn(Matrix);
	if (InputOrder == 1) {
		Turn = Transpose(Turn);
	}
	for (skeleton_mesh *Mesh = Entry->Skeleton.GetPointer()->GetFirstMesh(); Mesh != Entry->Skeleton.GetPointer()->GetEndMesh(); ++Mesh) {
		lock<mesh> Lock(Mesh->Mesh);
		Lock.GetObject()->Transform(Offset, Turn);
	}
	{
		for (bone *Bone = Entry->Skeleton.GetPointer()->GetFirstBone(); Bone != Entry->Skeleton.GetPointer()->GetEndBone(); ++Bone) {
			Bone->ChangeBasis(Offset, Turn);
		}
	}
	for (bone *Bone = Entry->Skeleton.GetPointer()->GetFirstBone(); Bone != Entry->Skeleton.GetPointer()->GetEndBone(); ++Bone) {
		Bone->Start(*Entry->Skeleton.GetPointer());
	}
	return Call.End(GrannyOK);
}

granny_result session::TransformAnimation(granny_animation const &Animation, real32 const *Move, real32 const *Matrix, call_log_entry &Call)
{
	animation_entry *Entry;
	if (!AnimationEntries.Get(Animation.Animation, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	vector3 Offset(Move);
	matrix3 Turn(Matrix);
	if (InputOrder == 1) {
		Turn = Transpose(Turn);
	}
	lock<cas::rst_controller> Lock(Entry->Animation);
	Lock.GetObject()->ChangeBasis(Offset.E, Turn[0]);
	return Call.End(GrannyOK);
}

granny_result session::GetBoneCount(uint32 *Count, granny_sequence const &Sequence, call_log_entry &Call)
{
	sequence_entry *Entry;
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	*Count = Entry->Object->GetBoneCount();
	return Call.End(GrannyOK);
}

granny_result session::GetBoneIndexFromName(uint32 *Index, char const *Name, granny_sequence const &Sequence, call_log_entry &Call)
{
	sequence_entry *Entry;
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	if (!Entry->Object->FindBone(Name, *Index)) {
		return Call.End(9);
	}
	return Call.End(GrannyOK);
}

// Not equal yet, but complete: the original loads the session before the arguments of WriteBone, ours after them; the rest are registers.
granny_result session::GetBoneState(granny_transform_state *State, granny_sequence const &Sequence, uint32 Bone, uint32 Present, call_log_entry &Call)
{
	sequence_entry *Entry;
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *Object = Entry->GetObject();
	if (Bone >= Object->GetBoneCount()) {
		return Call.End(GrannyInvalidIndex);
	}
	bone *Source = Object->GetBone(Bone);
	State->Sequence = Sequence;
	State->Bone = Bone;
	State->Name = Source->Name.GetText();
	State->field_14 = Source->field_4.GetText();
	State->field_18 = Source->field_8.GetText();
	State->ParentIndex = Source->Parent - Object->GetBone(0);
	if (State->ParentIndex >= Object->GetBoneCount()) {
		State->ParentIndex = 0;
	}
	State->Present = Present;
	WriteBone(*State, Source->Current, Source->CurrentMatrix);
	if (State->Present & RadiusPresent) {
		vector3 Radius;
		Radius = Multiply(Source->CurrentMatrix.Matrix, vector3(Source->field_c, Source->field_c, Source->field_c));
		State->Radius = Maximum(Absolute(Radius[0]), Maximum(Absolute(Radius[1]), Absolute(Radius[2])));
	}
	if (State->Present & BoxPresent) {
		vector3 BoxMinimum = LargestVector;
		vector3 BoxMaximum = SmallestVector;
		AddBoxCorners(BoxMinimum, BoxMaximum, Source->CurrentMatrix.Position, Source->CurrentMatrix.Matrix, Source->field_10);
		MemoryCopy(State->BoxMinimum, &BoxMinimum, sizeof(BoxMinimum));
		MemoryCopy(State->BoxMaximum, &BoxMaximum, sizeof(BoxMaximum));
	}
	if (State->Present & OrientedBoxPresent) {
		MemoryCopy(State->OrientedBoxExtent, &Source->field_10, sizeof(Source->field_10));
		MemoryCopy(State->OrientedBoxPosition, State->Position, sizeof(State->Position));
	}
	return Call.End(GrannyOK);
}

// The order of the list. That the original has one inline call more than the plain comparison is STRONG (without it operator/ expands
// operator*, which the original calls); that it is this comparison is a HYPOTHESIS, the name is ours.
inline bool IsFurther(intersection_record const &A, intersection_record const &B)
{
	return A.OwnRay.Distance > B.OwnRay.Distance;
}

// Finds all triangles of a sequence that a ray goes through and keeps them in the order of their distances.
// Not equal yet, but complete: 4 of 1,710 bytes, the order in which two registers are loaded again at the end of the loop over the triangles.
granny_result session::LockSequenceForRayIntersection(granny_sequence const &Sequence, real32 const *Origin, real32 const *Direction, granny_sequence *Lock, call_log_entry &Call)
{
	sequence_entry *Entry;
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *Object = Entry->Object;
	if (Intersected) {
		return Call.End(GrannyInvalidCall);
	}
	vector3 Start(Origin);
	vector3 Ray(Direction);
	real32 RayLength = Length(Ray);
	if (RayLength > 0.00001) {
		Ray /= RayLength;
		array<mesh_point> OwnPoints;
		array<mesh_point> OwnNormals;
		for (skeleton_mesh *Mesh = Object->GetFirstMesh(); Mesh != Object->GetEndMesh(); ++Mesh) {
			read_lock<mesh> MeshLock(Mesh->Mesh);
			mesh *Shape = MeshLock.GetObject();
			array<mesh_point> *Points = &OwnPoints;
			array<mesh_point> *Normals = &OwnNormals;
			if (RenderingMesh == Mesh) {
				Points = &DeformedPoints;
				Normals = &DeformedNormals;
			} else {
				Shape->Deform(Mesh->Binding, OwnPoints, true, OwnNormals, true, true);
			}
			for (uint32 Triangle = 0; Triangle < Shape->field_38.GetCount() / 3; ++Triangle) {
				uint32 A = Shape->field_38[3 * Triangle];
				uint32 B = Shape->field_38[3 * Triangle + 1];
				uint32 C = Shape->field_38[3 * Triangle + 2];
				vector3 const &PointA = (*Points)[A];
				vector3 const &PointB = (*Points)[B];
				vector3 const &PointC = (*Points)[C];
				real32 Distance;
				real32 U;
				real32 V;
				if (IntersectTriangle(Start, Ray, PointA, PointB, PointC, Distance, U, V) && Distance >= 0.0f) {
					vector3 const &NormalA = (*Normals)[A];
					vector3 const &NormalB = (*Normals)[B];
					vector3 const &NormalC = (*Normals)[C];
					vector3 Position = Start + Ray * Distance;
					real32 W = (real32)(1.0f - U - V);
					vector3 Normal = W * NormalA + U * NormalB + V * NormalC;
					Normal = Normal / Length(Normal);
					real32 Cosine = Dot(Normal, Ray);
					intersection_record Record;
					MemoryCopy(Record.Position, &Position, sizeof(Record.Position));
					MemoryCopy(Record.Normal, &Normal, sizeof(Record.Normal));
					Record.field_18 = 0;
					Record.field_20 = 1;
					MemoryCopy(Record.OwnRay.Origin, Origin, sizeof(Record.OwnRay.Origin));
					MemoryCopy(Record.OwnRay.Direction, Direction, sizeof(Record.OwnRay.Direction));
					Record.OwnRay.Entering = Cosine < 0.0f;
					Record.OwnRay.Distance = Distance;
					Record.OwnBone.Sequence = Sequence;
					uint32 Nearest = A;
					if (U > W) {
						if (U > V) {
							Nearest = B;
						} else {
							Nearest = C;
						}
					} else if (V > W) {
						Nearest = C;
					}
					Record.OwnBone.Bone = Mesh->Binding.GetBoneOfPoint(Nearest);
					list<intersection_record>::iterator Place = Intersections.Begin();
					while (Place != Intersections.End() && !(IsFurther(*Place, Record))) {
						++Place;
					}
					Intersections.Insert(Place, Record);
				}
			}
		}
	}
	bool Entering = true;
	for (list<intersection_record>::iterator Each = Intersections.Begin(); Each != Intersections.End(); ++Each) {
		(*Each).OwnRay.Entering = Entering;
		Entering = !Entering;
	}
	Lock->Granny = Sequence.Granny;
	Lock->Sequence = Sequence.Sequence;
	Intersected = Lock;
	return Call.End(GrannyOK);
}

granny_result session::GetIntersectionsLeft(granny_sequence const &Sequence, uint32 *Count, call_log_entry &Call)
{
	if (!Intersected) {
		return Call.End(GrannyInvalidCall);
	}
	*Count = Intersections.GetCount();
	return Call.End(GrannyOK);
}

granny_result session::GetNextIntersection(granny_sequence const &Sequence, intersection_info *Result, call_log_entry &Call)
{
	if (!Intersected) {
		return Call.End(GrannyInvalidCall);
	}
	if ((uint32)Intersections.GetCount() < 1) {
		return Call.End(GrannyInvalidCall);
	}
	list<intersection_record>::iterator First = Intersections.Begin();
	Intersection = *First;
	Intersection.Ray = &Intersection.OwnRay;
	Intersection.Bone = &Intersection.OwnBone;
	*Result = Intersection;
	Intersections.Remove(First);
	return Call.End(GrannyOK);
}

granny_result session::UnlockIntersection(granny_sequence const &Sequence, call_log_entry &Call)
{
	if (!Intersected) {
		return Call.End(GrannyInvalidCall);
	}
	Intersections.Clear();
	Intersected = 0;
	return Call.End(GrannyOK);
}

// Near, only by inline budget: the functions below that look a handle up with Get() are equal byte for byte when
// splay_tree::Find and splay_node::Splay count as large enough that they stop being expanded where the original calls them
// (tried with dead statements, not kept: Find about 270 units, Splay 250 to 400; AttachSequence differs in 2 bytes,
// the stack slot of the second key). The source that makes them that large is unknown.
granny_result session::SetSequencePosition(granny_sequence const &Sequence, real32 const *Position, call_log_entry &Call)
{
	sequence_entry *Entry;
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *Object = Entry->Object;
	vector3 NewPosition(Position);
	Object->SetPosition(NewPosition);
	return Call.End(GrannyOK);
}

granny_result session::GetPreference(uint32 *Value, uint32 Preference, call_log_entry &Call)
{
	granny_result Result = GrannyOK;
	switch (Preference) {
		case 0:
			*Value = InputOrder;
			break;
		case 1:
			*Value = OutputOrder;
			break;
		case 2:
			*Value = RigidOrder;
			break;
		case 3:
			*Value = NormalizeNormals;
			break;
		default:
			Result = GrannyInvalidIndex;
			break;
	}
	return Call.End(Result);
}

granny_result session::SetPreference(uint32 Value, uint32 Preference, call_log_entry &Call)
{
	granny_result Result = GrannyOK;
	switch (Preference) {
		case 0:
			if (IsOrder(Value)) {
				InputOrder = Value;
			} else {
				Result = GrannyInvalidFlags;
			}
			break;
		case 1:
			if (IsOrder(Value)) {
				OutputOrder = Value;
			} else {
				Result = GrannyInvalidFlags;
			}
			break;
		case 2:
			if (IsOrder(Value)) {
				RigidOrder = Value;
			} else {
				Result = GrannyInvalidFlags;
			}
			break;
		case 3:
			NormalizeNormals = Value ? true : false;
			break;
		default:
			Result = GrannyInvalidIndex;
			break;
	}
	return Call.End(Result);
}

static bool IsOrder(uint32 Value)
{
	return Value == 0 || Value == 1;
}

granny_result session::RegisterTextureHandler(cas::texture_handler *Handler, call_log_entry &Call)
{
	TextureHandlers.Register(Handler);
	return Call.End(GrannyOK);
}

granny_result session::RegisterTextureConverter(cas::texture_converter *Converter, call_log_entry &Call)
{
	TextureConverters.Register(Converter);
	return Call.End(GrannyOK);
}

session::session(call_log_entry &Call) : Intersected(0), PendingTexture(0), Rendering(0), NewMeshTriangles(0), LockedNewMesh(0), ExpiredMeshTriangles(0)
{
	InputOrder = 1;
	OutputOrder = 1;
	RigidOrder = 1;
	NormalizeNormals = 1;
	for (uint32 Format = 0; Format < TextureFormatCount; ++Format) {
		TextureFormats[Format] = 0;
	}
	MemorySet(UserData, 0, sizeof(UserData));
	MotionHandlers.Register(&RawMotionHandler);
	MotionHandlers.Register(&BsplineMotionHandler);
	Textures.Exchange(new collection<texture>, false);
	Meshes.Exchange(new collection<mesh>, false);
	Animations.Exchange(new collection<cas::rst_controller>, false);
	if (Meshes.GetPointer() && Textures.GetPointer() && Animations.GetPointer()) {
		TextureHandlers.Register(&RawTextureHandler);
		TextureHandlers.Register(&BinkTextureHandler);
		TextureHandlers.Register(&S3TextureHandler);
		TextureConverters.Register(&ArbitraryConverter);
		TextureStore.Exchange(new texture_store(Textures.GetPointer(), &TextureHandlers, &TextureConverters), false);
		Controller.Exchange(new controller(Meshes.GetPointer(), Animations.GetPointer()), false);
	} else {
		throw GrannyOutOfMemory;
	}
}

bool session::ResetFileSystem(void *Context)
{
	FileSystem.Exchange(new cas::callback_file_system(Context, OpenDefaultFile, CloseDefaultFile, SeekDefaultFile, ReadDefaultFile), false);
	return FileSystem.GetPointer() != 0;
}

session::~session()
{
	model_entry *Model;
	while (Models.TakeFirst(Model)) {
		delete Model;
	}
	animation_entry *Animation;
	while (AnimationEntries.TakeFirst(Animation)) {
		delete Animation;
	}
	sequence_entry *Sequence;
	while (Sequences.TakeFirst(Sequence)) {
		delete Sequence;
	}
	control_entry *Control;
	while (Controls.TakeFirst(Control)) {
		delete Control;
	}
	pose_entry *Pose;
	while (Poses.TakeFirst(Pose)) {
		Pose->Pose->Release();
		delete Pose;
	}
}

// Plays an animation from now on.
cas::animation_affector *session::Play(skeleton *Object, animation_entry *Animation, skeleton *From, skeleton *To)
{
	owned_pointer<cas::animation_affector> Affector(true, false, new cas::rst_affector(Animation->Animation, (uint32)Controller.GetPointer(), *From, *To, Object));
	Affector.GetPointer()->SetStartTime(Controller.GetPointer()->GetTime());
	Controller.GetPointer()->AddAffector(Affector);
	return Affector.GetPointer();
}

// Gives the pixels of a texture out in the format the application takes that is nearest to the format of the file.
granny_result session::StartNewTexture(granny_new_texture *Texture, reference<texture> const &Source, call_log_entry &Call)
{
	if (PendingTexture) {
		return Call.End(GrannyInvalidCall);
	}
	TextureLock.Exchange(new read_lock<texture>(Source), false);
	texture *Object = TextureLock.GetPointer()->GetObject();
	image_layout const &ObjectLayout = Object->Layout;
	Texture->Name = Object->Name.GetText();
	Texture->FileName = Object->FileName.GetText();
	Texture->Description = Object->Description.GetText();
	if (Object->Pixels.GetPointer()) {
		image_layout const *Best = 0;
		uint32 BestDifference = 0xffffffff;
		uint32 BestFormat = 0;
		for (uint32 Format = 0; Format < TextureFormatCount; ++Format) {
			if (TextureFormats[Format]) {
				uint32 Difference = TextureStore.GetPointer()->GetDifference(ObjectLayout, TextureLayouts[Format]);
				if (BestDifference > Difference) {
					BestDifference = Difference;
					Best = &TextureLayouts[Format];
					BestFormat = Format;
				}
			}
		}
		if (Best) {
			image_layout Layout = *Best;
			Layout.Width = ObjectLayout.Width;
			Layout.Height = ObjectLayout.Height;
			Layout.Stride = Layout.Width * Layout.PixelSize;
			if (TextureStore.GetPointer()->Load(*Object, Layout, TexturePixels)) {
				PendingTexture = Texture;
				Texture->Format = BestFormat;
				Texture->Width = Layout.Width;
				Texture->Height = Layout.Height;
				Texture->PixelSize = Layout.PixelSize;
				Texture->Stride = Layout.Stride;
				Texture->Size = Layout.Size;
				Texture->Pixels = TexturePixels.GetPointer();
				return Call.End(GrannyOK);
			}
			TexturePixels.Exchange(0, false);
			TextureLock.Exchange(0, false);
			return Call.End(GrannyNoTextureFormats);
		}
		TextureLock.Exchange(0, false);
		return Call.End(GrannyNoTextureFormats);
	}
	PendingTexture = Texture;
	Texture->Format = 0;
	Texture->Width = ObjectLayout.Width;
	Texture->Height = ObjectLayout.Height;
	Texture->PixelSize = 0;
	Texture->Stride = 0;
	Texture->Size = 0;
	Texture->Pixels = 0;
	return Call.End(GrannyOK);
}

granny_result session::FinishNewTexture(granny_new_texture const *Texture, uint32 const &Cookie, call_log_entry &Call)
{
	if (!PendingTexture) {
		return Call.End(GrannyInvalidCall);
	}
	if (PendingTexture != Texture) {
		return Call.End(GrannyInvalidPointer);
	}
	PendingTexture = 0;
	TexturePixels.Exchange(0, false);
	texture *Object = TextureLock.GetPointer()->GetObject();
	Object->field_64 = Cookie;
	Object->field_68 = true;
	reference<texture> Done(*(reference<texture> const *)TextureLock.GetPointer());
	TextureLock.Exchange(0, false);
	Textures.GetPointer()->Hold(Done);
	return Call.End(GrannyOK);
}

// Order 1: the columns come first.
void session::WriteMatrix(real32 *To, matrix3 const &From, uint32 Order)
{
	if (Order == 0) {
		MemoryCopy(To, &From, sizeof(From));
	} else {
		for (uint32 Row = 0; Row < 3; ++Row) {
			for (uint32 Column = 0; Column < 3; ++Column) {
				To[Row * 3 + Column] = From[Column][Row];
			}
		}
	}
}

void session::WriteMatrix(real32 (*To)[4], matrix3 const &From, vector3 const &Position, uint32 Order)
{
	if (Order == 0) {
		for (uint32 Row = 0; Row < 3; ++Row) {
			for (uint32 Column = 0; Column < 3; ++Column) {
				To[Row][Column] = From[Row][Column];
			}
			To[Row][3] = Position[Row];
			To[3][Row] = 0.0f;
		}
	} else {
		for (uint32 Row = 0; Row < 3; ++Row) {
			for (uint32 Column = 0; Column < 3; ++Column) {
				To[Row][Column] = From[Column][Row];
			}
			To[3][Row] = Position[Row];
			To[Row][3] = 0.0f;
		}
	}
	To[3][3] = 1.0f;
}

void session::AddBoxCorners(vector3 &Smallest, vector3 &Largest, vector3 const &Position, matrix3 const &Matrix, vector3 const &Extent)
{
	for (int X = 0; X < 2; ++X) {
		for (int Y = 0; Y < 2; ++Y) {
			for (int Z = 0; Z < 2; ++Z) {
				vector3 Corner = Position;
				Corner += ((X ? 1.0f : -1.0f) * Extent[0]) * GetColumn(Matrix, 0);
				Corner += ((Y ? 1.0f : -1.0f) * Extent[1]) * GetColumn(Matrix, 1);
				Corner += ((Z ? 1.0f : -1.0f) * Extent[2]) * GetColumn(Matrix, 2);
				for (uint32 Axis = 0; Axis < 3; ++Axis) {
					Smallest[Axis] = Minimum(Smallest[Axis], Corner[Axis]);
					Largest[Axis] = Maximum(Largest[Axis], Corner[Axis]);
				}
			}
		}
	}
}

void session::WriteBone(granny_transform_state &State, transform const &Local, matrix_transform const &World)
{
	bool IsLocal = (State.Present & LocalTransform) != 0;
	if (State.Present & PositionPresent) {
		MemoryCopy(State.Position, IsLocal ? &Local.GetPosition() : &World.GetPosition(), sizeof(State.Position));
	}
	if (State.Present & RotationMatrixPresent) {
		matrix3 Matrix;
		Matrix = ToMatrix(IsLocal ? Local.GetRotation() : World.GetRotation());
		WriteMatrix(State.RotationMatrix, Matrix, OutputOrder);
	}
	if (State.Present & RotationPresent) {
		MemoryCopy(State.Rotation, IsLocal ? &Local.GetRotation() : &World.GetRotation(), sizeof(State.Rotation));
	}
	if (State.Present & ScalePresent) {
		if (IsLocal) {
			WriteMatrix(State.Scale, Local.GetScale(), OutputOrder);
		} else {
			matrix3 Scale = ToMatrix(Conjugate(World.GetRotation()));
			Scale = Multiply(Scale, World.GetMatrix());
			WriteMatrix(State.Scale, Scale, OutputOrder);
		}
	}
	if (State.Present & MatrixPresent) {
		if (IsLocal) {
			matrix3 Matrix = Multiply(ToMatrix(Local.GetRotation()), Local.GetScale());
			WriteMatrix(State.Matrix, Matrix, OutputOrder);
		} else {
			WriteMatrix(State.Matrix, World.GetMatrix(), OutputOrder);
		}
	}
}

// Takes the present transform of the bone with the same name; a relative pose gets what differs from the rest pose.
bool session::CopyBone(pose *Pose, skeleton *Object, uint32 Bone)
{
	uint32 Index = 0;
	if (Object->FindBone(Pose->GetName(Bone).GetText(), Index)) {
		bone *Source = Object->GetBone(Index);
		transform Current = Source->GetCurrent();
		if (Pose->Get4()) {
			Current = Multiply(Inverse(Source->GetRest()), Current);
		}
		Pose->SetPosition(Bone, Current.GetPosition());
		Pose->SetRotation(Bone, Current.GetRotation());
		Pose->SetScale(Bone, Current.GetScale());
		return true;
	}
	return false;
}

// The two Combine functions are complete and equal when the quaternion product of vector_types.h counts 290 to 292 inline units.
void session::Combine(transform const &Old, uint32 Operation, vector3 &Position)
{
	switch (Operation) {
		case TransformOperation: {
			transform New;
			New.SetPosition(Position);
			Position = Multiply(Old, New).Position;
			break;
		}
		case AddOperation:
			Position += Old.Position;
			break;
	}
}

void session::Combine(transform const &Old, uint32 Operation, quaternion &Rotation)
{
	switch (Operation) {
		case AddOperation:
			Rotation = Multiply(Rotation, Old.GetRotation());
			break;
		case TransformOperation: {
			transform New;
			New.SetRotation(Rotation);
			Rotation = Multiply(Old, New).GetRotation();
			break;
		}
	}
}

static uint32 __stdcall OpenDefaultFile(void *Context, char const *Name, void **File)
{
	HANDLE Handle = CreateFileA(Name, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
	*File = Handle;
	return Handle != INVALID_HANDLE_VALUE ? GrannyOK : GrannyUnableToReadFromFile;
}

static uint32 __stdcall CloseDefaultFile(void *Context, void *File)
{
	CloseHandle(File);
	return GrannyOK;
}

static uint32 __stdcall SeekDefaultFile(void *Context, void *File, uint32 Position)
{
	return SetFilePointer(File, Position, 0, FILE_BEGIN) != 0xffffffff ? GrannyOK : GrannyUnableToReadFromFile;
}

static uint32 __stdcall ReadDefaultFile(void *Context, void *File, uint32 Size, void *Buffer)
{
	DWORD BytesRead = 0;
	if (ReadFile(File, Buffer, Size, &BytesRead, 0) == TRUE && BytesRead == Size) {
		return GrannyOK;
	}
	return GrannyUnableToReadFromFile;
}
