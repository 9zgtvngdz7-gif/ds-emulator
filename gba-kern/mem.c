/* This Source Code Form is subject to the terms of the MPL 2.0. */
#include <mgba-util/common.h>
#include <mgba-util/memory.h>
void* anonymousMemoryMap(size_t size) { return calloc(1, size); }
void mappedMemoryFree(void* memory, size_t size) { (void) size; free(memory); }
