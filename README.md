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