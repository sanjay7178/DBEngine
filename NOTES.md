# database

A small storage engine in C++: `Field`, `Tuple`, and fixed 4 KB `Page` objects.

## Serialization and `memcpy`

Two different things.

**Serialization** is a concept: turning a live object into a flat run of bytes so it can be
stored in a page or on disk, plus the reverse to rebuild the object. C++ has nothing built in
— no `pickle` — so you write it yourself. That's `Tuple::serialize_tuple(char *buffer)`.

**`memcpy`** is the tool you do it with: `memcpy(dest, src, n)` copies `n` bytes from one
address to another. It is dumb. It knows nothing about your class, doesn't know where one
field ends and the next begins, doesn't call constructors.

```cpp
memcpy(buffer + offset, &this->is_deleted, sizeof(this->is_deleted));
//     ^ where it goes   ^ what to copy     ^ how many bytes
```

Read it as: "put the 1 byte holding `is_deleted` at position 0 of the buffer."

### Two worlds

```
        YOUR PROGRAM (RAM)                        A PAGE (flat bytes)

   Tuple                                       char data[4096]
   ┌────────────────────┐                     ┌────┬────────────┬──────────────────┐
   │ is_deleted = false │  serialize_tuple()  │ 00 │ 05 00 00 00│ 68 65 6c 6c 6f 00│ ...
   │ size       = 5     │ ──── memcpy ──────► └────┴────────────┴──────────────────┘
   │ fields ────────────┼──┐                   0     1 .. 4        5 .. 10
   └────────────────────┘  │                  flags    size        "hello" + '\0'
            │              │
            ▼              │
      vector<Field>        │
            │              │
            ▼              │
   ┌────────────────────┐  │
   │ Field              │  │
   │  TYPE_STRING       │  │
   │  VALUE_STRING ─────┼──┘──► heap: 'h' 'e' 'l' 'l' 'o' '\0'
   │  size = 5          │           ▲
   └────────────────────┘           └─ copy THESE bytes, never the pointer
```

### The offset walk

The layout is your format. Each write advances `offset` by exactly the bytes written, so
`deserialize_tuple` can replay the same order.

```
   start            off = 0
   copy flags   →   memcpy(buf + 0, &is_deleted, 1)    off = 1
   copy size    →   memcpy(buf + 1, &size,       4)    off = 5
   copy chars   →   memcpy(buf + 5, "hello",     5)    off = 10
   terminator   →   buf[10] = '\0'                     off = 11
```

Sample run:

```
   offset  byte   text          === 3. RELOADED ===
        0   0x00   .             is_deleted = 0
        1   0x05   .             size = 5
        2   0x00   .             value = "hello"
        3   0x00   .
        4   0x00   .
        5   0x68   h
        6   0x65   e
        7   0x6c   l
        8   0x6c   l
        9   0x6f   o
       10   0x00   .
  used 11 of 64 bytes
```

### Never write the pointer

In memory the string is an address, e.g. `0x634b2253a008`. That is a location inside the
current process. Restart and it points at nothing — or at something unrelated that now lives
there. Same for the vector's internal `begin` / `end` / `capacity` pointers.

So `memcpy(buf, this, sizeof(Tuple))` is wrong. It copies three addresses and produces a page
that looks fine and reads back as garbage.

### Checklist

- Advance `offset` after every copy, or the next field overwrites the last one.
- Write a type tag per field. On reload you have bytes; without a tag you can't tell whether
  offset 5 starts an `int` or the first character of a string.
- Read in exactly the same order you wrote.
- Support every field kind: int, double, bool, and string as length + characters.
- Prefer explicit widths (`int32_t`) over `int`, and remember raw bytes are host-endian.


---

## Field Serialization

```bash
new_tuple (already built from `fields`)                  buffer
┌───────────────────────────────────┐        ┌─────────────────────────┐
│ fields  — vector, size = 3        │        │  5     'D'              │
│                                   │        │  6     is_null          │
│  [0] Field ───────────────────────┼───┐    │  7..10 size = 8         │
│        field_type  = TYPE_DOUBLE  │   │    │ 11..18 9.343            │
│        is_null     = 0            │   │    ├─────────────────────────┤
│        size        = 8            │   │    │ 19     'S'              │
│        VALUE_DOUBLE= 9.343        │   │    │ 20..30 is_null+size+str │
│                                   │   │    ├─────────────────────────┤
│  [1] Field  (string "hello")      │   │    │ 31     'B'              │
│  [2] Field  (bool 1)              │   │    │ 32..37 is_null+size+val │
└───────────────────────────────────┘   │    └─────────────────────────┘
                                        │
                     f ─────────────────┘  f *is* fields[0],
                                           not a copy of it
```


---

## Free List & Reusing Deleted Pages (`deleted_pages`)

When `DiskManager::allocate_page()` runs, it checks `deleted_pages` **before** computing a new
slot at the end of `DB.bin`:

```cpp
if (!this->deleted_pages.empty())
{
    size_t offset = this->deleted_pages.back();
    this->deleted_pages.pop_back();
    return offset;
}
```

Two reasons:
1. **Avoid disk holes (fragmentation)** — reuse freed 4 KB slots instead of growing `DB.bin` forever.
2. **Prevent overwriting a live page** — because the new-slot formula uses `pages_dir.size() + 1`.

### Step 1: Write Page 5 and Page 6 (`PAGE_SIZE = 4096`)

```
DB.bin on disk:
┌──────────┬───────────────┬───────────────┬──────────┐
│ Slot 0   │ Slot 1 (4096) │ Slot 2 (8192) │ Slot 3   │
│ (meta)   │   [Page 5]    │   [Page 6]    │  (free)  │
└──────────┴───────────────┴───────────────┴──────────┘

pages_dir     = { 5 -> 4096, 6 -> 8192 }   (size = 2)
deleted_pages = [ ]
```

### Step 2: `delete_page(5)` (soft delete)

Remove `5` from `pages_dir` and push its offset (`4096`) onto `deleted_pages`:

```
DB.bin on disk:
┌──────────┬───────────────┬───────────────┬──────────┐
│ Slot 0   │ Slot 1 (4096) │ Slot 2 (8192) │ Slot 3   │
│ (meta)   │  [FREE HOLE]  │   [Page 6]    │  (free)  │
└──────────┴───────────────┴───────────────┴──────────┘

pages_dir     = { 6 -> 8192 }              (size = 1)
deleted_pages = [ 4096 ]
```

### Step 3A: Write Page 7 — WITHOUT checking `deleted_pages`

```
allocate_page() computes:
  slot   = pages_dir.size() + 1 = 1 + 1 = 2
  offset = 2 * 4096 = 8192   ◄── SAME OFFSET AS PAGE 6!

┌──────────┬───────────────┬─────────────────────┬──────────┐
│ Slot 0   │ Slot 1 (4096) │ Slot 2 (8192)       │ Slot 3   │
│ (meta)   │  [WASTED!]    │ [Page 7 OVERWROTE 6]│  (free)  │
└──────────┴───────────────┴─────────────────────┴──────────┘

pages_dir = { 6 -> 8192, 7 -> 8192 }   ◄── CORRUPTED
```

### Step 3B: Write Page 7 — WITH checking `deleted_pages`

```
allocate_page() pops from deleted_pages (O(1) stack):
  offset = deleted_pages.back()  →  4096
  deleted_pages.pop_back()       →  [ ]

┌──────────┬───────────────┬───────────────┬──────────┐
│ Slot 0   │ Slot 1 (4096) │ Slot 2 (8192) │ Slot 3   │
│ (meta)   │   [Page 7]    │   [Page 6]    │  (free)  │
└──────────┴───────────────┴───────────────┴──────────┘

pages_dir     = { 6 -> 8192, 7 -> 4096 }   (size = 2)
deleted_pages = [ ]
```

### Step 4: Write Page 8 (`deleted_pages` is empty again)

```
slot   = pages_dir.size() + 1 = 2 + 1 = 3
offset = 3 * 4096 = 12288

┌──────────┬───────────────┬───────────────┬───────────────┐
│ Slot 0   │ Slot 1 (4096) │ Slot 2 (8192) │ Slot 3 (12288)│
│ (meta)   │   [Page 7]    │   [Page 6]    │   [Page 8]    │
└──────────┴───────────────┴───────────────┴───────────────┘

pages_dir     = { 6 -> 8192, 7 -> 4096, 8 -> 12288 }
deleted_pages = [ ]
```


---

## `reinterpret_cast` on Raw Page Buffers

`reinterpret_cast` tells the compiler: **"Don't copy or convert any bytes — just view this
exact same memory address as a different type."**

`read_page(...)` fills `char* buffer` with 4096 untyped bytes from disk. You can't write
`buffer->num_of_tuples` on a `char*`, so `reinterpret_cast<PageHeader*>(buffer)` lays a
`PageHeader` stencil over the first 16 bytes with zero copying:

```cpp
PageHeader* header = reinterpret_cast<PageHeader*>(buffer);
assert(reinterpret_cast<PageHeader*>(deleted_buf)->num_of_tuples == 0);
```

### Raw bytes vs. `PageHeader*` view

Suppose `buffer` starts at address `0x1000`:

```
As char* buffer (4096 raw bytes):
  0x1000         0x1004         0x1008         0x100C         0x1010 ... 0x1FFF
┌──────────────┬──────────────┬──────────────┬──────────────┬────────────────────────┐
│ 05 00 00 00  │ 05 00 00 00  │ 00 00 00 00  │ A0 0F 00 00  │ Slots & Tuple data ... │
└──────────────┴──────────────┴──────────────┴──────────────┴────────────────────────┘
▲
buffer (char*)  →  buffer[0] is just byte 0x05


After PageHeader* header = reinterpret_cast<PageHeader*>(buffer):

header (PageHeader*) = 0x1000   (exact same address, zero copy)
│
▼
┌───────────────┬───────────────┬───────────────────────┬────────────────┐
│    page_id    │ num_of_tuples │ num_of_deleted_tuples │ offset_pointer │
│   (4B, int)   │   (4B, int)   │       (4B, int)       │   (4B, int)    │
├───────────────┼───────────────┼───────────────────────┼────────────────┤
│  05 00 00 00  │  05 00 00 00  │      00 00 00 00      │  A0 0F 00 00   │ ...
│       5       │       5       │           0           │      4000      │
└───────────────┴───────────────┴───────────────────────┴────────────────┘
+0 bytes        +4 bytes        +8 bytes                +12 bytes
```

- `header->page_id` reads the 4-byte `int` at `0x1000 + 0` (`5`).
- `header->num_of_tuples` reads the 4-byte `int` at `0x1000 + 4` (`5`).
- Writing `header->num_of_tuples = 6` mutates bytes `4..7` directly inside `buffer`.

### Key differences & caveat

- **`static_cast`**: converts values (e.g., `double 9.7` → `int 9`; bits change).
- **`reinterpret_cast`**: re-labels the pointer (bits do not change; zero runtime cost).
- **Caveat**: no safety checks — if `buffer` is uninitialized, unaligned, or doesn't actually
  start with a `PageHeader`, it silently reads garbage. For a safe copy-based read without
  strict-aliasing/alignment concerns, use `memcpy(&header, buffer, sizeof(PageHeader))`.


![](image.png)

frame evition on frames to are add on fixed frame size - LRU 
![](image_1.png)