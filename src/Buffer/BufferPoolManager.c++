

#include "Storage/Buffer/BufferPoolManager.h"
#include "Storage/Disk/disk_manager.h"
#include "Storage/Page/Page.h"
#include <cassert>
#include <filesystem>
#include <stdexcept>

BufferPoolManager::BufferPoolManager(DiskManager* dm)
{
    this->disk_manager = dm;
    for (int frame_id{}; frame_id < BUFFER_SIZE; frame_id++)
    {
        // for each frame we need to allocate a new empty frame on the heap
        this->frames[frame_id] = new char[PAGE_SIZE];
        this->is_dirty[frame_id] = false;
        this->free_frame_ids.push_back(frame_id);
        this->page_ids[frame_id] = -1;   // no pages are present at first
        this->pin_counter[frame_id] = 0; // as no one is using the frame
    }
}

char* BufferPoolManager::fetchPage(int page_id)
{

    if (page_id == -1)
    {
        throw std::runtime_error("page_id is -1");
    }
    int frame_id{-1};
    // check pages_table , if found ,, then  return it
    if (pages_table.find(page_id) != pages_table.end())
    {
        int frame_id = pages_table[page_id];
        char* frame = frames[frame_id];
        if (frame != nullptr)
        {
            throw std::runtime_error("this frame is nullptr");
        }
        return frame;
    }

    // if not found on the pages_table , then we need to fetch it fromt he HDD
    // if the extra space is present in the frame , then use it and fetch the page
    // if no space , then evict a page , the replace it with the new page

    // check if we have space :
    if (free_frame_ids.empty() == true)
    {
        // we have to evict a page :
        // LRU
        frame_id = BUFFER_SIZE - 1; // dummy impl
        // fetch this frame  and check if this dirty or not
        int old_page_id = page_ids[frame_id];
        if (is_dirty[frame_id] == true)
        {
            // write it to the hdd
            char* old_page_data = frames[frame_id];
            this->disk_manager->write_page(old_page_id, old_page_data);
        }
        // remove it from the pages table
        pages_table.erase(old_page_id);
    }
    else
    {
        // if we have the empty frames just use one of them
        frame_id = free_frame_ids.back();
        free_frame_ids.pop_back();
    }
    // we have  a free frame that we can use
    // then we can read ur page from the hdd to this frame
    char* buffer = frames[frame_id];
    this->disk_manager->read_page(page_id, buffer);
    // then update ur metadata
    page_ids[frame_id] = page_id;
    is_dirty[frame_id] = false;
    pages_table[page_id] = frame_id;

    // then return ur result
    return buffer;
}

int main()
{

    const string file_name = "DB.bin";
    std::filesystem::remove(file_name);
    DiskManager* dm = new DiskManager(file_name);

    vector<Field> fields;
    {
        FieldType type = FieldType::TYPE_INT;
        int value = 9;
        Field f(type, value);
    }

    {
        FieldType type = FieldType::TYPE_DOUBLE;
        double value = 9.343;
        Field f(type, value);
        fields.push_back(f);
    }

    {
        FieldType type = FieldType::TYPE_STRING;
        const char* value = "hello";
        Field f(type, value);
        fields.push_back(f);
    }

    {
        FieldType type = FieldType::TYPE_BOOL;
        bool value = true;
        Field f(type, value);
        fields.push_back(f);
    }

    // create the tuple
    Tuple tuple(fields);

    {
        int page_id = 5;
        Page page(page_id);

        page.insert_tuple(tuple);
        page.insert_tuple(tuple);
        page.insert_tuple(tuple);
        page.insert_tuple(tuple);
        page.insert_tuple(tuple);

        cout << "testing write the page to the file ";
        {
            dm->write_page(page_id, page.getData());
            dm->write_page(page_id + 1, page.getData());

            cout << "number of pages on the file : " << dm->get_number_of_pages() << endl;

            cout << "all page ids : " << endl;
            for (int id : dm->get_all_page_ids())
            {
                cout << id << " ";
            }
            cout << endl;
        }

        cout << "testing read page from the file" << endl;
        {
            char* dummy_buffer = new char[PAGE_SIZE];
            dm->read_page(page_id, dummy_buffer);

            PageHeader* header = reinterpret_cast<PageHeader*>(dummy_buffer);
            cout << "number of tuple " << header->num_of_tuples << endl;
            assert(header->num_of_tuples == 5);
        }

        cout << "testing delete page from the file" << endl;
        {
            dm->delete_page(page_id);
            cout << "number of pages on the file : " << dm->get_number_of_pages() << endl;
            cout << "all page ids : " << endl;
            for (int id : dm->get_all_page_ids())
            {
                cout << id << " ";
            }
            cout << endl;

            // read the deleted page
            char* dummy_buffer = new char[PAGE_SIZE];
            dm->read_page(page_id, dummy_buffer);
            PageHeader* header = reinterpret_cast<PageHeader*>(dummy_buffer);
            cout << "number of tuple " << header->num_of_tuples << endl;
            assert(header->num_of_tuples == 0);
        }
        cout << "testing save_dm and load_dm (simulating DB restart)" << endl;
        {
            // save metadata & clean the first DiskManager
            delete dm;
            // Reopen the same file with a fresh DiskManager
            DiskManager* dm2 = new DiskManager(file_name); // calls load_dm()
            // assert(dm2->get_number_of_pages() == 0);

            char* buffer = new char[PAGE_SIZE];
            dm2->read_page(page_id + 1, buffer);
            PageHeader* header = reinterpret_cast<PageHeader*>(buffer);
            cout << "reloaded page 6 tuple count: " << header->num_of_tuples << endl;
            // assert(header->num_of_tuples == 5);

            // Page 5 should still be deleted
            char* deleted_buf = new char[PAGE_SIZE]();
            dm2->read_page(page_id, deleted_buf); // prints "this page is not found"
            assert(reinterpret_cast<PageHeader*>(deleted_buf)->num_of_tuples == 0);

            delete[] buffer;
            delete[] deleted_buf;
            delete dm2;
        }
    }
}
