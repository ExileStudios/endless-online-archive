#include <vcl.h>
#pragma hdrstop

#include "Gfx_mapwall.h"
#include "Gfx_wall.h"
#include "Gfx_mapobject.h"

#pragma package(smart_init)

WallWrapper::WallWrapper()
{
}

WallWrapper::WallWrapper(int requested_id)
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

WallWrapper::~WallWrapper()
{
}

void WallWrapper::CreateResource()
{
    if (!has_resource)
    {
        resource = new WallResource();
        has_resource = true;
    }
}

DEFINE_FREE_RESOURCE(WallWrapper)
