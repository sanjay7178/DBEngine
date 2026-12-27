#include "Storage/Page/Page.h"
#include "Storage/Page/Field.h"
#include "Storage/Page/Tuple.h"
#include <cassert>
#include <cstring>

Page::Page(int page_id) {
    // clear this page
    memset(data, 0, PAGE_SIZE);

    // initialize the header
    PageHeader* header = reinterpret_cast<PageHeader*>(data);
    header->page_id = page_id;
    header->num_of_tuples = 0;
    header->num_of_deleted_tuples = 0;
    header->offset_pointer = PAGE_SIZE;
}

int Page::get_page_id(){
    PageHeader* header = reinterpret_cast<PageHeader*>(data);
    return header->page_id;
}

int Page::insert_tuple(Tuple& tuple){
    // check if the enough space is present 
    int tuple_size = tuple.get_tuple_size();
    // to access the current slot and access the current offset
    PageHeader* header = reinterpret_cast<PageHeader*>(data);
    if (header == nullptr) {
        throw runtime_error("Page header is null");
    }

    // we need to check enough space 
    int num_of_slots = header->num_of_tuples;
    int slot_size = sizeof(Slot);
    int free_space = header->offset_pointer - (sizeof(PageHeader) + slot_size*num_of_slots);
    // check for the space 
    if (free_space < (tuple_size + slot_size)) {
        cout << "Not enough space in page" << endl << header->page_id << endl;
        return -1;
    }
    // else means we have enough space and we can insert the tuple
    // serialize the tuple first
    header->offset_pointer -= tuple_size;
    tuple.serialize_tuple(data + header->offset_pointer);

    // create a slot that points at this tuple 
    Slot* slots = reinterpret_cast<Slot*>(data + sizeof(PageHeader));
    slots[num_of_slots].offset = header->offset_pointer;
    slots[num_of_slots].size = tuple_size;

    header->num_of_tuples++;
    // return the slot number 
    return (header->num_of_tuples - 1);
}

bool Page::get_tuple(int slot_num , Tuple& tuple){
    // then access the slot , the fetch the tuple from its offset
    // then desrialize this tuple into the
    // nt tuple_size = tuple.get_tuple_size();
    // to access the current slot and access the current offset
    PageHeader* header = reinterpret_cast<PageHeader*>(data);
    if (header == nullptr) {
        throw runtime_error("Page header is null");
    }
    Slot* slots = reinterpret_cast<Slot*>(data + sizeof(PageHeader));
    int offset = slots[slot_num].offset;
    int size = slots[slot_num].size;
    // load the tuple from the page 
    tuple.deserialize_tuple(data + offset);
    if (tuple.get_is_deleted() == true ) {
        cout << "Tuple is deleted" << endl;
        return false;
    }
    return true;
}

bool Page::delete_tuple(int slot_num){
    // then access the slot , the fetch the tuple from its offset
    // then desrialize this tuple into the
    // nt tuple_size = tuple.get_tuple_size();
    // to access the current slot and access the current offset
    // mark it as deleted
    // serialize it back into the page and the slot pointing at it will be deleted 
    PageHeader* header = reinterpret_cast<PageHeader*>(data);
    if (header == nullptr) {
        throw runtime_error("Page header is null");
    }
    Slot* slots = reinterpret_cast<Slot*>(data + sizeof(PageHeader));
    int offset = slots[slot_num].offset;
    int size = slots[slot_num].size;
    // load the tuple from the page
    // mark this tuple as deleted 
    Tuple dummy_tuple({});
    dummy_tuple.deserialize_tuple(data+offset);
    dummy_tuple.mark_as_deleted();
    dummy_tuple.serialize_tuple(data+offset);

    // mark the slot is delted 
    slots[slot_num].is_deleted = true;
    header->num_of_deleted_tuples++;
    header->num_of_tuples--;
    return true;
}

int Page::update_tuple(int slot_num , Tuple& new_tuple){
    // FETCH the old tuple 
    // compare old and new tuples sizes 
    // if new > old  then delete and reinsert 
    // else , then overwrite the old one 
    PageHeader* header = reinterpret_cast<PageHeader*>(data);
    if (header == nullptr) {
        throw runtime_error("Page header is null");
    }
    Slot* slots = reinterpret_cast<Slot*>(data + sizeof(PageHeader));
    int offset = slots[slot_num].offset;
    int old_tuple_size = slots[slot_num].size;
    int new_tuple_size = new_tuple.get_tuple_size();

    if (new_tuple_size > old_tuple_size) {
        this->delete_tuple(slot_num);
        int new_slot_number = this->insert_tuple(new_tuple);
        return new_slot_number;
    }
    new_tuple.serialize_tuple(data + offset);
    return slot_num;
}


/*
int main() {
    {
        Page page(5);
        cout << "Page ID: " << page.get_page_id() << endl;
        assert(page.get_page_id() == 5);
        
    }
}
 */

/*
int main() {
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
        Page page(5);
        cout << "Page ID: " << page.get_page_id() << endl;
        assert(page.get_page_id() == 5);
        int slot_num = page.insert_tuple(tuple);
        tuple.print_tuple();
        cout << endl;
        Tuple new_tuple({});
        page.get_tuple(slot_num, new_tuple);
        new_tuple.print_tuple();
        cout << "Tuple size: " << new_tuple.get_tuple_size() << endl;
    }
    cout << "testing tuple is delted " << endl;
    {
        Page page(5);
        cout << "Page ID: " << page.get_page_id() << endl;
        assert(page.get_page_id() == 5);
        int slot_num = page.insert_tuple(tuple);
        tuple.print_tuple();
        cout << endl;

        page.delete_tuple(slot_num);
        Tuple new_tuple({});
        bool result = page.get_tuple(slot_num, new_tuple);
        assert(result == false);
    }

    cout << "testing tuple is update " << endl;
    {
        Page page(5);
        cout << "Page ID: " << page.get_page_id() << endl;
        assert(page.get_page_id() == 5);
        int slot_num = page.insert_tuple(tuple);
        tuple.print_tuple();
        cout << endl;
        Field f(FieldType::TYPE_BOOL, true);
        fields.push_back(f);
        Tuple updated_tuple(fields);
        int new_slot_number = page.update_tuple(slot_num, updated_tuple);
        
        Tuple new_tuple({});
        bool result = page.get_tuple(new_slot_number, new_tuple);
        assert(result == false);
    }
}
 */