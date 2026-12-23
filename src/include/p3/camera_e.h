#ifndef P3_CAMERA_E_H
#define P3_CAMERA_E_H
#include "p3_entity.h"

class camera_e : public object_e {  // layout: member code; field names from the evalue records, otherwise inferred
public:
    object_e *target;  // 0xa14
    P3_API virtual void attach(object_e *);  // vslot 94
    P3_API virtual void detach();  // vslot 95
    P3_API camera_e();
    P3_API virtual ~camera_e();
    P3_API virtual const char *get_classname();
    P3_API virtual const char *get_default_name() { return "camera"; }
    P3_API virtual void update_local_transforms();
};

#endif
