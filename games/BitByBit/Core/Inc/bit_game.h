#ifndef BIT_GAME_H
#define BIT_GAME_H
#include <stdint.h>
#define BIT_MAX 64
#define BIT_NONE 255U
typedef enum {BIT_READY,BIT_SHOW_ON,BIT_SHOW_OFF,BIT_INPUT,BIT_FEEDBACK,BIT_ROUND_OK,BIT_OVER,BIT_WIN} BitPhase;
typedef enum {BIT_SILENT,BIT_NOTE,BIT_CORRECT,BIT_WRONG,BIT_FINISHED} BitEvent;
typedef struct { uint8_t sequence[BIT_MAX], length, pos, completed, lit, phase; uint32_t deadline, rng; } BitGame;
void Bit_Init(BitGame *g,uint32_t seed,uint32_t now);
BitEvent Bit_Step(BitGame *g,uint32_t now,uint8_t key);
uint16_t Bit_NoteMs(const BitGame *g);
#endif
