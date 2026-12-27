#include <vcl.h>
#pragma hdrstop

#include "Gfx_mapobject.h"
#include "Gfx_object.h"

#pragma package(smart_init)

ObjectWrapper::ObjectWrapper(int requested_id)
{
    graphic_id = requested_id;
    width = 0;
    height = 0;
    is_loaded = false;
    has_resource = false;
    fail_count = 0;
    fetched = false;
    unfetched_frames = 0;
}

ObjectWrapper::~ObjectWrapper()
{
}

void ObjectWrapper::CreateResource()
{
    if (!has_resource)
    {
        resource = new ObjectResource();
        has_resource = true;
    }
}

DEFINE_FREE_RESOURCE(ObjectWrapper)
