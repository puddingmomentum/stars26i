// Copyright 2026 Robert O'Dwyer
#include "arena.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

Arena *ArenaAlloc(uint64_t size) {
  std::unique_ptr<Arena> arena = std::make_unique<Arena> malloc(sizeof(Arena));
  if (arena == NULL)
    return NULL;
  arena->arena = (uint8_t *)malloc(size);
  if (arena->arena == NULL) {
    free(arena);
    return NULL;
  }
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
  const uint64_t align = alignof(max_align_t);
  uint64_t aligned_pos = (arena->stack_alloc_pos + (align - 1)) & ~(align - 1);
  if (aligned_pos > arena->capacity || size > arena->capacity - aligned_pos) {
    return NULL;
  }
  void *result = arena->arena + aligned_pos;
  arena->stack_alloc_pos = aligned_pos + size;

  return result;
}

void ArenaRelease(Arena *arena) {
  if (arena) {
    if (arena->arena)
      free(arena->arena);
    free(arena);
  }
}

uint64_t ArenaGetPos(Arena *arena) { return arena->stack_alloc_pos; }

void ArenaSetPosBack(Arena *arena, uint64_t pos) {
  if (pos < arena->stack_alloc_pos)
    arena->stack_alloc_pos = pos;
}

void ArenaPop(Arena *arena, uint64_t size) {
  arena->stack_alloc_pos =
      size >= arena->stack_alloc_pos ? 0 : arena->stack_alloc_pos - size;
}

void ArenaClear(Arena *arena) { arena->stack_alloc_pos = 0; }
