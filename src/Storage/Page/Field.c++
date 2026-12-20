#include "Storage/Page/Field.h"
#include <cassert>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <string.h>

#include <stdio.h>

Field::Field(FieldType type, int value)
{
    this->field_type = type;
    this->VALUE_INT = value;
    this->size = sizeof(value);
    this->is_null = false;
}

Field::Field(FieldType type, double value)
{
    this->field_type = type;
    this->VALUE_DOUBLE = value;
    this->size = sizeof(value);
    this->is_null = false;
}

Field::Field(FieldType type, bool value)
{
    this->field_type = type;
    this->VALUE_BOOL = value;
    this->size = sizeof(value);
    this->is_null = false;
}

Field::Field(FieldType type, const char* value)
{
    this->field_type = type;
    // value : "sanjay" + "/0" null pointer
    this->VALUE_STRING = new char[strlen(value) + 1];
    std::strcpy((char*)this->VALUE_STRING, value);
    this->size = strlen(value);
    this->is_null = false;
}

Field::Field(FieldType type)
{

    this->field_type = type;
    this->is_null = true;

    this->VALUE_BOOL = false;
    this->VALUE_INT = 0;
    this->VALUE_DOUBLE = 0.0;
    this->VALUE_STRING = "";
}

string get_field_type_string(FieldType type)
{
    switch (type)
    {
    case FieldType::TYPE_INT:
        return "TYPE_INT";
    case FieldType::TYPE_DOUBLE:
        return "TYPE_DOUBLE";
    case FieldType::TYPE_BOOL:
        return "TYPE_BOOL";
    case FieldType::TYPE_STRING:
        return "TYPE_STRING";
    default:
        return "NULL";
    }
}

FieldType Field::get_field_type()
{
    // convert the type into string
    return this->field_type;
}
int Field::get_field_size()
{
    return this->size;
}
bool Field::get_is_null()
{
    return this->is_null;
}
int Field::get_value_int()
{
    return this->VALUE_INT;
}
bool Field::get_value_bool()
{
    return this->VALUE_BOOL;
}
string Field::get_value_string()
{
    return this->VALUE_STRING;
}
double Field::get_value_double()
{
    return this->VALUE_DOUBLE;
}

void Field::print_field()
{
    switch (this->field_type)
    {
    case FieldType::TYPE_INT:
        cout << left << setw(10) << this->VALUE_INT << endl;
        break;
    case FieldType::TYPE_DOUBLE:
        cout << left << setw(10) << this->VALUE_DOUBLE;
        break;
    case FieldType::TYPE_BOOL:
        cout << left << setw(10) << this->VALUE_BOOL;
        break;
    case FieldType::TYPE_STRING:
        cout << left << setw(10) << this->VALUE_STRING;
        break;
    default:
        break;
    }
}

/*
    FieldType field_type;
    // metadata
    bool is_null{false};
    // size of the field
    int size{};
    // field value
    union
    {
        int VALUE_INT;
        bool VALUE_BOOL;
        double VALUE_DOUBLE;
        const char* VALUE_STRING;
    };
 */
// [type, is_null, size, value]
int Field::serialize_fields(char* buffer)
{
    int offset{1};
    // save is_null
    memcpy(buffer + offset, &this->is_null, sizeof(bool));
    offset += sizeof(this->is_null);

    // save size
    memcpy(buffer + offset, &this->size, sizeof(int));
    offset += sizeof(this->size);

    // save value
    switch (this->field_type)
    {
    case FieldType::TYPE_INT:
        buffer[0] = 'I';
        memcpy(buffer + offset, &this->VALUE_INT, sizeof(int));
        offset += sizeof(int);
        break;
    case FieldType::TYPE_DOUBLE:
        buffer[0] = 'D';
        memcpy(buffer + offset, &this->VALUE_DOUBLE, sizeof(double));
        offset += sizeof(double);
        break;
    case FieldType::TYPE_BOOL:
        buffer[0] = 'B';
        memcpy(buffer + offset, &this->VALUE_BOOL, sizeof(bool));
        offset += sizeof(bool);
        break;
    case FieldType::TYPE_STRING:
        buffer[0] = 'S';
        memcpy(buffer + offset, this->VALUE_STRING, this->size);
        offset += this->size;
        buffer[offset++] = '\0';
        break;
    default:
        break;
    }
    return offset;
}

int Field::get_serialize_size()
{
    int total = 1 + sizeof(field_type) + sizeof(is_null) + sizeof(this->size) + this->size;
    if (this->field_type == FieldType::TYPE_STRING)
    {
        total += 1;
    };
    return total;
}

int Field::deserialize_fields(char* buffer)
{
    // fetch the type
    char type = buffer[0];
    int offset{1};
    // load is_null
    memcpy(&this->is_null, buffer + offset, sizeof(this->is_null));
    offset += sizeof(char);
    // load size
    memcpy(&this->size, buffer + offset, sizeof(this->size));
    offset += sizeof(int);
    // load value
    // ['I', 'S', 'B' , 'D']
    switch (type)
    {
    case 'I':
        this->field_type = FieldType::TYPE_INT;
        memcpy(&this->VALUE_INT, buffer + offset, sizeof(this->VALUE_INT));
        offset += sizeof(int);
        break;
    case 'D':
        this->field_type = FieldType::TYPE_DOUBLE;
        memcpy(&this->VALUE_DOUBLE, buffer + offset, sizeof(this->VALUE_DOUBLE));
        offset += sizeof(double);
        break;
    case 'B':
        this->field_type = FieldType::TYPE_BOOL;
        memcpy(&this->VALUE_BOOL, buffer + offset, sizeof(this->VALUE_BOOL));
        offset += sizeof(bool);
        break;
    case 'S':
        this->field_type = FieldType::TYPE_STRING;
        {
            char* s = new char[this->size + 1];
            memcpy(s, buffer + offset, this->size);
            s[this->size] = '\0';
            this->VALUE_STRING = s;
        }
        offset += this->size + 1;
        break;
    default:
        break;
    }
    return offset;
}

/*
int main()
{
    {
        cout << "Field test string" << endl;
        {
            FieldType type = FieldType::TYPE_STRING;
            const char* value_string = "sanjay";

            Field f(type, value_string);

            cout << "field size: " << f.get_value_string() << endl;
            cout << "field value: " << f.get_field_size() << endl;

            assert(f.get_value_string() == value_string);
            assert(f.get_field_size() == strlen(value_string));

            cout << "before serialization: ";
            f.print_field();
            cout << endl;

            cout << "serialize size: " << f.get_serialize_size() << endl;

            // serialization
            char* buffer = new char[100];
            f.serialize_fields(buffer);
            // deserialization
            Field new_field(FieldType::TYPE_INT);
            cout << "after deserialization: ";
            new_field.deserialize_fields(buffer);
            new_field.print_field();
            cout << endl;
        }
        cout << endl;
    }
}
*/