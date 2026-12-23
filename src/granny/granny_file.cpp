// granny.dll 0x226b0-0x24ff0. The file name is ours.
#include "granny/granny_file.h"
#include "granny/section_0a01.h"
#include "granny/section_0304.h"
#include "granny/section_0505.h"
#include "granny/section_0c00.h"
#include "granny/section_0d00.h"
#include "granny/section_1200.h"
#include "granny/shape.h"

template <class T> void ReadList(section const &Source, array<T> &List, uint32 First, bool Wanted)
{
	if (Wanted) {
		List.Resize(Source.GetChildCount() + First, true);
		for (section Part = Source.GetChildren(); Part.IsValid(); ++Part) {
			List[First++].Read(Part);
		}
	}
}

char const *granny_file::GetText(uint32 Index) { return Strings.Get(Index); }

file_origin &granny_file::GetOrigin() { return Origin; }

uint32 granny_file::GetObjectCount() { return Objects.GetCount(); }

section_0f00 *granny_file::GetObject(uint32 Index)
{
	section_0f00 *Result = 0;
	if (Index < GetObjectCount()) {
		Result = &Objects[Index];
	}
	return Result;
}

uint32 granny_file::GetPart0b01Count() { return Parts0b01.GetCount(); }

section_0b01_part *granny_file::GetPart0b01(uint32 Index)
{
	section_0b01_part *Result = 0;
	if (Index < GetPart0b01Count()) {
		Result = &Parts0b01[Index];
	}
	return Result;
}

uint32 granny_file::GetTextureCount() { return Textures.GetCount(); }

section_0304_part *granny_file::GetTexture(uint32 Index)
{
	section_0304_part *Result = 0;
	if (Index < GetTextureCount()) {
		Result = &Textures[Index];
	}
	return Result;
}

uint32 granny_file::GetBonesCount() { return Bones.GetCount(); }

section_0505 *granny_file::GetBones(uint32 Index)
{
	section_0505 *Result = 0;
	if (Index < GetBonesCount()) {
		Result = &Bones[Index];
	}
	return Result;
}

uint32 granny_file::GetShapeCount() { return Shapes.GetCount(); }

shape *granny_file::GetShape(uint32 Index)
{
	shape *Result = 0;
	if (Index < GetShapeCount()) {
		Result = &Shapes[Index];
	}
	return Result;
}

uint32 granny_file::GetSkeletonCount() { return Skeletons.GetCount(); }

section_0c00 *granny_file::GetSkeleton(uint32 Index)
{
	section_0c00 *Result = 0;
	if (Index < GetSkeletonCount()) {
		Result = &Skeletons[Index];
	}
	return Result;
}

uint32 granny_file::GetMaterialCount() { return Materials.GetCount(); }

section_0d00 *granny_file::GetMaterial(uint32 Index)
{
	section_0d00 *Result = 0;
	if (Index < GetMaterialCount()) {
		Result = &Materials[Index];
	}
	return Result;
}

uint32 granny_file::GetTrianglesCount() { return Triangles.GetCount(); }

triangle_groups *granny_file::GetTriangles(uint32 Index)
{
	triangle_groups *Result = 0;
	if (Index < GetTrianglesCount()) {
		Result = &Triangles[Index];
	}
	return Result;
}

uint32 granny_file::GetPart1200Count() { return Parts1200.GetCount(); }

section_1200 *granny_file::GetPart1200(uint32 Index)
{
	section_1200 *Result = 0;
	if (Index < GetPart1200Count()) {
		Result = &Parts1200[Index];
	}
	return Result;
}

void granny_file::ReadSection(section const &Source, uint32 Wanted)
{
	switch (Source.GetType()) {
		case 0xCA5E0200: {
			Strings.Read(*(string_table_data const *)Source.GetData());
			break;
		}
		case 0xCA5E0304: {
			ReadList(Source, Textures, 1, (Wanted & 0x40) != 0);
			break;
		}
		case 0xCA5E0507: {
			ReadList(Source, Bones, 1, (Wanted & 0x20) != 0);
			break;
		}
		case 0xCA5E0602: {
			ReadList(Source, Shapes, 1, (Wanted & 0x10) != 0);
			break;
		}
		case 0xCA5E0A01: {
			ReadList(Source, Parts0a01, 1, (Wanted & 0x4) != 0);
			break;
		}
		case 0xCA5E0B01: {
			ReadList(Source, Parts0b01, 1, (Wanted & 0x8) != 0);
			break;
		}
		case 0xCA5E0D01: {
			ReadList(Source, Materials, 1, (Wanted & 0x80) != 0);
			break;
		}
		case 0xCA5E0C01: {
			ReadList(Source, Skeletons, 1, (Wanted & 0x100) != 0);
			break;
		}
		case 0xCA5E0E01: {
			ReadList(Source, Triangles, 1, (Wanted & 0x200) != 0);
			break;
		}
		case 0xCA5E1205: {
			ReadList(Source, Parts1200, 1, (Wanted & 0x400) != 0);
			break;
		}
		case 0xCA5E0F03: {
			ReadList(Source, Objects, 1, (Wanted & 0x2) != 0);
			break;
		}
	}
}

void granny_file::Read(section_file &File, uint32 Wanted)
{
	Clear();
	for (uint32 Index = 0; Index < File.GetEntryCount(); ++Index) {
		if (File.GetEntry(Index)->Type == 0xCA5E0103) {
			File.Load(Index);
			for (section Part(&File, &Strings, true); Part.IsValid(); ++Part) {
				ReadSection(Part, Wanted);
			}
		} else if (File.GetEntry(Index)->Type == 0xCA5E0102) {
			File.Load(Index);
			section Part(&File, &OriginStrings, true);
			Origin.Read(Part);
		}
	}
}

granny_file::granny_file() { Clear(); }

granny_file::~granny_file() {}

void granny_file::Clear()
{
	Objects.Allocate(0);
	Parts0a01.Allocate(0);
	Parts0b01.Allocate(0);
	Textures.Allocate(0);
	Bones.Allocate(0);
	Shapes.Allocate(0);
	Skeletons.Allocate(0);
	Materials.Allocate(0);
	Triangles.Allocate(0);
	Parts1200.Allocate(0);
}
