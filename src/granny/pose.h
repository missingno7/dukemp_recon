// Position, rotation and scale of every bone, counted references; used by cas::pose_affector and the session. All names are ours.
#ifndef GRANNY_POSE_H
#define GRANNY_POSE_H
#include "granny/array.h"
#include "granny/granny_string.h"
#include "granny/vector_types.h"

struct transform {                                               // 0x40 bytes
	vector3 Position;                                            // 0x00
	quaternion Rotation;                                         // 0x0c
	matrix3 Scale;                                               // 0x1c

	transform() : Position(Zero), Rotation(0.0f, 0.0f, 0.0f, 1.0f), Scale(Identity) {}
};

class pose {                                                     // 0x18 bytes
public:
	bool Get4() const;                                           // 0x2ecc0
	bool Find(string const &Name, uint32 &Index) const;          // 0x2ecd0
	string const &GetName(uint32 Index) const;                   // 0x2ed20
	transform &GetTransform(uint32 Index);                       // 0x2ed30
	void Set4(bool NewValue);                                    // 0x2ed40
	void SetName(uint32 Index, string const &Name);              // 0x2ed50
	void SetPosition(uint32 Index, vector3 const &Position);     // 0x2ed70
	void SetRotation(uint32 Index, quaternion const &Rotation);  // 0x2eda0
	void SetScale(uint32 Index, matrix3 const &Scale);           // 0x2edd0
	void AddReference();                                         // 0x2edf0
	void Release();                                              // 0x2ee00
	pose(uint32 Count);                                          // 0x2ee20
	~pose();                                                     // 0x2efe0
	uint32 GetCount() const;                                     // 0x25b50

private:
	uint32 References;                                           // 0x00
	bool field_4;                                                // 0x04, starts as true
	array<string> Names;                                         // 0x08
	array<transform> Transforms;                                 // 0x10
};

#endif
