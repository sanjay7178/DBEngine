#include "Storage/Page/Tuple.h"
#include "Storage/Page/Field.h"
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
    cout << "Tuple size: " << this->size << endl;
    cout << "Is deleted: " << this->is_deleted << endl;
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
    cout << "Tuple size: " << tuple.get_tuple_size() << endl;
    cout << "Is deleted: " << tuple.get_is_deleted() << endl;
    tuple.print_tuple();
    tuple.mark_as_deleted();
    tuple.print_tuple();
    cout << "Is deleted: " << tuple.get_is_deleted() << endl;
}
*/