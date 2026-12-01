// Copyright 2026 Robert O'Dwyer
#include "arena.h"
#include <stdlib.h>
#include <string.h>

Arena *ArenaAlloc(uint64_t size) {
  Arena *arena = (Arena *)malloc(sizeof(Arena));
  arena->arena = (uint8_t *)malloc(size);
  arena->stack_alloc_pos = 0;
  arena->restore_stack_alloc_pos = 0;
  arena->capacity = size;

  return arena;
}

void *ArenaPushZero(Arena *arena, uint64_t size) {
  void *result = ArenaPush(arena, size);

  if (!result) {
    return NULL;
  }

  memset(result, 0, size);

  return result;
}

void *ArenaPush(Arena *arena, uint64_t size) {
  void *result = arena->arena + arena->stack_alloc_pos;
  arena->stack_alloc_pos += size;

  return result;
}
