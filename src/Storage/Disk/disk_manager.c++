#include "Storage/Disk/disk_manager.h"
#include "Storage/Page/Page.h"

#include <cassert>
#include <filesystem>
#include <memory>
#include <vector>
DiskManager::DiskManager(const string& file_name)
{
    this->file_name = file_name;

    // try to open this file read write mode
    this->DB_file.open(file_name, ios::binary | ios::in | ios::out);
    // if the file not exists
    // create a new one
    if (DB_file.is_open() == false)
    {
        this->DB_file.open(file_name, ios::binary | ios::trunc | ios::in | ios::out);
        int new_size = capacity * PAGE_SIZE;
        filesystem::resize_file(file_name, new_size);
        cout << "this file is created successfully" << endl;
    }
    else
    {
        cout << "this file is opened successfully" << endl;
    }
}

void DiskManager::write_page(int page_id, char* data)
{
    size_t offset{0};
    // check if this page is in page_dir
    if (this->pages_dir.find(page_id) != pages_dir.end())
    {
        offset = pages_dir[page_id];
    }
    else
    {
        // if the page is not in page_dir
        // allocate new one
        offset = allocate_page();
    }
    // move the write pointer to the offset
    DB_file.seekp(offset);
    DB_file.write(data, PAGE_SIZE);

    // then update our page_dir
    this->pages_dir[page_id] = offset;

    // flush to the disk
    DB_file.flush();
}

void DiskManager::resizeFile()
{
    // increase the capacity
    this->capacity += 2;
    int new_size = this->capacity * PAGE_SIZE;
    filesystem::resize_file(file_name, new_size);
}
size_t DiskManager::allocate_page()
{
    // check for the deleted pages first
    if (!this->deleted_pages.empty())
    {
        size_t offset = this->deleted_pages.back();
        this->deleted_pages.pop_back();
        return offset;
    }

    // check if there is enough space in the file
    // if not resize it
    if (this->pages_dir.size() + 1 >= capacity)
    {
        resizeFile();
    }
    // calcuate the new page_id
    //  create a new page with the page_id
    int page_id = this->pages_dir.size() + 1;
    Page* new_page = new Page(page_id);

    size_t offset = page_id * PAGE_SIZE;

    DB_file.seekp(offset);
    DB_file.write(new_page->getData(), PAGE_SIZE);
    DB_file.flush();

    // pages_dir[page_id] = offset;
    delete new_page;
    return offset;
}

void DiskManager::delete_page(int page_id)
{
    // check the pages dir
    auto it = this->pages_dir.find(page_id);
    if (it == this->pages_dir.end())
    {
        cout << "this page is not found" << endl;
        return;
    }
    // while delteting the pages push back the offset
    // soft delete
    size_t offset = pages_dir[page_id];
    this->deleted_pages.push_back(offset);

    // remove it from the page_dir , can be erased
    // directly with iterator instead of page_id
    pages_dir.erase(it);
    cout << "page " << page_id << " deleted" << endl;
}

void DiskManager::read_page(int page_id, char* data)
{
    // check the pages dir
    auto it = this->pages_dir.find(page_id);
    if (it == this->pages_dir.end())
    {
        cout << "this page is not found" << endl;
        return;
    }

    // if found:
    size_t offset = pages_dir[page_id];
    DB_file.seekg(offset, ios::beg);
    DB_file.read(data, PAGE_SIZE);

    if (DB_file.fail())
    {
        throw runtime_error("failed to read page");
    }
}

int DiskManager::get_number_of_pages()
{
    return this->pages_dir.size();
}

vector<int> DiskManager::get_all_page_ids()
{
    vector<int> res;
    for (auto& [page_id, offset] : this->pages_dir)
    {
        res.push_back(page_id);
    }
    return res;
}

void DiskManager::save_dm()
{
    cout << "Saving metadata..." << endl;
    char buffer[PAGE_SIZE];
    memset(buffer, 0, PAGE_SIZE);
    size_t cursor = 0;

    // 1. Capacity
    memcpy(buffer + cursor, &this->capacity, sizeof(this->capacity));
    cursor += sizeof(this->capacity);

    // 2. File name (length + bytes)
    int file_name_size = static_cast<int>(this->file_name.size());
    memcpy(buffer + cursor, &file_name_size, sizeof(file_name_size));
    cursor += sizeof(file_name_size);
    memcpy(buffer + cursor, this->file_name.data(), file_name_size);
    cursor += file_name_size;

    // 3. pages_dir (count + DirEntry items)
    int pages_dir_size = static_cast<int>(this->pages_dir.size());
    memcpy(buffer + cursor, &pages_dir_size, sizeof(pages_dir_size));
    cursor += sizeof(pages_dir_size);
    for (const auto& [page_id, page_offset] : this->pages_dir)
    {
        DirEntry entry{page_id, page_offset};
        memcpy(buffer + cursor, &entry, sizeof(entry));
        cursor += sizeof(entry);
    }

    // 4. deleted_pages (count + offsets)
    int deleted_pages_size = static_cast<int>(this->deleted_pages.size());
    memcpy(buffer + cursor, &deleted_pages_size, sizeof(deleted_pages_size));
    cursor += sizeof(deleted_pages_size);
    for (size_t deleted_offset : this->deleted_pages)
    {
        memcpy(buffer + cursor, &deleted_offset, sizeof(deleted_offset));
        cursor += sizeof(deleted_offset);
    }

    // Write metadata directly to page 0 (byte offset 0)
    DB_file.clear();
    DB_file.seekp(0, ios::beg);
    DB_file.write(buffer, PAGE_SIZE);
    DB_file.flush();

    if (DB_file.fail())
    {
        throw runtime_error("failed to save disk manager metadata");
    }
}

void DiskManager::load_dm()
{
    cout << "Loading disk manager..." << endl;
    char buffer[PAGE_SIZE];
    DB_file.clear();
    DB_file.seekg(0, ios::beg);
    DB_file.read(buffer, PAGE_SIZE);

    if (DB_file.fail())
    {
        throw runtime_error("failed to load disk manager metadata");
    }

    size_t cursor = 0;

    // 1. Capacity
    memcpy(&this->capacity, buffer + cursor, sizeof(this->capacity));
    cursor += sizeof(this->capacity);

    // 2. File name (length + bytes)
    int file_name_size = 0;
    memcpy(&file_name_size, buffer + cursor, sizeof(file_name_size));
    cursor += sizeof(file_name_size);
    this->file_name.assign(buffer + cursor, file_name_size);
    cursor += file_name_size;

    // 3. pages_dir (count + DirEntry items)
    int pages_dir_size = 0;
    memcpy(&pages_dir_size, buffer + cursor, sizeof(pages_dir_size));
    cursor += sizeof(pages_dir_size);
    this->pages_dir.clear();
    for (int i = 0; i < pages_dir_size; i++)
    {
        DirEntry entry{};
        memcpy(&entry, buffer + cursor, sizeof(entry));
        cursor += sizeof(entry);
        this->pages_dir[entry.page_id] = entry.offset;
    }

    // 4. deleted_pages (count + offsets)
    int deleted_pages_size = 0;
    memcpy(&deleted_pages_size, buffer + cursor, sizeof(deleted_pages_size));
    cursor += sizeof(deleted_pages_size);
    this->deleted_pages.clear();
    for (int i = 0; i < deleted_pages_size; i++)
    {
        size_t deleted_offset = 0;
        memcpy(&deleted_offset, buffer + cursor, sizeof(deleted_offset));
        cursor += sizeof(deleted_offset);
        this->deleted_pages.push_back(deleted_offset);
    }
}
//
//
// int main()
// {
//
//     const string file_name = "DB.bin";
//     filesystem::remove(file_name);
//     DiskManager* dm = new DiskManager(file_name);
//
//     vector<Field> fields;
//     {
//         FieldType type = FieldType::TYPE_INT;
//         int value = 9;
//         Field f(type, value);
//     }
//
//     {
//         FieldType type = FieldType::TYPE_DOUBLE;
//         double value = 9.343;
//         Field f(type, value);
//         fields.push_back(f);
//     }
//
//     {
//         FieldType type = FieldType::TYPE_STRING;
//         const char* value = "hello";
//         Field f(type, value);
//         fields.push_back(f);
//     }
//
//     {
//         FieldType type = FieldType::TYPE_BOOL;
//         bool value = true;
//         Field f(type, value);
//         fields.push_back(f);
//     }
//
//     // create the tuple
//     Tuple tuple(fields);
//
//     {
//         int page_id = 5;
//         Page page(page_id);
//
//
//         page.insert_tuple(tuple);
//         page.insert_tuple(tuple);
//         page.insert_tuple(tuple);
//         page.insert_tuple(tuple);
//         page.insert_tuple(tuple);
//
//         cout << "testing write the page to the file ";
//         {
//             dm->write_page(page_id, page.getData());
//             dm->write_page(page_id +1, page.getData());
//
//             cout << "number of pages on the file : " << dm->get_number_of_pages() << endl;
//
//             cout << "all page ids : " << endl;
//             for (int id : dm->get_all_page_ids()) {
//                 cout << id << " ";
//             }
//             cout << endl;
//         }
//
//         cout << "testing read page from the file" << endl;
//         {
//             char* dummy_buffer = new char[PAGE_SIZE];
//             dm->read_page(page_id, dummy_buffer);
//
//             PageHeader* header = reinterpret_cast<PageHeader*>(dummy_buffer);
//             cout << "number of tuple " << header->num_of_tuples<< endl;
//             assert(header->num_of_tuples == 5);
//         }
//
//         cout << "testing delete page from the file" << endl;
//         {
//             dm->delete_page(page_id);
//             cout << "number of pages on the file : " << dm->get_number_of_pages() << endl;
//             cout << "all page ids : " << endl;
//             for (int id : dm->get_all_page_ids()) {
//                 cout << id << " ";
//             }
//             cout << endl;
//
//             // read the deleted page
//             char* dummy_buffer = new char[PAGE_SIZE];
//             dm->read_page(page_id, dummy_buffer);
//             PageHeader* header = reinterpret_cast<PageHeader*>(dummy_buffer);
//             cout << "number of tuple " << header->num_of_tuples<< endl;
//             assert(header->num_of_tuples == 0);
//
//         }
//         cout << "testing save_dm and load_dm (simulating DB restart)" << endl;
//         {
//             // save metadata & clean the first DiskManager
//             delete dm;
//             // Reopen the same file with a fresh DiskManager
//             DiskManager* dm2 = new DiskManager(file_name); // calls load_dm()
//             // assert(dm2->get_number_of_pages() == 0);
//
//             char* buffer =  new char[PAGE_SIZE];
//             dm2->read_page(page_id+1, buffer);
//             PageHeader* header = reinterpret_cast<PageHeader*>(buffer);
//             cout << "reloaded page 6 tuple count: " << header->num_of_tuples << endl;
//             // assert(header->num_of_tuples == 5);
//
//             // Page 5 should still be deleted
//             char* deleted_buf = new char[PAGE_SIZE]();
//             dm2->read_page(page_id, deleted_buf); // prints "this page is not found"
//             assert(reinterpret_cast<PageHeader*>(deleted_buf)->num_of_tuples == 0);
//
//             delete[] buffer;
//             delete[] deleted_buf;
//             delete dm2;
//
//         }
//     }
//
// }
