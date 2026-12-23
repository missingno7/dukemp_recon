// The parts of a Granny file that carry the meshes of a skeleton: points, triangles and the triangles of one material. Only what the
// skeleton reader uses (units 0x24ff0 and 0x25a10). All names are ours.
#ifndef GRANNY_SHAPE_H
#define GRANNY_SHAPE_H
#include "granny/mesh_binding.h"
#include "granny/array.h"
#include "granny/section.h"

struct triangle_set {                                            // 0x10 bytes, one value of each corner (0xca5e0e05 or 0xca5e0e04)
	triangle_set();                                              // 0x25130
	~triangle_set();                                             // 0x14a0
	void Clear();                                                // 0x25140
	void Read(section const &Source);                            // 0x250e0

	uint32 Size;                                                 // 0x00, of the values that all corners share
	real32 const *Constant;                                      // 0x04
	uint32 Source;                                               // 0x08
	uint32 Column;                                               // 0x0c, in the records of the group if there is no shared value
};

struct triangle_group_data {                                     // 0xca5e0e02
	uint32 Part, Material;
};

class triangle_group {                                           // 0x18 bytes, triangles with the same material
public:
	uint32 GetPart() const;                                      // 0x10980
	uint32 GetMaterial() const;                                  // 0x21920
	uint32 GetCount() const;                    // 0x25b50
	uint32 GetColumnCount() const;        // 0x20b10
	uint32 GetSetCount() const;       // 0x109a0
	real32 const *GetConstant(uint32 Set) const;                 // 0x25150, 0 if every corner has its own value
	uint32 GetSource(uint32 Set) const;                          // 0x25180
	uint32 GetTriangle(uint32 Index) const;                      // 0x251b0
	uint32 GetCorner(uint32 Index, uint32 Corner, uint32 Set) const; // 0x251e0
	void Read(section const &Section);                           // 0x25250
	triangle_group();                                            // 0x253f0
	~triangle_group();                                           // 0x25440
	void Clear();                                                // 0x25470

private:
	uint32 const *GetRecord(uint32 Index) const;                 // 0x254c0

	triangle_group_data const *Data;                             // 0x00
	uint32 ColumnCount;                                          // 0x04
	array<triangle_set> Sets;                                    // 0x08, section 0xca5e0e03
	uint32 Count;                                                // 0x10
	uint32 const *Records;                                       // 0x14, for each triangle its number and three corners of ColumnCount words
};

struct triangle_groups_data {                                    // 0xca5e0e00
	uint32 Number;
};

class triangle_groups {                                          // 0x0c bytes
public:
	uint32 GetNumber() const;                                    // 0x10980
	uint32 GetCount() const;        // 0x20b10
	triangle_group *GetGroup(uint32 Index);                      // 0x254e0
	void Read(section const &Section);                           // 0x25510
	triangle_groups();                                           // 0x256f0
	~triangle_groups();                                          // 0x25740
	void Clear();                                                // 0x25770

private:
	triangle_groups_data const *Data;                            // 0x00
	array<triangle_group> Groups;                                // 0x04, section 0xca5e0e07
};

struct point_set {                                               // 0x0c bytes, a further value of each point (0xca5e0804)
	uint32 Width;                                                // 0x00, in words
	uint32 Count;                                                // 0x04
	real32 const *Values;                                        // 0x08
};

class point_lists {                                              // 0x18 bytes
public:
	uint32 GetPointCount() const;          // 0x25b00
	real32 const *GetPoint(uint32 Index) const;                  // 0x25b10
	real32 const *GetNormal(uint32 Index) const;                 // 0x25b30
	uint32 GetSetCount() const;       // 0x25b50
	uint32 GetExtraCount(uint32 Set) const;                      // 0x25b60
	real32 const *GetExtra(uint32 Set, uint32 Index) const;      // 0x25b90
	void Read(section const &Section);                           // 0x25bd0
	point_lists();                                               // 0x25de0
	~point_lists();                                              // 0x25e40
	void Clear();                                                // 0x25e50

private:
	uint32 PointCount;                                           // 0x00
	real32 const *Points;                                        // 0x04, three for each
	uint32 NormalCount;                                          // 0x08
	real32 const *Normals;                                       // 0x0c
	array<point_set> Sets;                                       // 0x10
};

struct shape_weights_data {                                      // 0xca5e0702, followed by the weights of each point
	uint32 PointCount, Number;
};

class shape {                                                    // 0x24 bytes
public:
	uint32 GetWeightedCount() const;   // 0x20b10
	uint32 GetWeightOffset(uint32 Point) const;                  // 0x25e90
	void CopyWeights(array<weight_word> &Weights) const;         // 0x25ec0
	uint32 GetTriangleCount() const;    // 0x25f50
	uint32 GetPointNumber(uint32 Triangle, uint32 Corner) const; // 0x25f60
	uint32 GetNormalNumber(uint32 Triangle, uint32 Corner) const; // 0x25fa0
	uint32 GetPointListCount() const;   // 0x25fe0
	point_lists *GetPoints(uint32 Index);                        // 0x25ff0
	void Read(section const &Section);                           // 0x26020
	shape();                                                     // 0x26250
	~shape();                                                    // 0x262c0
	void Clear();                                                // 0x26330

private:
	uint32 Number;                                               // 0x00
	array<uint32> Offsets;                                       // 0x04, of the weights of each point
	uint32 WeightSize;                                           // 0x0c, in words
	uint32 const *WeightData;                                    // 0x10
	uint32 TriangleCount;                                        // 0x14
	uint32 const *Indices;                                       // 0x18, for each triangle three points and three normals
	array<point_lists> Points;                                   // 0x1c, section 0xca5e0604
};

#endif
