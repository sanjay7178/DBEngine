### DBEngine

A small storage engine in C++ - Still work in progress

#### Implemented
- [x] Field (int, double, bool, string, null + serialize/deserialize)
- [x] Tuple (list of fields, soft delete, serialize/deserialize)
- [x] Page (4 KB slotted pages with insert, get, update, delete)
- [x] DiskManager (read/write/delete pages, reuse deleted slots, file resize, save/load metadata)
- [ ] BufferPoolManager