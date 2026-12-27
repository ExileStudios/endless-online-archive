#include <vcl.h>
#pragma hdrstop

#include "Gfx_mapitem.h"
#include "Gfx_item.h"
#include "Gfx_mapobject.h"

#pragma package(smart_init)

ItemWrapper::ItemWrapper()
{
}

ItemWrapper::ItemWrapper(int requested_id)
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

ItemWrapper::~ItemWrapper()
{
}

void ItemWrapper::CreateResource()
{
    if (!has_resource)
    {
        resource = new ItemResource();
        has_resource = true;
    }
}

DEFINE_FREE_RESOURCE(ItemWrapper)
