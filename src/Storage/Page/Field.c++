#include "Storage/Page/Field.h"
#include <string.h>
#include <cstring>
#include <cassert>
#include <iomanip>
#include <iostream>


#include <stdio.h>

Field::Field(FieldType type, int value){
    this->field_type = type;
    this->VALUE_INT = value;
    this->size = sizeof(value);
    this->is_null = false;
}

Field::Field(FieldType type, double value){
    this->field_type = type;
    this->VALUE_DOUBLE = value;
    this->size = sizeof(value);
    this->is_null = false;
}


Field::Field(FieldType type, bool value){
    this->field_type = type;
    this->VALUE_BOOL = value;
    this->size = sizeof(value);
    this->is_null = false;
}

Field::Field(FieldType type, const char* value){
    this->field_type = type;
    // value : "sanjay" + "/0" null pointer
    this->VALUE_STRING = new char[strlen(value) + 1];
    std::strcpy((char*)this->VALUE_STRING, value);
    this->size = strlen(value);
    this->is_null = false;
}

Field::Field(FieldType type ){

    this->field_type = type;
    this->is_null = true;

    this->VALUE_BOOL= false;
    this->VALUE_INT= 0;
    this->VALUE_DOUBLE=0.0;
    this->VALUE_STRING= "";
    
}

string get_field_type_string(FieldType type){
    switch (type) {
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

FieldType Field::get_field_type(){
    // convert the type into string
    return this->field_type;
}
int Field::get_field_size(){
    return this->size;
}
bool Field::get_is_null(){
    return this->is_null;
}
int Field::get_value_int(){
    return this->VALUE_INT;
}
bool Field::get_value_bool(){
    return this->VALUE_BOOL;
}
string Field::get_value_string(){
    return this->VALUE_STRING;
}
double Field::get_value_double(){
    return this->VALUE_DOUBLE;
}

void Field::print_field(){
    switch (this->field_type) {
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
int main() {
    {
        FieldType type = FieldType::TYPE_STRING;
        const char* value_string = "sanjay";

        Field f(type, value_string );

        cout<< "field size: " << f.get_value_string() << endl;
        cout << "field value: " << f.get_field_size() << endl;

        assert(f.get_value_string() == value_string);
        assert(f.get_field_size() == strlen(value_string));

        f.print_field();
    }
}
 */