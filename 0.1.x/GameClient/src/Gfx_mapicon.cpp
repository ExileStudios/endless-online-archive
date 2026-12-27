#include <vcl.h>
#pragma hdrstop

#include "Gfx_mapicon.h"
#include "Gfx_icon.h"

#pragma package(smart_init)

IconWrapper::IconWrapper()
{
}

IconWrapper::IconWrapper(int requested_id)
{
    graphic_id = requested_id;
    is_loaded = false;
    has_resource = false;
    fail_count = 0;
    fetched = false;
    unfetched_frames = 0;
}

IconWrapper::~IconWrapper()
{
}

void IconWrapper::CreateResource()
{
    if (!has_resource)
    {
        resource = new IconResource();
        has_resource = true;
    }
}

void IconWrapper::FreeResource()
{
    if (is_loaded)
    {
        delete resource;
        has_resource = false;
    }
}
