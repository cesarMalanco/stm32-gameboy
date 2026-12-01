
#include "main.h"
#include "game_protocol.h"
#include "game_request.h"

void Game_RequestLaunch(uint32_t game_id)
{
    /* Validar el identificador del videojuego */
    if (game_id < GAME_01 || game_id > GAME_10)
    {
        return;
    }

    /* Habilitar acceso a los registros de respaldo */
    __HAL_RCC_PWR_CLK_ENABLE();

    PWR->CR |= PWR_CR_DBP;
    (void)PWR->CR;

    /* Guardar el numero del videojuego solicitado */
    RTC->BKP0R = 0U;
    RTC->BKP1R = game_id;

    /* Marcar la solicitud como valida */
    RTC->BKP0R = GAME_REQUEST_MAGIC;

    __DSB();

    /* Reiniciar solo si la solicitud se guardo correctamente */
    if (RTC->BKP0R == GAME_REQUEST_MAGIC &&
        RTC->BKP1R == game_id)
    {
        NVIC_SystemReset();
    }
}
