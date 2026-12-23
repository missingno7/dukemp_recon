// granny.dll 0x2b430-0x2d820, class cas::rst_controller and its tracks. Names are ours.
#include <math.h>
#include "granny/rst_controller.h"
#include "granny/bone_binding.h"
#include "granny/change_basis.h"
#include "granny/granny_file.h"
#include "granny/handlers.h"
#include "granny/motion.h"
#include "granny/section_1200.h"
#include "granny/streams.h"

static char const *const StandardObject = "__Standard";
static char const *const ObjectName = "__ObjectName";

rst_key &rst_track::Key(real32 Time)
{
	iterator Last = End();
	iterator Found = End();
	for (iterator Position = Begin(); Position != End() && Found == End(); ++Position) {
		if ((*Position).Time < Time) {
			Last = Position;
		}
		if ((*Position).Time == Time) {
			Found = Position;
		}
	}
	if (Last != End()) {
		++Last;
	} else {
		Last = Begin();
	}
	if (Found == End()) {
		rst_key New;
		Found = Insert(Last, New);
		(*Found).Time = Time;
	}
	return *Found;
}

void rst_track::Find(real32 Time, rst_key *&Before, rst_key *&After)
{
	Before = 0;
	After = 0;
	for (iterator Position = Begin(); Position != End() && !After; ++Position) {
		if ((*Position).Time <= Time) {
			Before = &*Position;
		}
		if ((*Position).Time >= Time) {
			After = &*Position;
		}
	}
}

namespace cas {

bool rst_controller::HasTrack(uint32 Bone)
{
	if (Motions.GetCount()) {
		return Motions[Bone] != 0;
	}
	return Tracks[Bone].GetCount() != 0;
}

// Not equal yet (7 of 310 bytes): where the key after is the first one, the original sets Wrapped before it stores After. 660,000 variants of tools/search.py found nothing.
bool rst_controller::GetTransform(uint32 Bone, real64 Time, bool Loop, transform &Result)
{
	real32 LocalTime = (real32)Time;
	if (Loop) {
		LocalTime = fmodf(LocalTime, (real32)Duration);
	}
	if (Motions.GetCount()) {
		motion *Motion = Motions[Bone];
		if (Motion) {
			return Motion->Sample(LocalTime, Loop, Result);
		}
		return false;
	}
	bool Known = false;
	rst_track &Track = Tracks[Bone];
	rst_key *Before = 0;
	rst_key *After = 0;
	Track.Find(LocalTime, Before, After);
	if (!Before) {
		Before = After;
	}
	bool Wrapped = false;
	if (!After) {
		if (Loop) {
			After = &*Track.Begin();
			Wrapped = true;
		} else {
			After = Before;
		}
	}
	if (Before && After) {
		real64 Span = After->Time;
		if (Wrapped) {
			Span += Duration;
		}
		Span -= Before->Time;
		if (Span == 0.0) {
			Result = After->Value;
		} else {
			real64 Passed = LocalTime - Before->Time;
			Result = Before->Value;
			Result.Blend((real32)(Passed / Span), After->Value);
		}
		Known = true;
	}
	return Known;
}

void rst_controller::ApplyBones(bone_binding &Binding, real64 Time, real32 Weight)
{
	for (uint32 Index = 1; Index < GetBoneCount(); ++Index) {
		bone *Target = Binding.GetBone(Index);
		if (Target) {
			transform const &Offset = Binding.GetOffset(Index);
			transform Motion;
			if (GetTransform(Index, Time, false, Motion)) {
				Motion.Multiply(Offset);
				if (Weight == 1.0f) {
					Target->Current = Motion;
				} else {
					Target->Current.Blend(Weight, Motion);
				}
			}
		}
	}
}

// Not equal yet, but complete: the same statements with other inline expansions (1,660 bytes, ours 1,440). The original calls transform() for Start
// and Stop and still expands Inverse(transform) after them. That needs transform() at 116 inline units or fewer, Inverse has 122 or more in every
// form that keeps its other users equal.
bool rst_controller::GetMotion(real64 From, real64 To, transform &Motion, bool Loop)
{
	if (HasTrack(0)) {
		real64 End = To;
		if (To > Duration) {
			End = Duration;
			real64 Rest = To - Duration;
			transform First;
			transform Last;
			if (GetTransform(0, 0.0, false, First) && GetTransform(0, Rest, false, Last)) {
				Motion = Multiply(Multiply(Motion, Inverse(First)), Last);
			}
		}
		transform Start;
		transform Stop;
		if (GetTransform(0, From, false, Start) && GetTransform(0, End, false, Stop)) {
			Motion = Multiply(Multiply(Motion, Inverse(Start)), Stop);
		}
		return true;
	}
	return false;
}

bool rst_controller::GetPlacement(real64 Time, transform &Placement, bool Loop)
{
	bool Result = false;
	if (HasTrack(0)) {
		GetTransform(0, Time, true, Placement);
		Result = true;
	}
	return Result;
}

void rst_controller::ChangeBasis(real32 const *Move, real32 const *Matrix)
{
	if (Motions.GetCount()) {
		for (uint32 Index = 0; Index < Motions.GetCount(); ++Index) {
			if (Motions[Index]) {
				Motions[Index]->ChangeBasis(Move, Matrix);
			}
		}
	} else {
		matrix3 InverseMatrix = Inverse(*(matrix3 const *)Matrix);
		for (uint32 Index = 0; Index < Tracks.GetCount(); ++Index) {
			rst_track &Track = Tracks[Index];
			for (rst_track::iterator Position = Track.Begin(); Position != Track.End(); ++Position) {
				transform &Value = (*Position).Value;
				::ChangeBasis(Move, Matrix, &InverseMatrix.E[0][0], &Value.Position.E[0], &Value.Rotation.E[0], &Value.Scale.E[0][0]);
			}
		}
	}
}

rst_controller::rst_controller() : Duration(0.0), Origin(Zero), Axes(Identity) {}

rst_controller::~rst_controller()
{
	for (uint32 Index = 0; Index < Motions.GetCount(); ++Index) {
		if (Motions[Index]) {
			Motions[Index]->Destroy();
		}
	}
}

bool rst_controller::Load(file_system &System, string const &Name, motion_handler &Handler)
{
	bool Result = false;
	owned_pointer<read_stream> Stream(System.Open(Name.GetText()));
	if (Stream.GetPointer()) {
		section_file File(Stream.GetPointer());
		if (File.GetEntryCount()) {
			if (File.GetEntry(0)->Type == 0xCA5E0100) {
				Result = ReadSections(File);
			} else {
				granny_file Contents;
				Contents.Read(File, 0x40e);
				Result = ReadFile(Contents, Handler);
			}
		}
	}
	return Result;
}

bool rst_controller::ReadSections(section_file &File)
{
	string_table Strings;
	for (uint32 Entry = 0; Entry < File.GetEntryCount(); ++Entry) {
		if (File.GetEntry(Entry)->Type == 0xCA5E0100) {
			File.Load(Entry);
			for (uint32 Node = 0; Node < File.GetNodeCount(); ++Node) {
				switch (File.GetNode(Node)->Type) {
					case 0xCA5E0400:
						ReadBones((rst_bones_data const *)File.GetData(Node));
						break;
					case 0xCA5E0200:
						Strings.Read(*(string_table_data const *)File.GetData(Node));
						break;
					case 0xCA5E0500:
						ReadName(Strings, (rst_name_data const *)File.GetData(Node));
						break;
					case 0xCA5E0501:
						ReadKey((rst_key_data const *)File.GetData(Node));
						break;
				}
			}
		}
	}
	return true;
}

// Not equal yet. Known (measured with overlay headers): ~owner_node without its two locals (45 units) and `T *Place = To;` in ConstructAt (67) give exactly the
// calls of the original; then only one more stack slot is missing (frame 0x68, the temporary string does not share one with those of the quaternion).
// Neither can stay: that destructor makes 0x18db0, 0x19890, 0x19ff0 and 0x1ae90 unequal, that ConstructAt 0x2d2e0.
void rst_controller::ReadBones(rst_bones_data const *Data)
{
	Tracks.SetCount(Data->BoneCount);
	Names.SetCount(Data->BoneCount);
}

void rst_controller::ReadName(string_table const &Strings, rst_name_data const *Data)
{
	Names[Data->Bone] = Strings.Get(Data->Name);
}

void rst_controller::ReadKey(rst_key_data const *Data)
{
	rst_track &Track = Tracks[Data->Bone];
	transform Value;
	Value.SetPosition(vector3(Data->Position));
	Value.SetRotation(quaternion(Data->Rotation));
	Value.Scale = matrix3(Data->Scale);
	Track.Key(Data->Time).SetValue(Value);
	if (Data->Time > Duration) {
		Duration = Data->Time;
	}
}

// Not equal yet: the original expands array<motion *>::Allocate with its Resize, ours calls Resize (inlining budget). Writing the three lines of
// SetPlacement here expands it, but then other parts differ.
bool rst_controller::ReadFile(granny_file &File, motion_handler &Handler)
{
	SetPlacement(File.GetOrigin().GetOrigin(), File.GetOrigin().GetAxes());
	if (File.GetPart1200Count() > 1) {
		section_1200 *Part = File.GetPart1200(1);
		uint32 Count = Part->GetSecondCount();
		Motions.Allocate(Count);
		Names.SetCount(Count);
		for (uint32 Index = 0; Index < Count; ++Index) {
			section_1204 *Track = Part->GetSecond(Index);
			section_0b01_part *Bone = File.GetPart0b01(Track->Get0());
			if (Bone) {
				section_0f00 *Object = FindObject(File, Bone->GetNumbers(), StandardObject);
				if (Object) {
					Names[Index] = FindValue(File, *Object, ObjectName);
				}
			}
			Motions[Index] = Handler.Open(Track->Get8(), Track->GetRestSize(), Track->GetRest());
			if (Motions[Index]) {
				real64 Length = Motions[Index]->GetDuration();
				if (Length > Duration) {
					Duration = Length;
				}
			}
		}
		return true;
	}
	return false;
}

}
