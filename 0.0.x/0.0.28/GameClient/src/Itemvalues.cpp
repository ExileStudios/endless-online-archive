#include <vcl.h>
#pragma hdrstop

#include "Itemvalues.h"
#include "Classvalues.h"
#include "Packetcontrols.h"
#include "Packetproces.h"
#include <fstream.h>
#include <io.h>
#include <stdio.h>
#include <TDx_Input_Library_Install.H>
#include <TDx_Sound_Library_Install.H>
#include <list.h>
#include <stack.h>
#include <queue.h>
#include <DBTables.hpp>
#pragma package(smart_init)

ItemValues::ItemValues()
{
    file_prefix = "./pub/dat";
    unused_value = -1;
    is_downloading = false;
    is_loaded = false;
    checksum_high = 0;
    checksum_high = 0;
    record_count = 0;
}

ItemValues::~ItemValues()
{
}

// Reads the checksum and item count from the header of the first item file.
// With more than 900 items the last part file is read too; the values are kept only when its header matches.
void ItemValues::ReadHeader()
{
    String file_text;
    int first_checksum_high;
    int first_checksum_low;
    int file_handle;
    DWORD file_size;
    char *buffer;
    int total_records;
    String file_name = file_prefix + "001.eif";
    try
    {
        file_handle = FileOpen(file_name.c_str(), fmOpenRead);
        file_size = FileSeek(file_handle, 0, 2);
        FileSeek(file_handle, 0, 0);
        buffer = new char[file_size + 1];
        FileRead(file_handle, buffer, file_size);
        FileClose(file_handle);
        file_text = buffer;
        file_text.SetLength(file_size);
        delete[] buffer;
        // "EIF".
        if (file_text[1] != 'E' || file_text[2] != 'I' || file_text[3] != 'F')
            return;
        first_checksum_high = DecodeNumber(file_text.SubString(4, 2));
        first_checksum_low = DecodeNumber(file_text.SubString(6, 2));
        total_records = DecodeNumber(file_text.SubString(8, 2));
    }
    catch (...)
    {
        first_checksum_high = 0;
        first_checksum_low = 0;
        total_records = 0;
    }
    if (total_records > 900)
    {
        file_text = "";
        file_name = file_prefix;
        int last_file_number = total_records / PUB_RECORDS_PER_FILE + 1;
        if (last_file_number < 10)
            file_name = file_name + "00" + IntToStr(last_file_number) + ".eif";
        else
            file_name = file_name + "0" + IntToStr(last_file_number) + ".eif";
        try
        {
            file_handle = FileOpen(file_name.c_str(), fmOpenRead);
            file_size = FileSeek(file_handle, 0, 2);
            FileSeek(file_handle, 0, 0);
            buffer = new char[file_size + 1];
            FileRead(file_handle, buffer, file_size);
            FileClose(file_handle);
            file_text = buffer;
            file_text.SetLength(file_size);
            delete[] buffer;
            if (file_text[1] != 'E' || file_text[2] != 'I' || file_text[3] != 'F')
            {
                checksum_high = 0;
                checksum_low = 0;
                record_count = 0;
            }
            else
            {
                int last_checksum_high = DecodeNumber(file_text.SubString(4, 2));
                int last_checksum_low = DecodeNumber(file_text.SubString(6, 2));
                int last_total_records = DecodeNumber(file_text.SubString(8, 2));
                if (last_checksum_high == first_checksum_high && last_checksum_low == first_checksum_low &&
                    last_total_records == total_records)
                {
                    checksum_high = first_checksum_high;
                    checksum_low = first_checksum_low;
                    record_count = total_records;
                }
            }
        }
        catch (...)
        {
            checksum_high = 0;
            checksum_low = 0;
            record_count = 0;
        }
    }
    else
    {
        checksum_high = first_checksum_high;
        checksum_low = first_checksum_low;
        record_count = total_records;
    }
}

// Writes one part of the item file as the server sent it.
void ItemValues::SaveFilePart(int part_number, String data)
{
    String part_path = file_prefix;
    if (part_number < 10)
        part_path = part_path + "00" + IntToStr(part_number) + ".eif";
    else
        part_path = part_path + "0" + IntToStr(part_number) + ".eif";
    std::ofstream file;
    file.open(part_path.c_str(), std::ios::binary);
    file << data.c_str();
    file.close();
}

// Reads every item part file into the list, once until the files change.
void ItemValues::Load()
{
    if (!is_loaded)
    {
        Clear();
        int file_number = 1;
        int loaded_count = 0;
        int record_total = 1;
        int file_handle;
        do
        {
            String file_name;
            String file_text;
            file_name.Insert(file_prefix, 0);
            if (file_number < 10)
                file_name = file_name + "00" + IntToStr(file_number) + ".eif";
            else
                file_name = file_name + "0" + IntToStr(file_number) + ".eif";
            try
            {
                DWORD file_size;
                char *buffer;
                file_handle = FileOpen(file_name.c_str(), fmOpenRead);
                file_size = FileSeek(file_handle, 0, 2);
                FileSeek(file_handle, 0, 0);
                buffer = new char[file_size + 1];
                FileRead(file_handle, buffer, file_size);
                FileClose(file_handle);
                file_text = buffer;
                file_text.SetLength(file_size);
                delete[] buffer;
                if (file_text[1] != 'E' || file_text[2] != 'I' || file_text[3] != 'F')
                    return;
                if (file_number == 1)
                {
                    int header_checksum_high = DecodeNumber(file_text.SubString(4, 2));
                    int header_checksum_low = DecodeNumber(file_text.SubString(6, 2));
                    int header_count = DecodeNumber(file_text.SubString(8, 2));
                    int header_byte_at = DecodeNumber(file_text.SubString(10, 1));
                    record_total = header_count;
                }
                file_text.Delete(1, 10);
                for (int i = 0; loaded_count < record_total && i < 900; i++)
                {
                    // Each item: a length byte, the name, then 58 bytes of numbers.
                    int name_end = DecodeNumber(file_text.SubString(1, 1)) + 1;
                    AddItem(Count() + 1, file_text.SubString(2, name_end - 1),
                        DecodeNumber(file_text.SubString(name_end + 1, 2)),
                        DecodeNumber(file_text.SubString(name_end + 3, 1)),
                        DecodeNumber(file_text.SubString(name_end + 4, 1)),
                        DecodeNumber(file_text.SubString(name_end + 5, 1)),
                        DecodeNumber(file_text.SubString(name_end + 6, 2)),
                        DecodeNumber(file_text.SubString(name_end + 8, 2)),
                        DecodeNumber(file_text.SubString(name_end + 10, 2)),
                        DecodeNumber(file_text.SubString(name_end + 12, 2)),
                        DecodeNumber(file_text.SubString(name_end + 14, 2)),
                        DecodeNumber(file_text.SubString(name_end + 16, 2)),
                        DecodeNumber(file_text.SubString(name_end + 18, 2)),
                        DecodeNumber(file_text.SubString(name_end + 20, 1)),
                        DecodeNumber(file_text.SubString(name_end + 21, 1)),
                        DecodeNumber(file_text.SubString(name_end + 22, 1)),
                        DecodeNumber(file_text.SubString(name_end + 23, 1)),
                        DecodeNumber(file_text.SubString(name_end + 24, 1)),
                        DecodeNumber(file_text.SubString(name_end + 25, 1)),
                        DecodeNumber(file_text.SubString(name_end + 26, 1)),
                        DecodeNumber(file_text.SubString(name_end + 27, 1)),
                        DecodeNumber(file_text.SubString(name_end + 28, 1)),
                        DecodeNumber(file_text.SubString(name_end + 29, 1)),
                        DecodeNumber(file_text.SubString(name_end + 30, 1)),
                        DecodeNumber(file_text.SubString(name_end + 31, 1)),
                        DecodeNumber(file_text.SubString(name_end + 32, 1)),
                        DecodeNumber(file_text.SubString(name_end + 33, 3)),
                        DecodeNumber(file_text.SubString(name_end + 36, 1)),
                        DecodeNumber(file_text.SubString(name_end + 37, 1)),
                        DecodeNumber(file_text.SubString(name_end + 38, 2)),
                        DecodeNumber(file_text.SubString(name_end + 40, 2)),
                        DecodeNumber(file_text.SubString(name_end + 41, 2)),
                        DecodeNumber(file_text.SubString(name_end + 44, 2)),
                        DecodeNumber(file_text.SubString(name_end + 46, 2)),
                        DecodeNumber(file_text.SubString(name_end + 48, 2)),
                        DecodeNumber(file_text.SubString(name_end + 50, 2)),
                        DecodeNumber(file_text.SubString(name_end + 52, 2)),
                        DecodeNumber(file_text.SubString(name_end + 54, 1)),
                        DecodeNumber(file_text.SubString(name_end + 55, 1)),
                        DecodeNumber(file_text.SubString(name_end + 56, 1)),
                        DecodeNumber(file_text.SubString(name_end + 57, 1)),
                        DecodeNumber(file_text.SubString(name_end + 58, 1)));
                    loaded_count++;
                    file_text.Delete(1, name_end + 58);
                }
            }
            catch (...)
            {
                FileClose(file_handle);
                is_loaded = false;
            }
            file_number++;
        } while (loaded_count < record_total);
        is_loaded = true;
    }
}

// Deletes the item part files from 001 up to the first one missing, 100 at most.
void ItemValues::DeleteFiles()
{
    char file_found = true;
    String part_path;
    try
    {
        for (int i = 1; i <= 100 && file_found; i++)
        {
            part_path = file_prefix;
            if (i < 10)
                part_path = part_path + "00" + IntToStr(i) + ".eif";
            else
                part_path = part_path + "0" + IntToStr(i) + ".eif";
            if (!access(part_path.c_str(), 0))
                remove(part_path.c_str());
            else
                file_found = false;
        }
    }
    catch (...)
    {
    }
}

void ItemValues::AddItem(int item_id, String name, short graphic, short type, short subtype, short special, short hp, short tp, short min_damage,
    short max_damage, short accuracy, short evade, short armor, short return_damage, short bonus_str, short bonus_int, short bonus_wis, short bonus_agi, short bonus_con,
    short bonus_cha, short light_resist, short dark_resist, short earth_resist, short air_resist, short water_resist, short fire_resist, int spec_value, short gender, short spec3,
    short required_level, short required_class, short required_str, short required_int, short required_wis, short required_agi, short required_con, short required_cha, short element, short element_power,
    short weight, short area, short size)
{
    ItemValue item_value(item_id);
    item_value.name = name;
    item_value.graphic = graphic;
    item_value.type = type;
    item_value.subtype = subtype;
    item_value.special = special;
    item_value.hp = hp;
    item_value.tp = tp;
    item_value.min_damage = min_damage;
    item_value.max_damage = max_damage;
    item_value.accuracy = accuracy;
    item_value.evade = evade;
    item_value.armor = armor;
    item_value.return_damage = return_damage;
    item_value.bonus_str = bonus_str;
    item_value.bonus_int = bonus_int;
    item_value.bonus_wis = bonus_wis;
    item_value.bonus_agi = bonus_agi;
    item_value.bonus_con = bonus_con;
    item_value.bonus_cha = bonus_cha;
    item_value.light_resist = light_resist;
    item_value.dark_resist = dark_resist;
    item_value.earth_resist = earth_resist;
    item_value.air_resist = air_resist;
    item_value.water_resist = water_resist;
    item_value.fire_resist = fire_resist;
    item_value.spec_value = spec_value;
    item_value.gender = gender;
    item_value.spec3 = spec3;
    item_value.required_level = required_level;
    item_value.required_class = required_class;
    item_value.required_str = required_str;
    item_value.required_int = required_int;
    item_value.required_wis = required_wis;
    item_value.required_agi = required_agi;
    item_value.required_con = required_con;
    item_value.required_cha = required_cha;
    item_value.size = size;
    item_value.area = area;
    item_value.weight = weight;
    item_value.element = element;
    item_value.element_power = element_power;
    records.insert(records.end(), item_value);
}

DEFINE_CLEAR(ItemValues)

// The record of an item id; ids start at 1.
ItemValue ItemValues::GetItem(int item_id)
{
    return records[item_id - 1];
}

// The weight of an item, 0 when the id is not in the list.
int ItemValues::GetWeight(int item_id)
{
    int weight = 0;
    if (item_id > 0 && Count() > (unsigned int)item_id)
    {
        weight = records[item_id - 1].weight;
        if (weight < 0)
            weight = 0;
    }
    return weight;
}

// The gender an item is made for, -1 when the id is not in the list.
int ItemValues::GetGender(int item_id)
{
    int gender = -1;
    if (item_id > 0 && Count() > (unsigned int)item_id)
    {
        gender = records[item_id - 1].gender;
        if (gender < 0)
            gender = 0;
    }
    return gender;
}

int ItemValues::GetGraphic(int item_id)
{
    int graphic = -1;
    if (item_id > 0 && Count() > (unsigned int)item_id)
        graphic = records[item_id - 1].graphic;
    return graphic;
}

int ItemValues::GetSize(int item_id)
{
    int size = -1;
    if (item_id > 0 && Count() > (unsigned int)item_id)
        size = records[item_id - 1].size;
    return size;
}

int ItemValues::GetSpecial(int item_id)
{
    int special = -1;
    if (item_id > 0 && Count() > (unsigned int)item_id)
        special = records[item_id - 1].special;
    return special;
}

int ItemValues::GetType(int item_id)
{
    int type = -1;
    if (item_id > 0 && Count() > (unsigned int)item_id)
        type = records[item_id - 1].type;
    return type;
}

int ItemValues::GetSubType(int item_id)
{
    int subtype = -1;
    if (item_id > 0 && Count() > (unsigned int)item_id)
        subtype = records[item_id - 1].subtype;
    return subtype;
}

int ItemValues::GetClassRequirement(int item_id)
{
    int required_class = -1;
    if (item_id > 0 && Count() > (unsigned int)item_id)
        required_class = records[item_id - 1].required_class;
    return required_class;
}

int ItemValues::GetSpecValue(int item_id)
{
    int spec_value = -1;
    if (item_id > 0 && Count() > (unsigned int)item_id)
        spec_value = records[item_id - 1].spec_value;
    return spec_value;
}

// The name of the key item (type 9) that opens lock key_id, or "" when there is none.
String ItemValues::GetKeyName(int key_id)
{
    String name;
    for (vector<ItemValue>::iterator it = records.begin(); it != records.end(); it++)
    {
        if (it->type == EifItemType_Key && key_id == it->spec_value)
        {
            name = it->name;
            break;
        }
    }
    return name;
}

String ItemValues::GetName(int item_id)
{
    String name;
    for (vector<ItemValue>::iterator it = records.begin(); it != records.end(); it++)
    {
        if (item_id == it->item_id)
        {
            name = it->name;
            break;
        }
    }
    return name;
}

unsigned int ItemValues::Count()
{
    return records.size();
}

DEFINE_DECODE_NUMBER(ItemValues)
