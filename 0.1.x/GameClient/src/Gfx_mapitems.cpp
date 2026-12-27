#include <vcl.h>
#pragma hdrstop

#include "Gfx_mapitems.h"
#include "Tmainform.h"
#include "Gfx_bank.h"
#include "Gfx_item.h"
#include "Gfx_subitem.h"

#pragma package(smart_init)

ItemGraphics::ItemGraphics(char preload)
{
    last_index = -1;
    sub_item_last_index = -1;
    pending_count = 0;
    sub_item_pending_count = 0;
    sub_items_drained = false;
    library_open = false;
    keep_library_open = preload;
    if (keep_library_open)
    {
        library = LoadLibraryA(MainForm->strings->GetGfxPath(GfxLibrary_MapItems).c_str());
        library_open = true;
    }
}

ItemGraphics::~ItemGraphics()
{
    if (library_open || keep_library_open)
        FreeLibrary(library);
}

// On a map change: frees the item library while map item loads are pending and zeroes their count.
// The library is opened again when it is kept open or item pictures for the windows are still pending.
void ItemGraphics::ReopenLibrary()
{
    if (pending_count > 0 || sub_item_pending_count > 0 || keep_library_open)
    {
        FreeLibrary(library);
        if (!keep_library_open)
        {
            pending_count = 0;
            sub_item_pending_count = 0;
        }
    }
    if (keep_library_open)
        library = LoadLibraryA(MainForm->strings->GetGfxPath(GfxLibrary_MapItems).c_str());
}

// Counts, per loaded map item picture, the frames in a row in which GetGraphic did not fetch it.
void ItemGraphics::AgeGraphics()
{
    for (vector<ItemWrapper>::iterator it = items.begin(); it != items.end(); it++)
    {
        if (!it->fetched && it->is_loaded)
            it->unfetched_frames++;
        else
            it->unfetched_frames = 0;
        it->fetched = false;
    }
}

// Counts, per loaded window item picture, the frames in a row in which GetSubItemGraphic did not fetch it.
void ItemGraphics::AgeSubItemGraphics()
{
    for (vector<SubItemWrapper>::iterator it = sub_items.begin(); it != sub_items.end(); it++)
    {
        if (!it->fetched && it->is_loaded)
            it->unfetched_frames++;
        else
            it->unfetched_frames = 0;
        it->fetched = false;
    }
}

// Loads the item and inventory pictures waiting to load, each into its own surface, from the item library.
void ItemGraphics::LoadPendingGraphics()
{
    vector<ItemWrapper>::iterator it;
    vector<SubItemWrapper>::iterator sub_item;
    if (sub_items_drained)
    {
        if (library_open && !keep_library_open)
        {
            FreeLibrary(library);
            library_open = false;
        }
        sub_items_drained = false;
        MainForm->redraw_needed = true;
    }
    if (pending_count > 0)
    {
        if (!library_open && !keep_library_open)
        {
            library = LoadLibraryA(MainForm->strings->GetGfxPath(GfxLibrary_MapItems).c_str());
            library_open = true;
        }
        it = items.begin();
        while (it != items.end())
        {
            if (!it->is_loaded)
            {
                if (it->fail_count > 1)
                {
                    if (it->fail_count == 2)
                    {
                        it->fail_count = 250;
                        it->FreeResource();
                        pending_count--;
                        if (!pending_count && !sub_item_pending_count)
                            sub_items_drained = true;
                    }
                }
                else
                {
                    int open_library = (int)library;
                    it->CreateResource();
                    // Each item owns two resource ids in a row: the map picture, then the window picture.
                    GraphicSize size = it->resource->LoadSurface(open_library, 2 * it->graphic_id + 101);
                    it->width = size.width;
                    it->height = size.height;
                    if (size.width == -1)
                    {
                        it->fail_count++;
                        break;
                    }
                    it->is_loaded = true;
                    it->unfetched_frames = 0;
                    it->fail_count = 0;
                    pending_count--;
                    if (!pending_count && !sub_item_pending_count)
                        sub_items_drained = true;
                    break;
                }
            }
            it++;
        }
    }
    if (sub_item_pending_count > 0)
    {
        if (!library_open && !keep_library_open)
        {
            library = LoadLibraryA(MainForm->strings->GetGfxPath(GfxLibrary_MapItems).c_str());
            library_open = true;
        }
        sub_item = sub_items.begin();
        while (sub_item != sub_items.end())
        {
            if (!sub_item->is_loaded)
            {
                if (sub_item->fail_count > 1)
                {
                    if (sub_item->fail_count == 2)
                    {
                        sub_item->fail_count = 250;
                        sub_item->FreeResource();
                        sub_item_pending_count--;
                        if (!pending_count && !sub_item_pending_count)
                            sub_items_drained = true;
                    }
                }
                else
                {
                    int sub_open_library = (int)library;
                    sub_item->CreateResource();
                    GraphicSize sub_item_size =
                        sub_item->resource->LoadSurface(sub_open_library, 2 * sub_item->graphic_id + 102);
                    sub_item->width = sub_item_size.width;
                    sub_item->height = sub_item_size.height;
                    if (sub_item_size.width == -1)
                    {
                        sub_item->fail_count++;
                        break;
                    }
                    sub_item->is_loaded = true;
                    sub_item->unfetched_frames = 0;
                    sub_item->fail_count = 0;
                    sub_item_pending_count--;
                    if (!pending_count && !sub_item_pending_count)
                        sub_items_drained = true;
                    break;
                }
            }
            sub_item++;
        }
    }
}

// Frees every item picture that has gone unfetched for its purge age; window pictures are kept a little longer.
void ItemGraphics::PurgeUnusedGraphics()
{
    char purged;
    bool result;
    // An erase ends the walk, so it starts over after each item picture it frees.
    do
    {
        purged = false;
        vector<ItemWrapper>::iterator it;
        for (it = items.begin(); it != items.end(); it++)
        {
            if (it->unfetched_frames >= 100)
            {
                it->FreeResource();
                items.erase(it);
                purged = true;
                break;
            }
        }
    } while (purged);
    do
    {
        result = false;
        for (vector<SubItemWrapper>::iterator sub_item = sub_items.begin(); sub_item != sub_items.end(); sub_item++)
        {
            if (sub_item->unfetched_frames >= 80)
            {
                sub_item->FreeResource();
                sub_items.erase(sub_item);
                result = true;
                break;
            }
        }
    } while (result);
}

// Frees every map item picture and empties that list.
void ItemGraphics::ReleaseGraphics()
{
    for (vector<ItemWrapper>::iterator it = items.begin(); it != items.end(); it++)
        it->FreeResource();
    if (GetGraphicCount() >= 1)
    {
        items.clear();
        last_index = -1;
        if (pending_count > 0)
        {
            pending_count = 0;
            if (!pending_count && !sub_item_pending_count)
                sub_items_drained = true;
        }
    }
}

// Frees every window item picture and empties that list.
void ItemGraphics::ReleaseSubItemGraphics()
{
    for (vector<SubItemWrapper>::iterator it = sub_items.begin(); it != sub_items.end(); it++)
        it->FreeResource();
    if (GetSubItemGraphicCount() >= 1)
    {
        sub_items.clear();
        sub_item_last_index = -1;
        if (sub_item_pending_count > 0)
        {
            sub_item_pending_count = 0;
            if (!pending_count && !sub_item_pending_count)
                sub_items_drained = true;
        }
    }
}

// Whether a map item picture is loaded; the first request for it puts it in the queue.
bool ItemGraphics::RequestGraphic(int graphic_id)
{
    vector<ItemWrapper>::iterator it;
    bool is_loaded = false;
    char not_queued = true;
    for (it = items.begin(); it != items.end(); it++)
    {
        if (graphic_id == it->graphic_id)
        {
            not_queued = false;
            if (it->is_loaded)
                is_loaded = true;
        }
    }
    // No map item picture is queued while the game runs fullscreen in the background.
    if (not_queued && (Application->Active || !MainForm->config->GetFullscreen()))
        QueueGraphic(graphic_id);
    return is_loaded;
}

// Whether a window item picture is loaded; the first request for it puts it in the queue.
bool ItemGraphics::RequestSubItemGraphic(int graphic_id)
{
    vector<SubItemWrapper>::iterator it;
    bool is_loaded = false;
    char not_queued = true;
    for (it = sub_items.begin(); it != sub_items.end(); it++)
    {
        if (graphic_id == it->graphic_id)
        {
            not_queued = false;
            if (it->is_loaded)
                is_loaded = true;
        }
    }
    if (not_queued && (Application->Active || !MainForm->config->GetFullscreen()))
        QueueSubItemGraphic(graphic_id);
    return is_loaded;
}

// The loaded map item picture, marked as drawn so AgeGraphics does not count it.
ItemWrapper ItemGraphics::GetGraphic(int graphic_id)
{
    vector<ItemWrapper>::iterator i;
    for (i = items.begin(); i != items.end(); i++)
    {
        if (graphic_id == i->graphic_id && i->is_loaded)
        {
            i->fetched = true;
            break;
        }
    }
    return *i;
}

// The loaded window item picture, marked as drawn so AgeSubItemGraphics does not count it.
SubItemWrapper ItemGraphics::GetSubItemGraphic(int graphic_id)
{
    vector<SubItemWrapper>::iterator i;
    for (i = sub_items.begin(); i != sub_items.end(); i++)
    {
        if (graphic_id == i->graphic_id && i->is_loaded)
        {
            i->fetched = true;
            break;
        }
    }
    return *i;
}

void ItemGraphics::QueueGraphic(int graphic_id)
{
    ItemWrapper wrapper(graphic_id);
    items.insert(items.end(), wrapper);
    pending_count++;
}

void ItemGraphics::QueueSubItemGraphic(int graphic_id)
{
    SubItemWrapper wrapper(graphic_id);
    sub_items.insert(sub_items.end(), wrapper);
    sub_item_pending_count++;
}

unsigned int ItemGraphics::GetGraphicCount()
{
    return items.size();
}

unsigned int ItemGraphics::GetSubItemGraphicCount()
{
    return sub_items.size();
}

// The size of a listed map item picture, as its load reported it.
GraphicSize ItemGraphics::GetGraphicSize(int graphic_id)
{
    GraphicSize size;
    for (vector<ItemWrapper>::iterator it = items.begin(); it != items.end(); it++)
    {
        if (graphic_id == it->graphic_id)
        {
            size.width = it->width;
            size.height = it->height;
            break;
        }
    }
    return size;
}
