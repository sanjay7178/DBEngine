#include "Storage/Page/Page.h"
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
    header->offset_pointer = 0;
}

int Page::get_page_id(){
    PageHeader* header = reinterpret_cast<PageHeader*>(data);
    return header->page_id;
}



int main() {
    {
        Page page(5);
        cout << "Page ID: " << page.get_page_id() << endl;
        assert(page.get_page_id() == 5);
        
    }
}