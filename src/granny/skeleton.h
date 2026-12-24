// Bones, skeletons and the meshes that hang on them. All names are ours.
#ifndef GRANNY_SKELETON_H
#define GRANNY_SKELETON_H
#include "granny/counted.h"
#include "granny/granny_string.h"
#include "granny/growing_array.h"
#include "granny/mesh_binding.h"
#include "granny/transform.h"

class controller;
class skeleton;
class texture;
struct frame_scope;

struct bone {                                                    // 0x12c bytes
	bone();                                                      // 0x270f0
	~bone();                                                     // 0x27230
	void Start(skeleton &Skeleton);                              // 0x26ec0, finds the parent and builds the matrices of the rest pose
	void UpdateMatrix();                                         // 0x26f20
	transform GetTransformFrom(bone const *Ancestor) const;      // 0x26f60, 0: from the root
	void ChangeBasis(vector3 const &Move, matrix3 const &Matrix); // 0x26fc0, of the rest pose
	transform const &GetRest() const { return Rest; }
	transform const &GetCurrent() const { return Current; }
	void SetCurrent(transform const &NewCurrent) { Current = NewCurrent; }

	string Name;                                                 // 0x00
	string field_4;                                              // 0x04
	string field_8;                                              // 0x08
	real32 field_c;                                              // 0x0c
	vector3 field_10;                                            // 0x10
	uint32 FirstChild;                                           // 0x1c
	uint32 NextSibling;                                          // 0x20
	uint32 ParentIndex;                                          // 0x24, its own number for the root
	transform Rest;                                              // 0x28
	matrix_transform RestMatrix;                                 // 0x68
	bone *Parent;                                                // 0xa8
	transform Current;                                           // 0xac
	matrix_transform CurrentMatrix;                              // 0xec, from the root down
};

struct skeleton_mesh {                                           // 0x30 bytes
	skeleton_mesh(reference<mesh> const &NewMesh);               // 0x20290
	~skeleton_mesh();                                            // 0x20300

	string field_0;                                              // 0x00
	reference<mesh> Mesh;                                        // 0x04
	growing_array<reference<texture> > Textures;                 // 0x08, one for each list of triangles
	mesh_binding Binding;                                        // 0x14
};

// PROVEN from the constructor of skeleton: one small member behind Meshes has a constructor of its own (order of the stores and the budget for inline
// functions). That it is this pair is our choice; one around field_70, field_74 or field_78 gives the same bytes.
struct skeleton_switches {
	skeleton_switches() : Enabled(true), Accumulating(true) {}

	bool Enabled;
	bool Accumulating;
};
class skeleton {                                                 // 0xac bytes
public:
	skeleton();                                                  // 0x15af0
	~skeleton();                                                 // 0x15c50
	skeleton_mesh *GetFirstMesh();                               // 0x15480
	skeleton_mesh *GetEndMesh();                                 // 0x15490
	void Forget(controller &Controller, skeleton *Other);        // 0x15520, lets go of a skeleton that is removed
	bool SetMaster(controller &Controller, skeleton *Master);    // 0x15550, binds the meshes to the bones of the master
	bool Attach(controller &Controller, skeleton *Other, uint32 OtherBone, uint32 OwnBone, uint32 Keep, uint32 Unused); // 0x15600
	bool Detach(controller &Controller);                         // 0x15930
	void SetPosition(vector3 const &Position);                   // 0x159e0
	void Update(controller &Controller, frame_scope &Scope);     // 0x15a90
	owned_pointer<skeleton> Copy(controller &Controller);        // 0x15d20
	void Relink();                                               // 0x163b0, points the parents and the bindings at this object
	uint32 GetBoneCount() const;                                 // 0x25b50, the same code as for pose
	uint32 GetTriangleListCount() const { return field_5c; }
	bool IsEnabled() const { return Switches.Enabled; }
	void SetEnabled(bool Enabled) { Switches.Enabled = Enabled; }
	bool IsAccumulating() const { return Switches.Accumulating; }
	void SetAccumulating(bool Accumulating) { Switches.Accumulating = Accumulating; }
	transform const &GetPlacement() const { return Placement; }
	bone *GetFirstBone();                                        // 0x15450
	bone *GetEndBone();                                          // 0x15460
	bone *GetBone(uint32 Index);                                 // 0x15500
	bone *GetRoot() { return GetBone(RootIndex); }                // HYPOTHESIS from the inlining budget of Attach 0x15600
	bool FindBone(char const *Name, uint32 &Index);              // 0x154a0

	string field_0;                                              // 0x00
	string field_4;                                              // 0x04
	string field_8;                                              // 0x08
	uint32 RootIndex;                                            // 0x0c
	growing_array<bone> Bones;                                   // 0x10
	transform Placement;                                         // 0x1c
	uint32 field_5c;                                             // 0x5c, number of triangle lists of all meshes
	growing_array<skeleton_mesh> Meshes;                         // 0x60
	skeleton_switches Switches;                                  // 0x6c
	skeleton *field_70;                                          // 0x70, the master of the mesh bindings
	skeleton *field_74;                                          // 0x74, the skeleton this one is attached to
	uint32 field_78;                                             // 0x78, number of the frame of the last update
	vector3 field_7c;                                            // 0x7c
	matrix3 field_88;                                            // 0x88
};

bone *FindBone(skeleton &Skeleton, string const &Name);          // 0x16480, the end if there is none

#endif
