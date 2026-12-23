// The class with everything that was read from a Granny file (unit 0x226b0). All names are ours.
#ifndef GRANNY_GRANNY_FILE_H
#define GRANNY_GRANNY_FILE_H
#include "granny/section_0b01.h"
#include "granny/section_0f00.h"
#include "granny/file_origin.h"

class section_0a01_part;
class section_0304_part;
class section_0505;
class shape;
class section_0c00;
class section_0d00;
class triangle_groups;
class section_1200;

class granny_file {                                              // 0xbc bytes
public:
	char const *GetText(uint32 Index);                           // 0x228c0
	file_origin &GetOrigin();                                    // 0x228d0
	uint32 GetObjectCount();                                     // 0x228e0
	section_0f00 *GetObject(uint32 Index);                       // 0x228f0
	uint32 GetPart0b01Count();                                   // 0x22920
	section_0b01_part *GetPart0b01(uint32 Index);                // 0x22930
	uint32 GetTextureCount();                                    // 0x22960
	section_0304_part *GetTexture(uint32 Index);                 // 0x22970
	uint32 GetBonesCount();                                      // 0x229a0
	section_0505 *GetBones(uint32 Index);                        // 0x229b0
	uint32 GetShapeCount();                                      // 0x229e0
	shape *GetShape(uint32 Index);                               // 0x229f0
	uint32 GetSkeletonCount();                                   // 0x22a20
	section_0c00 *GetSkeleton(uint32 Index);                     // 0x22a30
	uint32 GetMaterialCount();                                   // 0x22a60
	section_0d00 *GetMaterial(uint32 Index);                     // 0x22a70
	uint32 GetTrianglesCount();                                  // 0x22aa0
	triangle_groups *GetTriangles(uint32 Index);                 // 0x22ab0
	uint32 GetPart1200Count();                                   // 0x22ae0
	section_1200 *GetPart1200(uint32 Index);                     // 0x22af0
	void ReadSection(section const &Source, uint32 Wanted);      // 0x22b20
	void Read(section_file &File, uint32 Wanted);                // 0x22d20
	granny_file();                                               // 0x22e40
	~granny_file();                                              // 0x22f90
	void Clear();                                                // 0x23130

private:
	string_table Strings;                                        // 0x00, of the entry with the contents
	string_table OriginStrings;                                  // 0x10, of the entry with the origin
	file_origin Origin;                                          // 0x20
	array<section_0f00> Objects;                                 // 0x6c, section 0xca5e0f03
	array<section_0a01_part> Parts0a01;                          // 0x74
	array<section_0b01_part> Parts0b01;                          // 0x7c
	array<section_0304_part> Textures;                           // 0x84
	array<section_0505> Bones;                                   // 0x8c, section 0xca5e0507
	array<shape> Shapes;                                         // 0x94, section 0xca5e0602
	array<section_0c00> Skeletons;                               // 0x9c, section 0xca5e0c01
	array<section_0d00> Materials;                               // 0xa4, section 0xca5e0d01
	array<triangle_groups> Triangles;                            // 0xac, section 0xca5e0e01
	array<section_1200> Parts1200;                               // 0xb4, section 0xca5e1205
};

// Texts an object of the file carries: name and value.
section_0f00 *FindObject(granny_file &File, section_0f04 const &Numbers, char const *Name);          // 0x20e50
char const *FindValue(granny_file &File, section_0f00 &Object, char const *Name);                    // 0x20ee0
char const *FindStandardValue(granny_file &File, section_0f04 const &Numbers, char const *Name);     // 0x20f70, of the object __Standard
char const *FindStandardValue(granny_file &File, uint32 Index, char const *Name);                    // 0x20fb0

#endif
