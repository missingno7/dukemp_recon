// Which bone of a skeleton each bone of a mesh belongs to. All names are ours.
#ifndef GRANNY_MESH_BINDING_H
#define GRANNY_MESH_BINDING_H
#include "granny/mesh.h"
#include "granny/skeleton.h"

class mesh_binding {                                             // 0x1c bytes
public:
	void Build(mesh &Mesh, skeleton *NewSkeleton);               // 0x1ce90
	uint32 GetBoneOfPoint(uint32 Point) const;                   // 0x1cf10
	mesh_binding();                                              // 0x1cf20
	~mesh_binding();                                             // 0x1cfc0

	skeleton *Skeleton;                                          // 0x00
	array<uint32> field_4;                                       // 0x04, element type unknown
	array<uint32> BoneIndices;                                   // 0x0c
	array<uint32> BoneOfPoint;                                   // 0x14
};

#endif
