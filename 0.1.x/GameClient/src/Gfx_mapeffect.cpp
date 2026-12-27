#include <vcl.h>
#pragma hdrstop

#include "Gfx_mapeffect.h"
#include "Gfx_effect.h"
#include "Gfx_mapobject.h"

#pragma package(smart_init)

EffectWrapper::EffectWrapper()
{
}

EffectWrapper::EffectWrapper(int requested_id)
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

EffectWrapper::~EffectWrapper()
{
}

void EffectWrapper::CreateResource()
{
    if (!has_resource)
    {
        resource = new EffectResource();
        has_resource = true;
    }
}

DEFINE_FREE_RESOURCE(EffectWrapper)
