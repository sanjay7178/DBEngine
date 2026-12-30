#pragma once

#include "Storage/Disk/disk_manager.h"
#include <unordered_map>
#include <vector>
class BufferPoolManager
{
#define BUFFER_SIZE 100

private:
    // parameter of dm
    DiskManager* disk_manager;
    // frames arr
    char* frames[BUFFER_SIZE];
    // page_table : page->frame_offset
    std::unordered_map<int, size_t> pages_table;
    // is dirty
    bool is_dirty[BUFFER_SIZE];
    // track the free fram id's
    std::vector<int> free_frame_ids;
    // map frame_id -> page_id
    int page_ids[BUFFER_SIZE];
    // pin counter arr
    int pin_counter[BUFFER_SIZE];

public:
    BufferPoolManager(DiskManager* dm);

    char* fetchPage(int page_id);
};
