#include "tic_rules.h"
uint8_t Tic_Result(const uint8_t board[9], uint16_t *win_mask)
{
    static const uint8_t lines[8][3] = {
        {0,1,2},{3,4,5},{6,7,8},{0,3,6},
        {1,4,7},{2,5,8},{0,4,8},{2,4,6}
    };
    *win_mask = 0U;
    uint8_t winner = TIC_EMPTY;
    for (unsigned i=0; i<8; i++) {
        uint8_t a=lines[i][0], b=lines[i][1], c=lines[i][2];
        if (board[a] != TIC_EMPTY && board[a]==board[b] && board[a]==board[c]) {
            winner=board[a];
            *win_mask |= (uint16_t)((1U<<a)|(1U<<b)|(1U<<c));
        }
    }
    if (winner) return winner;
    for (unsigned i=0; i<9; i++) if (!board[i]) return TIC_EMPTY;
    return TIC_DRAW;
}
