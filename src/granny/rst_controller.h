// cas::rst_controller, an animation that was read from a file. Class name: RTTI. Member, method and other type names are ours.
#ifndef GRANNY_RST_CONTROLLER_H
#define GRANNY_RST_CONTROLLER_H
#include "granny/array.h"
#include "granny/granny_string.h"
#include "granny/growing_array.h"
#include "granny/key_list.h"
#include "granny/transform.h"
class bone_binding;
class granny_file;
class section_file;
class string_table;

struct rst_key {                                                 // 0x44 bytes
	real32 Time;                                                 // 0x00
	transform Value;                                             // 0x04

	void SetValue(transform const &NewValue) { Value = NewValue; }
};

// The keys of one bone, in the order of their times.
class rst_track : public key_list<rst_key> {                     // 0x50 bytes
public:
	rst_key &Key(real32 Time);                                   // 0x2b640, makes it if there is none
	void Find(real32 Time, rst_key *&Before, rst_key *&After);   // 0x2b710, the last one up to the time and the first one from it
};

// The sections of a file of the old kind.
struct rst_bones_data {                                          // 0xca5e0400
	uint32 field_0;
	uint32 BoneCount;
};

struct rst_name_data {                                           // 0xca5e0500
	uint32 Bone;
	uint32 field_4;
	uint32 Name;                                                 // number of a text
};

struct rst_key_data {                                            // 0xca5e0501
	real32 Time;
	uint32 Bone;
	real32 Position[3];                                          // 0x08
	real32 Rotation[4];                                          // 0x14
	real32 Scale[9];                                             // 0x24, rows
};

namespace cas {

class file_system;
class motion;
class motion_handler;

class rst_controller {                                           // 0x60 bytes, vtable 0x5fe84
public:
	rst_controller();                                            // 0x2c2e0
	virtual ~rst_controller();                                   // 0x2c3c0
	real64 GetDuration() const { return (Duration); }                                // the parentheses decide how 0x2dbb0 copies the number
	uint32 GetBoneCount() const { return Names.GetCount(); }
	string const *GetBoneNames() const { return Names.Begin(); }
	void SetPlacement(vector3 const &NewOrigin, matrix3 const &NewAxes) { Origin = NewOrigin; Axes = NewAxes; }
	bool HasTrack(uint32 Bone);                                  // 0x2b760
	bool GetTransform(uint32 Bone, real64 Time, bool Loop, transform &Result);       // 0x2b7a0
	void ApplyBones(bone_binding &Binding, real64 Time, real32 Weight);              // 0x2b8e0
	bool GetMotion(real64 From, real64 To, transform &Motion, bool Loop);            // 0x2ba00, of the root between two times
	bool GetPlacement(real64 Time, transform &Placement, bool Loop);                 // 0x2c080, of the root at a time
	void ChangeBasis(real32 const *Move, real32 const *Matrix);                      // 0x2c0c0
	bool Load(file_system &System, string const &Name, motion_handler &Handler);     // 0x2c4e0
	bool ReadSections(section_file &File);                       // 0x2c640, a file of the old kind
	void ReadBones(rst_bones_data const *Data);                  // 0x2c770
	void ReadName(string_table const &Strings, rst_name_data const *Data);           // 0x2c9a0
	void ReadKey(rst_key_data const *Data);                      // 0x2c9d0
	bool ReadFile(granny_file &File, motion_handler &Handler);   // 0x2caf0
	void Unload();                                               // empty

private:
	real64 Duration;                                             // 0x08
	growing_array<rst_track> Tracks;                             // 0x10, of a file of the old kind
	growing_array<string> Names;                                 // 0x1c, one for each bone
	array<motion *> Motions;                                     // 0x28, of a file of the new kind
	vector3 Origin;                                              // 0x30
	matrix3 Axes;                                                // 0x3c
};

}

#endif
