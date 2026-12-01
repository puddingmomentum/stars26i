#ifndef ARENA_H
#define ARENA_H

#include <inttypes.h>

typedef struct Arena {
  uint8_t *arena;
  uint64_t stack_alloc_pos;
  uint64_t restore_stack_alloc_pos;
  uint64_t capacity;
} Arena;

Arena *ArenaAlloc(uint64_t size);
void ArenaRelease(Arena *arena);
void *ArenaPush(Arena *arena, uint64_t size);
void *ArenaPushZero(Arena *arena, uint64_t size);

#define PushArray(arena, type, count)                                          \
  (type *)ArenaPush((arena), sizeof(type) * (count))
#define PushStruct(arena, type) PushArray((arena), type, 1)

void ArenaPop(Arena *arena, uint64_t size);
uint64_t ArenaGetPos(Arena *arena);

void ArenaSetPosBack(Arena *arena, uint64_t pos);
void ArenaClear(Arena *arena);

#endif // ARENA_H
