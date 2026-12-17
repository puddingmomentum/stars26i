// Copyright 2026 Robert O'Dwyer
#include "arena.h"
#include <stddef.h>
#include <string.h>

std::unique_ptr<Arena> ArenaAlloc(uint64_t size) {
  std::unique_ptr<Arena> arena = std::make_unique<Arena>();
  arena->arena = std::make_unique<uint8_t[]>(size);
  arena->stack_alloc_pos = 0;
  arena->restore_stack_alloc_pos = 0;
  arena->capacity = size;
  arena->peek_pos = 0;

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
  void *result = arena->arena.get() + aligned_pos;
  arena->stack_alloc_pos = aligned_pos + size;

  if (arena->stack_alloc_pos > arena->peek_pos)
    arena->peek_pos = arena->stack_alloc_pos;

  return result;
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
