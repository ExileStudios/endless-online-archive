#include <vcl.h>
#pragma hdrstop

#include "Gfx_mapmask.h"
#include "Gfx_mask.h"
#include "Gfx_mapobject.h"

#pragma package(smart_init)

MaskWrapper::MaskWrapper()
{
}

MaskWrapper::MaskWrapper(int requested_id)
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

MaskWrapper::~MaskWrapper()
{
}

void MaskWrapper::CreateResource()
{
    if (!has_resource)
    {
        resource = new MaskResource();
        has_resource = true;
    }
}

DEFINE_FREE_RESOURCE(MaskWrapper)
