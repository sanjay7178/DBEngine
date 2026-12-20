#include "Storage/Page/Tuple.h"
#include "Storage/Page/Field.h"
#include <cstring>
#include <vector>


Tuple::Tuple(vector<Field> fields)
{
    // loops over the fields push the our vector

    for (auto& f : fields)
    {
        this->fields.push_back(f);
        this->size += f.get_field_size();
    }
    this->is_deleted = false;
}

bool Tuple::get_is_deleted()
{
    return this->is_deleted;
}
int Tuple::get_tuple_size()
{
    return this->size;
}
vector<Field> Tuple::get_tuple_fields()
{
    return this->fields;
}

void Tuple::print_tuple(){
    // cout << "Tuple size: " << this->size << endl;
    // cout << "Is deleted: " << this->is_deleted << endl;
    for (auto& f : this->fields)
    {
        f.print_field();
    }
}

void Tuple::mark_as_deleted()
{
    this->is_deleted = true;
}

/*
 // metadata
 int size{0};
 bool is_deleted;
 // tuple is just a vector of fields
 vector<Field> fields;
 */
int Tuple::serialize_tuple(char *buffer)
{
    int offset = 0;

    std::memcpy(buffer+offset, &this->is_deleted, sizeof(is_deleted));
    offset += sizeof(is_deleted);

    std::memcpy(buffer+offset, &this->size, sizeof(size));
    offset += sizeof(size);

    for (auto &f: fields) {
        offset += f.serialize_fields(buffer+offset);
    }
    return offset;
}


void Tuple::deserialize_tuple(char *buffer)
{
    int offset = 0;
    // load is_deleted 
    memcpy(&this->is_deleted, buffer+offset, sizeof(is_deleted));
    offset += sizeof(is_deleted);
    // load size
    memcpy(&this->size, buffer+offset, sizeof(size));
    offset += sizeof(size);
    // this->fields.clear();
    // deserialize each fields
    for (auto &f : fields) {
        offset += f.deserialize_fields(buffer+offset);
        // fields.push_back(f);
    }
}
/*
int main()
{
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
    // cout << "Tuple size: " << tuple.get_tuple_size() << endl;
    // cout << "Is deleted: " << tuple.get_is_deleted() << endl;
    // tuple.print_tuple();
    // tuple.mark_as_deleted();
    // tuple.print_tuple();
    // cout << "Is deleted: " << tuple.get_is_deleted() << endl;

    cout << "Tuple serialization" << endl;
    char buffer[100];
    tuple.serialize_tuple(buffer);
    tuple.print_tuple();
    cout << endl;

    cout << "Tuple deserialization" << endl;
    Tuple new_tuple(fields);
    new_tuple.deserialize_tuple(buffer);
    new_tuple.print_tuple();
}
*/