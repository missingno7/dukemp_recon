// granny.dll 0x20080-0x20390. File and function names are ours.
#include "granny/skeleton.h"

skeleton_mesh::skeleton_mesh(reference<mesh> const &NewMesh) : Mesh(NewMesh) {}

skeleton_mesh::~skeleton_mesh() {}
