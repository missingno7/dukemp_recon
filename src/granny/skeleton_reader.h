// What the two files of the skeleton reader share, and the stores a skeleton is read into. All names are ours.
#ifndef GRANNY_SKELETON_READER_H
#define GRANNY_SKELETON_READER_H
#include "granny/granny_file.h"
#include "granny/section_0c00.h"
#include "granny/shape.h"
#include "granny/skeleton.h"

struct mesh_store {
	collection<mesh> *Meshes;                                    // 0x00
};

class texture_map {                                              // 12 bytes, from the numbers in the file to textures
public:
	texture_map();                                               // 0x297f0
	~texture_map();                                              // 0x29810
	reference<texture> *Find(uint32 Number);                     // 0x29790

private:
	void *Root;                                                  // 0x00
	uint32 field_4;                                              // 0x04
	bool field_8;                                                // 0x08
};

struct texture_store {
	bool Read(section const &Section, texture_map &Textures);    // 0x28850
	void Read(granny_file &File, texture_map &Textures);   // 0x28b90
};

enum { Unused = 0xfffffffe, LastOfChain = 0xffffffff };         // ends of the chains of points with the same position

void ReadShape(granny_file &File, skeleton &Skeleton, mesh_store &Meshes, triangle_groups &Groups, section_0c00 &Source, uint32 Index, shape &Shape, texture_map &Textures);
void AddTriangles(mesh &Mesh, growing_array<uint32> &Chain, triangle_group &Group, shape &Shape, point_lists &Points, bool HasFirst, uint32 First, vector3 const &NewFirst, bool HasSecond, uint32 Second, vector3 const &NewSecond, uint16 *Corners, uint32 &PointCount);

#endif
