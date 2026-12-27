#include <vcl.h>
#pragma hdrstop

#include "Classvalues.h"
#include "Packetcontrols.h"
#include <io.h>
#include <stdio.h>
#include "Pubfileheader.h"

#pragma package(smart_init)

ClassValues::ClassValues(String folder, char keep)
{
    file_prefix = folder + "dat";
    file_parts = new TStringList();
    keep_file_parts = keep;
    is_loaded = false;
    has_bad_record = false;
    file_missing = false;
    checksum_high = 0;
    checksum_high = 0;
    record_count = 0;
}

ClassValues::~ClassValues()
{
}

// Reads the checksum and record count from the head of the first class file; a missing file is marked.
void ClassValues::ReadHeader()
{
    int file_handle;
    char *header_bytes;
    int file_size;
    String header_path = file_prefix + "001.ecf";
    try
    {
        file_handle = FileOpen(header_path.c_str(), fmOpenRead);
        file_size = FileSeek(file_handle, 0, 2);
        if (file_size < 0)
        {
            file_missing = true;
            return;
        }
        FileSeek(file_handle, 0, 0);
        header_bytes = new char[11];
        FileRead(file_handle, header_bytes, 10);
        FileClose(file_handle);
        file_text = header_bytes;
        file_text.SetLength(file_size);
        delete[] header_bytes;
        if (file_text.Length() < 10)
            return;
        // "ECF".
        if (file_text[1] != 'E' || file_text[2] != 'C' || file_text[3] != 'F')
            return;
        read_position = 4;
        checksum_high = DecodeNumber(2);
        checksum_low = DecodeNumber(2);
        record_count = DecodeNumber(2);
    }
    catch (...)
    {
        checksum_high = 0;
        checksum_low = 0;
        record_count = 0;
    }
}

// Writes one part of the class file as the server sent it.
void ClassValues::SaveFilePart(int part_number, String data)
{
    String part_path = file_prefix;
    if (part_number < 10)
        part_path = part_path + "00" + IntToStr(part_number) + ".ecf";
    else
        part_path = part_path + "0" + IntToStr(part_number) + ".ecf";
    basic_ofstream<char, char_traits<char> > file;
    file.open(part_path.c_str(), std::ios::binary);
    file << data.c_str();
    file.close();
}

// Loads the class records from the numbered .ecf files, checking each file's mark and reading up to 900 records from
// each, until the count the headers give is read.
void ClassValues::Load()
{
    int file_handle;
    int file_size;
    short part_number;
    char *buffer;
    if (!is_loaded)
    {
        Clear();
        ClearHeaders();
        ClearKeptFiles();
        part_number = 0;
        records_read = 0;
        records_expected = 0;
        do
        {
            part_number++;
            if (part_number < 10)
                file_name = "00" + IntToStr(part_number) + ".ecf";
            else
                file_name = "0" + IntToStr(part_number) + ".ecf";
            file_path = file_prefix + file_name;
            try
            {
                file_handle = FileOpen(file_path.c_str(), fmOpenRead);
                file_size = FileSeek(file_handle, 0, 2);
                if (file_size < 0)
                {
                    file_missing = true;
                    return;
                }
                FileSeek(file_handle, 0, 0);
                buffer = new char[file_size + 1];
                FileRead(file_handle, buffer, file_size);
                FileClose(file_handle);
                file_text = buffer;
                file_text.SetLength(file_size);
                delete[] buffer;
                if (file_text.Length() < 14)
                    return;
                if (file_text[1] != 'E' || file_text[2] != 'C' || file_text[3] != 'F')
                    return;
                if (keep_file_parts)
                    file_parts->Add(file_text);
                read_position = 4;
                PubfileHeader *header = new PubfileHeader(file_name);
                header->file_length = file_text.Length();
                header->checksum_high = DecodeNumber(2);
                header->checksum_low = DecodeNumber(2);
                header->record_count = DecodeNumber(2);
                header->version = ReadByte();
                headers.insert(headers.end(), header);
                if (!records_read)
                    records_expected = header->record_count;
                for (int part_record = 0; records_read < records_expected && part_record < 900; part_record++)
                {
                    unsigned char name_length = ReadByte();
                    if (name_length > 50)
                    {
                        has_bad_record = true;
                        header->load_state = 3;
                    }
                    String name = file_text.SubString(read_position, name_length);
                    ClassValue *record = new ClassValue(Count() + 1);
                    record->name = name;
                    read_position += name_length;
                    record->parent_class_id = ReadByte();
                    record->stat_group = ReadByte();
                    record->strength = DecodeNumber(2);
                    record->intelligence = DecodeNumber(2);
                    record->wisdom = DecodeNumber(2);
                    record->agility = DecodeNumber(2);
                    record->constitution = DecodeNumber(2);
                    record->charisma = DecodeNumber(2);
                    records.insert(records.end(), record);
                    header->records_read++;
                    records_read++;
                    if (read_position - 1 == file_text.Length())
                    {
                        if (header->load_state != 3)
                            header->load_state = 0;
                        break;
                    }
                }
            }
            catch (...)
            {
                is_loaded = false;
                return;
            }
        } while (records_read < records_expected);
        is_loaded = true;
    }
}

// Deletes the class part files from 001 up to the first one missing, 100 at most.
void ClassValues::DeleteFiles()
{
    char file_found = true;
    String part_path;
    try
    {
        for (int i = 1; i <= 100 && file_found; i++)
        {
            part_path = file_prefix;
            if (i < 10)
                part_path = part_path + "00" + IntToStr(i) + ".ecf";
            else
                part_path = part_path + "0" + IntToStr(i) + ".ecf";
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

// Reads the class file again from the folder given: the prefix of its file names, then a fresh load.
void ClassValues::LoadFrom(String folder)
{
    file_prefix = folder + "dat";
    Clear();
    is_loaded = false;
    has_bad_record = false;
    file_missing = false;
    Load();
}

// Deletes every class record.
void ClassValues::Clear()
{
    for (vector<ClassValue *>::iterator record = records.begin(); record != records.end(); record++)
        delete *record;
    records.clear();
}

// The class record at the index, kept within the list.
ClassValue *ClassValues::GetRecord(int index)
{
    if (index < 0)
        index = 0;
    if (records.size() <= index)
        index = records.size() - 1;
    return records[index];
}

// True when the class is the ancestor or comes from it through its parent classes; any class for ancestor 0.
bool ClassValues::IsDescendantOf(int class_id, int ancestor_id)
{
    if (!ancestor_id)
        return true;
    for (; class_id > 0; class_id = records[class_id - 1]->parent_class_id)
    {
        if (class_id == ancestor_id)
            return true;
    }
    return false;
}

int ClassValues::Count()
{
    return records.size();
}

// Deletes the part headers.
void ClassValues::ClearHeaders()
{
    for (int i = 0; i < headers.size(); i++)
        delete headers[i];
    headers.clear();
}

void ClassValues::ClearKeptFiles()
{
    file_parts->Clear();
}

// Reads one byte at the read position, stored plus one; a value past 252 reads as 0.
char ClassValues::ReadByte()
{
    unsigned char value;
    try
    {
        value = file_text[read_position];
        value--;
    }
    catch (...)
    {
        value = 0;
    }
    read_position++;
    if (value > 252)
        value = 0;
    return value;
}

// Reads a number of length bytes at the read position, each a base-253 digit plus one; a 254 ends it early.
int ClassValues::DecodeNumber(unsigned char byte_count)
{
    int digit;
    int value = 0;
    try
    {
        for (int i = 0; i < byte_count; i++)
        {
            unsigned char raw_byte = file_text[read_position + i];
            if (raw_byte == 254)
                break;
            digit = raw_byte;
            digit--;
            if (!i)
                value += digit;
            if (i == 1)
                value += 253 * digit;
            if (i == 2)
                value += 64009 * digit;
            if (i == 3)
                value += digit * 0xF71AE5;
        }
    }
    catch (...)
    {
        value = 0;
    }
    read_position += byte_count;
    return value;
}
