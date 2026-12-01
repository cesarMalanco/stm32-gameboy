#ifndef TIC_RULES_H
#define TIC_RULES_H
#include <stdint.h>
#define TIC_EMPTY 0U
#define TIC_CAT 1U
#define TIC_DOG 2U
#define TIC_DRAW 3U
/* Return 0 for ongoing, 1/2 for winner, 3 for draw. */
uint8_t Tic_Result(const uint8_t board[9], uint16_t *win_mask);
#endif
