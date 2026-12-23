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

inline real32 Length(quaternion const &Q)
{
	real32 Sum = Q[0] * Q[0];
	for (uint32 Index = 1; Index < 4; ++Index) {
		Sum += Q[Index] * Q[Index];
	}
	return (real32)sqrt(Sum);
}

// False if the length is zero or not a number.
inline bool Normalize(quaternion &Q)
{
	real32 Size = Length(Q);
	if (Size > 0.0f && Size < Infinity32) {
		real32 Scale = 1.0f / Size;
		for (uint32 Index = 0; Index < 4; ++Index) {
			Q[Index] *= Scale;
		}
		return true;
	}
	return false;
}

static bool IsOrder(uint32 Value);
static uint32 __stdcall OpenDefaultFile(void *Context, char const *Name, void **File);
static uint32 __stdcall CloseDefaultFile(void *Context, void *File);
static uint32 __stdcall SeekDefaultFile(void *Context, void *File, uint32 Position);
static uint32 __stdcall ReadDefaultFile(void *Context, void *File, uint32 Size, void *Buffer);

uint32 LastHandle = 0x82ca5e28;
uint32 const HandleSteps[8] = {5, 13, 2, 17, 1, 7, 11, 3};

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

// Near: CloseModel, CloseAnimation, ClosePose and ReleaseControlledAnimation make the same calls in the original, but it
// keeps the found node in a frame of another size; splay_tree::Search (0x3b930) has no body yet.
granny_result session::CloseModel(granny_model const &Model, call_log_entry &Call)
{
	splay_iterator<uint32, model_entry *> Found = Models.Search(Model.Model);
	if (!Found.Node) {
		return Call.End(GrannyInvalidHandle);
	}
	model_entry *Entry = Found.Node->Value;
	Models.Remove(Found.Node);
	delete Entry;
	return Call.End(GrannyOK);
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
	splay_iterator<uint32, animation_entry *> Found = AnimationEntries.Search(Animation.Animation);
	if (!Found.Node) {
		return Call.End(GrannyInvalidHandle);
	}
	animation_entry *Entry = Found.Node->Value;
	AnimationEntries.Remove(Found.Node);
	delete Entry;
	return Call.End(GrannyOK);
}

granny_result session::OpenSequence(granny_sequence *Sequence, granny_model const &Model, call_log_entry &Call)
{
	splay_iterator<uint32, model_entry *> Found = Models.Search(Model.Model);
	if (!Found.Node) {
		return Call.End(GrannyInvalidHandle);
	}
	owned_pointer<skeleton> Object(Found.Node->Value->Skeleton.GetPointer()->Copy(*Controller.GetPointer()));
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
	splay_iterator<uint32, sequence_entry *> Found = Sequences.Search(Sequence.Sequence);
	if (!Found.Node) {
		return Call.End(GrannyInvalidHandle);
	}
	sequence_entry *Entry = Found.Node->Value;
	Sequences.Remove(Found.Node);
	Controller.GetPointer()->RemoveSkeleton(Entry->Object);
	delete Entry;
	return Call.End(GrannyOK);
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
		Entry->Pose->AddReference();
		return Call.End(GrannyOK);
	}
	delete Entry;
	delete New;
	return Call.End(GrannyOutOfHandles);
}

granny_result session::ClosePose(granny_pose const &Pose, call_log_entry &Call)
{
	splay_iterator<uint32, pose_entry *> Found = Poses.Search(Pose.Pose);
	if (!Found.Node) {
		return Call.End(GrannyInvalidHandle);
	}
	pose_entry *Entry = Found.Node->Value;
	Poses.Remove(Found.Node);
	Entry->Pose->Release();
	delete Entry;
	return Call.End(GrannyOK);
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
	if (!CopyBone(Entry->Pose, Second->Object, Bone)) {
		return Call.End(GrannyInvalidString);
	}
	return Call.End(GrannyOK);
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
	if (Normalize(Rotation)) {
		Combine(Entry->Pose->GetTransform(Bone), Operation, Rotation);
		Entry->Pose->SetRotation(Bone, Rotation);
	}
	return Call.End(GrannyOK);
}

granny_result session::AddControlledPose(granny_sequence Sequence, granny_pose Pose, real64 Duration, granny_control *Control, call_log_entry &Call)
{
	splay_iterator<uint32, sequence_entry *> Found = Sequences.Search(Sequence.Sequence);
	if (!Found.Node) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *Object = Found.Node->Value->Object;
	splay_iterator<uint32, pose_entry *> Second = Poses.Search(Pose.Pose);
	if (!Second.Node) {
		return Call.End(GrannyInvalidHandle);
	}
	pose_entry *PoseEntry = Second.Node->Value;
	owned_pointer<cas::animation_affector> Affector(true, false, new cas::pose_affector(PoseEntry->Pose, Duration, *Object, *Object, Object));
	Affector.GetPointer()->SetStartTime(Controller.GetPointer()->GetTime());
	Controller.GetPointer()->AddAffector(Affector);
	control_entry *Entry = new control_entry(Affector.GetPointer());
	if (AddHandle(Controls, Control->Control, Entry)) {
		Affector.GetPointer()->SetUncontrolled(false);
		Control->Sequence = Sequence.Sequence;
		return Call.End(GrannyOK);
	}
	delete Entry;
	return Call.End(GrannyOutOfHandles);
}

// GrannySetPoseUserData calls this one, too.
granny_result session::GetPoseUserData(uint32 *Data, uint32 Index, granny_pose Pose, call_log_entry &Call)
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
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *Object = Entry->Object;
	if (!Sequences.Get(Other.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	skeleton *OtherObject = Entry->Object;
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
	*Enabled = Entry->Object->field_6c;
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
	*Accumulating = Entry->Object->field_6d;
	return Call.End(GrannyOK);
}

granny_result session::SetSequenceAccumulating(uint32 Accumulating, granny_sequence const &Sequence, call_log_entry &Call)
{
	sequence_entry *Entry;
	if (!Sequences.Get(Sequence.Sequence, Entry)) {
		return Call.End(GrannyInvalidHandle);
	}
	Entry->Object->field_6d = Accumulating != 0;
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
	if (!Affector) {
		return Call.End(GrannyOperationFailure);
	}
	Affector->SetUncontrolled(true);
	return Call.End(GrannyOK);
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
	if (!Affector) {
		return Call.End(GrannyOperationFailure);
	}
	control_entry *Entry = new control_entry(Affector);
	if (AddHandle(Controls, Control->Control, Entry)) {
		Affector->SetUncontrolled(false);
		Control->Sequence = Sequence.Sequence;
		return Call.End(GrannyOK);
	}
	delete Entry;
	return Call.End(GrannyOutOfHandles);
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
	splay_iterator<uint32, control_entry *> Found = Controls.Search(Control.Control);
	if (!Found.Node) {
		return Call.End(GrannyInvalidHandle);
	}
	control_entry *Entry = Found.Node->Value;
	Controls.Remove(Found.Node);
	Entry->Affector->SetUncontrolled(true);
	delete Entry;
	return Call.End(GrannyOK);
}

granny_result session::RemoveControlledAnimation(granny_control const &Control, call_log_entry &Call)
{
	sequence_entry *First;
	if (!Sequences.Get(Control.Sequence, First)) {
		return Call.End(GrannyInvalidHandle);
	}
	splay_iterator<uint32, control_entry *> Found = Controls.Search(Control.Control);
	if (!Found.Node) {
		return Call.End(GrannyInvalidHandle);
	}
	control_entry *Entry = Found.Node->Value;
	Controls.Remove(Found.Node);
	Controller.GetPointer()->RemoveAffector(Entry->Affector);
	delete Entry;
	return Call.End(GrannyOK);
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
	cas::animation_affector *Affector = Entry->Affector;
	switch (Parameter) {
		case StartTimeParameter:
			Affector->SetStartTime(Value);
			break;
		case EndTimeParameter:
			Affector->SetEndTime(Value);
			break;
		case SpeedParameter: {
			real64 OldSpeed = Affector->GetSpeed();
			real64 Start = Affector->GetStartTime();
			real64 OldDuration = Affector->GetTotalDuration();
			real64 Now = Controller.GetPointer()->GetTime();
			Affector->SetSpeed(Value);
			bool WasMoving = OldDuration > 0.0 && OldSpeed > 0.0;
			if (Value > 0.0) {
				real64 NewDuration = Affector->GetTotalDuration();
				if (WasMoving) {
					Affector->SetStartTime((Now - Start) / OldDuration * (OldDuration - NewDuration) + Start);
				} else {
					real64 Last = Affector->GetLastTime();
					Affector->SetStartTime(Affector->GetStartTime() - (Last - Now));
				}
			}
			break;
		}
		case LoopCountParameter:
			Affector->SetLoopCount(Value);
			break;
		case WeightParameter:
			Affector->SetWeight((real32)Value);
			break;
		case StartWeightParameter:
			Affector->SetStartWeight((real32)Value);
			break;
		case EaseInParameter:
			Affector->SetEaseIn(Value);
			break;
		case EndWeightParameter:
			Affector->SetEndWeight((real32)Value);
			break;
		case EaseOutParameter:
			Affector->SetEaseOut(Value);
			break;
		default:
			return Call.End(GrannyInvalidIndex);
	}
	return Call.End(GrannyOK);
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

granny_result session::UnlockRenderingState(rendering_state const *State, call_log_entry &Call)
{
	if (State != LockedState) {
		return Call.End(GrannyInvalidPointer);
	}
	sequence_entry *Entry;
	if (!Sequences.Get(State->Sequence, Entry)) {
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
	Intersection.field_1c = Intersection.field_28;
	Intersection.field_24 = Intersection.field_48;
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
			NormalizeNormals = Value != 0;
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
	while ((uint32)Models.Count > 0) {
		model_entry *Entry = Models.Root->GetFirst()->Value;
		Models.Remove(Models.Root->GetFirst());
		delete Entry;
	}
	while ((uint32)AnimationEntries.Count > 0) {
		animation_entry *Entry = AnimationEntries.Root->GetFirst()->Value;
		AnimationEntries.Remove(AnimationEntries.Root->GetFirst());
		delete Entry;
	}
	while ((uint32)Sequences.Count > 0) {
		sequence_entry *Entry = Sequences.Root->GetFirst()->Value;
		Sequences.Remove(Sequences.Root->GetFirst());
		delete Entry;
	}
	while ((uint32)Controls.Count > 0) {
		control_entry *Entry = Controls.Root->GetFirst()->Value;
		Controls.Remove(Controls.Root->GetFirst());
		delete Entry;
	}
	while ((uint32)Poses.Count > 0) {
		pose_entry *Entry = Poses.Root->GetFirst()->Value;
		Poses.Remove(Poses.Root->GetFirst());
		Entry->Pose->Release();
		delete Entry;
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
	Texture->Name = Object->Name.GetText();
	Texture->FileName = Object->FileName.GetText();
	Texture->Description = Object->Description.GetText();
	if (Object->Pixels.GetPointer()) {
		image_layout const *Best = 0;
		uint32 BestDifference = 0xffffffff;
		uint32 BestFormat = 0;
		for (uint32 Format = 0; Format < TextureFormatCount; ++Format) {
			if (TextureFormats[Format]) {
				uint32 Difference = TextureStore.GetPointer()->GetDifference(Object->Layout, TextureLayouts[Format]);
				if (Difference < BestDifference) {
					BestDifference = Difference;
					Best = &TextureLayouts[Format];
					BestFormat = Format;
				}
			}
		}
		if (Best) {
			image_layout Layout = *Best;
			Layout.Width = Object->Layout.Width;
			Layout.Height = Object->Layout.Height;
			Layout.Stride = Layout.Width * Layout.PixelSize;
			if (TextureStore.GetPointer()->Load(*Object, Layout, TexturePixels)) {
				Texture->Format = BestFormat;
				Texture->Width = Layout.Width;
				Texture->Height = Layout.Height;
				Texture->PixelSize = Layout.PixelSize;
				Texture->Stride = Layout.Stride;
				Texture->Size = Layout.Size;
				Texture->Pixels = TexturePixels.GetPointer();
				PendingTexture = Texture;
				return Call.End(GrannyOK);
			}
			TexturePixels.Exchange(0, false);
			TextureLock.Exchange(0, false);
			return Call.End(GrannyNoTextureFormats);
		}
		TextureLock.Exchange(0, false);
		return Call.End(GrannyNoTextureFormats);
	}
	Texture->Format = 0;
	Texture->Width = Object->Layout.Width;
	Texture->Height = Object->Layout.Height;
	Texture->PixelSize = 0;
	Texture->Stride = 0;
	Texture->Size = 0;
	Texture->Pixels = 0;
	PendingTexture = Texture;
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
