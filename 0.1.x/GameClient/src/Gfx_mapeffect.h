#ifndef Gfx_mapeffectH
#define Gfx_mapeffectH

struct EffectResource;

// One effect graphic: its surface resource, size, load state and the ticks it has gone undrawn.
struct EffectWrapper
{
    EffectResource *resource;
    unsigned short graphic_id;
    unsigned short width;
    unsigned short height;
    char is_loaded;
    char has_resource;
    unsigned char fail_count;
    char fetched;
    unsigned short unfetched_frames;

    EffectWrapper();
    EffectWrapper(int requested_id);
    ~EffectWrapper();
    void CreateResource();
    void FreeResource();
};

#endif
