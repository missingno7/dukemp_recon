// The parts of a Granny file that carry the meshes of a skeleton: points, triangles and the triangles of one material. Only what the
// skeleton reader uses; their own unit (0x25150-0x26010) is not reconstructed yet. All names are ours.
#ifndef GRANNY_SHAPE_H
#define GRANNY_SHAPE_H
#include "granny/mesh_binding.h"
#include "granny/array.h"

class triangle_group {                                           // 0x18 bytes, triangles with the same material
public:
	uint32 GetPart() const;                                      // 0x10980
	uint32 GetMaterial() const;                                  // 0x21920
	uint32 GetCount() const;                                     // 0x25b50
	real32 const *GetConstant(uint32 Set) const;                 // 0x25150, 0 if every corner has its own value
	uint32 GetSource(uint32 Set) const;                          // 0x25180
	uint32 GetTriangle(uint32 Index) const;                      // 0x251b0
	uint32 GetCorner(uint32 Index, uint32 Corner, uint32 Set) const; // 0x251e0
};

class triangle_groups {                                          // 0x0c bytes
public:
	uint32 GetNumber() const;                                    // 0x10980
	uint32 GetCount() const;                                     // 0x20ad0
	triangle_group *GetGroup(uint32 Index);                      // 0x254e0
};

class point_lists {                                              // 0x18 bytes
public:
	uint32 GetPointCount() const;                                // 0x25b00
	real32 const *GetPoint(uint32 Index) const;                  // 0x25b10
	real32 const *GetNormal(uint32 Index) const;                 // 0x25b30
	real32 const *GetExtra(uint32 Set, uint32 Index) const;      // 0x25b90
};

class shape {                                                    // 0x24 bytes
public:
	uint32 GetWeightedCount() const;                             // 0x20ad0
	uint32 GetWeightOffset(uint32 Point) const;                  // 0x25e90
	void CopyWeights(array<weight_word> &Weights) const;         // 0x25ec0
	uint32 GetTriangleCount() const;                             // 0x25f50
	uint32 GetPointNumber(uint32 Triangle, uint32 Corner) const; // 0x25f60
	uint32 GetNormalNumber(uint32 Triangle, uint32 Corner) const; // 0x25fa0
	point_lists *GetPoints(uint32 Index);                        // 0x25ff0
};

#endif
