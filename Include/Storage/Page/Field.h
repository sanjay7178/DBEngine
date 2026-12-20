#pragma once 

#include <iostream>
#include <cstring>
using namespace std;


enum class FieldType { TYPE_INT , TYPE_DOUBLE, TYPE_BOOL , TYPE_STRING};

class Field
{
private:
    FieldType field_type;

    // field value 
    union
    {
        int VALUE_INT;
        bool VALUE_BOOL;
        double VALUE_DOUBLE;
        const char* VALUE_STRING;
    };
    // metadata
    bool is_null{false};

    // size of the field
    int size; 

public:
    // constructors
    Field(FieldType type, int value);
    Field(FieldType type, double value);
    Field(FieldType type, bool value);
    Field(FieldType type, const char* value);
    Field(FieldType type );

    // getters:

    FieldType get_field_type();
    int get_field_size();
    bool get_is_null();

    int get_value_int();
    bool get_value_bool();
    string get_value_string();
    double get_value_double();


    void print_field();
    int serialize_fields(char *buffer);
    int deserialize_fields(char *buffer);
    int get_serialize_size();

};