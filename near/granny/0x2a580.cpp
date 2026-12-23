// granny 0x2a580 (src/granny/mesh.cpp, in front of the second DeformNormals): 776 bytes, 20 differ, about 90 compiles; only the operand order of ten products in the expanded Inverse(). Spelling, order of the rows and E[] instead of operator[] change nothing.
#include "granny/mesh_binding.h"
#include "granny/text.h"

void mesh::Transform(vector3 const &Offset, matrix3 const &Matrix)
{
	matrix3 InverseMatrix = Inverse(Matrix);
	matrix3 NormalMatrix = Transpose(InverseMatrix);
	for (mesh_bone *Bone = Bones.Begin(); Bone != Bones.End(); ++Bone) {
		Bone->FromRest.ChangeBasis(Matrix, InverseMatrix);
	}
	for (uint32 Index = 0; Index < Points.GetCount(); ++Index) {
		vector3 &Point = Points[Index];
		vector3 &Normal = Normals[Index];
		Point = Multiply(Matrix, Point) + Offset;
		Normal = Multiply(NormalMatrix, Normal);
	}
	if (Determinant(Matrix) < 0.0f) {
		for (uint32 List = 0; List < Triangles.GetCount(); ++List) {
			array<uint16> &Corners = Triangles[List];
			for (uint32 Index = 0; Index < Corners.GetCount(); Index += 3) {
				uint16 First = Corners[Index];
				Corners[Index] = Corners[Index + 1];
				Corners[Index + 1] = First;
			}
		}
	}
}
