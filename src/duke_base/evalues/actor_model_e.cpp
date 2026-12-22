// Property records of actor_model_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class actor_model_e : public object_e { public: static evalue_def_t evd_model_path, evd_skin_path, evd_skin_part, evd_model_scale, evd_att_bone_prnt, evd_att_bone_chld, evd_att_model, evd_att_skin, evd_attach, evd_skins; };

static vec3_t def_model_scale(1.0f, 1.0f, 1.0f);

evalue_def_t actor_model_e::evd_model_path = { object_e::last_evalue_def(), "model_path", 0, "", ET_SKMOD, 0x1, 64, -1, 0xa68, -1, -1, 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_skin_path = { &actor_model_e::evd_model_path, "skin_path", 0, "", ET_SKIN, 0x3, 64, 1, 0xab4, -1, 0xab8, 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_skin_part = { &actor_model_e::evd_skin_path, "skin_part", 0, "", ET_STRING, 0x3, 32, 1, 0xabc, -1, 0xac0, 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_model_scale = { &actor_model_e::evd_skin_part, "model_scale", 0, &def_model_scale, ET_POINT, 0x1, sizeof(vec3_t), -1, 0xaa8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t actor_model_e::evd_att_bone_prnt = { &actor_model_e::evd_model_scale, "att_bone_prnt", 0, "", ET_STRING, 0x3, 32, 1, 0xac4, -1, 0xac8, 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_att_bone_chld = { &actor_model_e::evd_att_bone_prnt, "att_bone_chld", 0, "", ET_STRING, 0x3, 32, 1, 0xacc, -1, 0xad0, 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_att_model = { &actor_model_e::evd_att_bone_chld, "att_model", 0, "", ET_SKMOD, 0x3, 64, 1, 0xad4, -1, 0xad8, 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_att_skin = { &actor_model_e::evd_att_model, "att_skin", 0, "", ET_SKIN, 0x3, 64, 1, 0xadc, -1, 0xae0, 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_attach = { &actor_model_e::evd_att_skin, "attach", 0, 0, ET_STRUCT, 0x1, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"att_bone_prnt att_bone_chld att_model att_skin" };
evalue_def_t actor_model_e::evd_skins = { &actor_model_e::evd_attach, "skins", 0, 0, ET_STRUCT, 0x1, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"skin_path skin_part" };
