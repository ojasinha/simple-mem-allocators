# Simple Memory Allocators Implementation

Just a simple memory allocator using C. Created by following this [tutorial](https://arjunsreedharan.org/post/148675821737/memory-allocators-101-write-a-simple-memory).

Implements `malloc()`, `free()`, `calloc()` and `realloc()`.

## Usage
I have created a simple main.c file for testing the implementation. Compile using

```bash
gcc -o main main.c memalloc.c
```

then just execute

```bash
./main
```