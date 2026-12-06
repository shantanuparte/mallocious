# Mallocious (memtrace)
 
## A Simple Memory Leak Tracker in C
 
A single .h file you can add in you project

## Features
 
- Single header file, just use `memtrace.h` in your project
- Leak repost at end with the file and line where each leak was allocated
- Canaries to catch buffer overflow and underflow
- Detects double free and invalid free
- Memory stats (total allocations, frees, current bytes and peak bytes)
- Can check double free 
- Only uses the standard library, no dependencies
 
## Installation

Download offcourse (╥﹏╥)
 
Cause i didn't had anything to write in my readme here is git clone command cause why not
```
git clone https://github.com/shantanuparte/mallocious.git
```
 
Get `memtrace.h` into your project, that's it.
 
## Usage
 
In exactly ONE `.c`(main logic one) file define the implementation before including the header
 
```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
 
#define MEMTRACE_IMPLEMENTATION
#include "memtrace.h"
```
 
In other `.c` files just do `#include "memtrace.h"`
 
Include it AFTER the standard headers, because it replaces `malloc` and friends with macros and you don't want it touching stdlib.
 
Then use `malloc`, `calloc`, `realloc` and `free` like normal. The leak report prints on its own when the program exits.
 
like here is a example: 
```c
char *p = malloc(100);   
```
 
```
 Memory Leak Report
 
Leaked 100 bytes at address 0x37ab9430 (allocated at main.c:31)
```
 
## How it works
 
Every allocation gets 16 bytes of `0xDD` before and after the memory you asked for. The tracker gives you the pointer in the middle and keeps a linked list of all live allocations. When you `free`, it checks both canaries, if any byte changed you wrote out of bounds. Also it maintins a pts of freed pointers and like check for double free uses. 
 
## Limitations

- Not thread-safe, so don't expect it to work properly with multiple threads cause i ain't a genius. 
- `free` is O(n) since it has to walk through the linked list to find the allocation.
- Uses `void *` arithmetic in `canary_alloc`, so it requires GCC or Clang.
- It's not perfect and there's it's wasn't meant to be like this at first place lol. though good leaning exprience
 
## License
 
I'm using the MIT License, so feel free to use and modify this project.
 


