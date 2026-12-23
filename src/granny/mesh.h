// Points, normals, triangles and the bones that move them. All names are ours.
#ifndef GRANNY_MESH_H
#define GRANNY_MESH_H
#include "granny/array.h"
#include "granny/granny_string.h"
#include "granny/growing_array.h"
#include "granny/transform.h"

class mesh_binding;

// Runs of points, one after the other: number of points to skip, number of points, one real32 per point.
union weight_word {
	uint32 Number;
	real32 Weight;
};

struct mesh_bone {                                               // 0x7c bytes
	mesh_bone();                                                 // 0x29f90
	~mesh_bone();                                                // 0x2a000
	string const &GetName() const { return Name; }

	string Name;                                                 // 0x00
	matrix_transform FromRest;                                   // 0x04
	array<weight_word> Weights;                                  // 0x44
	matrix3 Matrix;                                              // 0x4c, result of the last Deform
	vector3 Position;                                            // 0x70
};

struct mesh_point : public vector3 {                             // its default constructor clears it, that of vector3 does not
	mesh_point(zero_tag const &Tag = Zero) : vector3(Tag) {}
};

class mesh {                                                     // 0x70 bytes
public:
	void Unload();                                               // empty
	bool IsRigid() const;                                        // 0x29f70
	void FindHeaviestBones(mesh_binding const &Binding, array<uint32> &BoneOfPoint); // 0x2a050
	void DeformPoints(uint32 Count, vector3 const *From, weight_word const *Weights, vector3 *To); // 0x2a340
	void DeformPoints(uint32 Bone, uint32 Count, vector3 const *From, vector3 *To); // 0x2a470
	void DeformNormals(uint32 Bone, uint32 Count, vector3 const *From, vector3 *To); // 0x2a500
	void Transform(vector3 const &Offset, matrix3 const &Matrix); // 0x2a580
	void DeformNormals(uint32 Count, vector3 const *From, weight_word const *const *Weights, vector3 *To); // 0x2a890
	void CopyPoints(uint32 Count, uint32 const *Copies, vector3 *Points); // 0x2a9c0
	void Deform(mesh_binding const &Binding, array<mesh_point> &NewPoints, bool PointsWanted, array<mesh_point> &NewNormals, bool NormalsWanted, bool Normalized); // 0x2aa80
	mesh();                                                      // 0x2ade0
	~mesh();                                                     // 0x2af70
	uint32 GetBoneCount() const { return Bones.GetCount(); }
	mesh_bone *GetBones() { return Bones.Begin(); }

	string field_0;                                              // 0x00
	string field_4;                                              // 0x04
	string field_8;                                              // 0x08
	growing_array<mesh_bone> Bones;                              // 0x0c
	array<mesh_point> Points;                                    // 0x18
	array<mesh_point> Normals;                                   // 0x20
	array<mesh_point> field_28;                                  // 0x28
	array<mesh_point> field_30;                                  // 0x30
	array<uint16> field_38;                                      // 0x38
	growing_array<array<uint16> > Triangles;                     // 0x40
	uint32 WeightedCount;                                        // 0x4c, points in Weights; the others are copies of them
	array<weight_word> Weights;                                  // 0x50, for each point: number of bones, then bone and weight for each
	array<uint32> Copies;                                        // 0x58, for each point: number of copies, then their numbers
	array<weight_word *> NormalWeights;                          // 0x60, for each normal its place in Weights
	array<uint32> field_68;                                      // 0x68
};

#endif
