#include "Include/Storage/Disk/disk_manager.h"
#include "Storage/Page/Page.h"
#include "filesystem"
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
        return ;
    }

    // if found:
    size_t offset = pages_dir[page_id];
    DB_file.seekg(offset , ios::beg);
    DB_file.read(data, PAGE_SIZE);

    if (DB_file.fail()) {
        throw runtime_error("failed to read page");
    }
}


void DiskManager::read_page(int page_id, char* data)
{
    // check the pages dir 
    auto it = this->pages_dir.find(page_id);
    if (it == this->pages_dir.end())
    {
        cout << "this page is not found" << endl; 
        return ;
    }

    // if found:
    size_t offset = pages_dir[page_id];
    DB_file.seekg(offset , ios::beg);
    DB_file.read(data, PAGE_SIZE);

    if (DB_file.fail()) {
        throw runtime_error("failed to read page");
    }

}

int DiskManager::get_number_of_pages()
{
    return this->pages_dir.size();
}

vector<int> DiskManager::get_all_page_ids(){
    vector<int> res; 
    for (auto& [page_id , offset] : this->pages_dir) {
        res.push_back(page_id);
    }
    return res;
}

int main()
{
    const string file_name = "DB.bin";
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
            dm->write_page(page_id +1, page.getData());
            
            cout << "number of pages on the file : " << dm->get_number_of_pages() << endl;

            cout << "all page ids : " << endl;
            for (int id : dm->get_all_page_ids()) {
                cout << id << " ";
            }
            cout << endl;
        }

        cout << "testing read page from the file" << endl; 
        {
            char* dummy_buffer = new char[PAGE_SIZE];
            dm->read_page(page_id, dummy_buffer);

            PageHeader* header = reinterpret_cast<PageHeader*>(dummy_buffer);
            cout << "number of tuple " << header->num_of_tuples<< endl;
            assert(header->num_of_tuples == 5);
        }
    }
}
