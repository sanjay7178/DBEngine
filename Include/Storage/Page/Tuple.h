#pragma once
#include "Field.h"
#include <vector>

class Tuple{

private:
    // tuple is just a vector of fields
    vector<Field> fields;

    // metadata
    bool is_deleted;
    int size{0};


public:
    Tuple(vector<Field>fields);
    // gettes;
    bool get_is_deleted();
    int get_tuple_size();
    vector<Field> get_tuple_fields();
    void print_tuple();
    void mark_as_deleted();

    int serialize_tuple(char *buffer);
    void deserialize_tuple(char *buffer);
};