/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stmpe811.h"
#include "menu_images.h"
#include "game_protocol.h"
#include "game_request.h"
#include "adc.h"
#include "tim.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define MENU_JOY_X_MIN 1600U
#define MENU_JOY_X_MAX 2850U

#define MENU_JOY_Y_MIN 1600U
#define MENU_JOY_Y_MAX 2450U

#define MENU_POLL_TICKS 10U
#define MENU_BUTTON_DEBOUNCE_MS 25U

#define MENU_FB_ADDR 0xD0000000UL
#define MENU_ADC_SAMPLES 128U

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

volatile uint32_t touch_task_events = 0;
volatile uint16_t touch_task_last_x = 0;
volatile uint16_t touch_task_last_y = 0;
volatile uint32_t touch_task_errors = 0;
volatile uint32_t touch_task_queue_full = 0;


volatile uint32_t menu_touch_events = 0;

volatile uint16_t menu_touch_last_x = 0;
volatile uint16_t menu_touch_last_y = 0;

/* Coordenadas horizontales */
volatile uint16_t menu_touch_horizontal_x = 0;
volatile uint16_t menu_touch_horizontal_y = 0;

volatile uint32_t menu_touch_transform_errors = 0;

volatile uint32_t menu_queue_errors = 0;

volatile uint8_t menu_touch_zona_debug = 0;

volatile uint8_t menu_pagina_actual = 1;
volatile uint8_t menu_boton_debug = 0;

/* ===== JOYSTICK ===== */

static volatile uint16_t menu_adc_samples[MENU_ADC_SAMPLES]
    __attribute__((aligned(4)));

volatile uint8_t menu_joystick_ready = 0U;
volatile uint16_t menu_joystick_x = 0U;
volatile uint16_t menu_joystick_y = 0U;

static uint8_t menu_joy_latched = 1U;

/* ===== SELECCION ===== */

volatile uint8_t menu_focus = 0U;
static const uint32_t menu_original_addr[3] =
{
    0xD0080000UL,
    0xD00B0000UL,
    0xD00E0000UL
};

/* ===== BOTON EXTERNO ===== */

static uint8_t menu_button_raw = 0U;
static uint8_t menu_button_stable = 0U;
static uint8_t menu_button_armed = 0U;
static uint32_t menu_button_since = 0U;

/* ===== BUZZER ===== */

static uint8_t menu_buzzer_ready = 0U;
static uint8_t menu_buzzer_playing = 0U;
static uint32_t menu_buzzer_until = 0U;
static uint32_t menu_buzzer_hz = 0U;

typedef struct
{
    uint16_t x0;
    uint16_t y0;
    uint16_t x1;
    uint16_t y1;
} MenuRect;

static const MenuRect menu_focus_rects[6] =
{
    {16U, 46U, 151U, 115U},
    {169U, 46U, 305U, 115U},
    {16U, 127U, 151U, 195U},
    {169U, 127U, 305U, 195U},
    {0U, 208U, 45U, 238U},
    {286U, 208U, 318U, 238U}
};

/* USER CODE END Variables */
/* Definitions for MenuTask */
osThreadId_t MenuTaskHandle;
const osThreadAttr_t MenuTask_attributes = {
  .name = "MenuTask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for TouchTask */
osThreadId_t TouchTaskHandle;
const osThreadAttr_t TouchTask_attributes = {
  .name = "TouchTask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for StorageTask */
osThreadId_t StorageTaskHandle;
const osThreadAttr_t StorageTask_attributes = {
  .name = "StorageTask",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for AudioTask */
osThreadId_t AudioTaskHandle;
const osThreadAttr_t AudioTask_attributes = {
  .name = "AudioTask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityBelowNormal,
};
/* Definitions for TouchQueue */
osMessageQueueId_t TouchQueueHandle;
const osMessageQueueAttr_t TouchQueue_attributes = {
  .name = "TouchQueue"
};
/* Definitions for StorageQueue */
osMessageQueueId_t StorageQueueHandle;
const osMessageQueueAttr_t StorageQueue_attributes = {
  .name = "StorageQueue"
};
/* Definitions for AudioQueue */
osMessageQueueId_t AudioQueueHandle;
const osMessageQueueAttr_t AudioQueue_attributes = {
  .name = "AudioQueue"
};
/* Definitions for DisplayMutex */
osMutexId_t DisplayMutexHandle;
const osMutexAttr_t DisplayMutex_attributes = {
  .name = "DisplayMutex"
};
/* Definitions for SDReadySemaphore */
osSemaphoreId_t SDReadySemaphoreHandle;
const osSemaphoreAttr_t SDReadySemaphore_attributes = {
  .name = "SDReadySemaphore"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
static uint8_t Menu_TouchDentro(
    uint16_t x, uint16_t y,
    uint16_t x_min, uint16_t y_min,
    uint16_t x_max, uint16_t y_max);
static void Menu_ControlsInit(void);
static uint8_t Menu_FocusExists(uint8_t focus);
static void Menu_FocusPixel(
    uint16_t hx,
    uint16_t hy,
    const uint16_t *source
);

static void Menu_PaintFocus(uint8_t restore);
static void Menu_DrawFocus(void);
static void Menu_SetFocus(uint8_t next);
static void Menu_MoveFocus(int8_t dx, int8_t dy);
static void Menu_PollJoystick(uint8_t allow_action);
static uint8_t Menu_PollButton(
    uint32_t *event,
    uint8_t allow_action
);
static void Menu_Beep(uint32_t frequency, uint32_t duration);
static void Menu_BuzzerUpdate(void);
static void Menu_BuzzerStop(void);
static void Menu_ChangePage(
    uint8_t next_page,
    uint8_t next_focus
);
/* USER CODE END FunctionPrototypes */

void StartMenuTask(void *argument);
void StartTouchTask(void *argument);
void StartStorageTask(void *argument);
void StartAudioTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */
  /* Create the mutex(es) */
  /* creation of DisplayMutex */
  DisplayMutexHandle = osMutexNew(&DisplayMutex_attributes);

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* Create the semaphores(s) */
  /* creation of SDReadySemaphore */
  SDReadySemaphoreHandle = osSemaphoreNew(1, 0, &SDReadySemaphore_attributes);

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of TouchQueue */
  TouchQueueHandle = osMessageQueueNew (8, sizeof(uint32_t), &TouchQueue_attributes);

  /* creation of StorageQueue */
  StorageQueueHandle = osMessageQueueNew (4, sizeof(uint32_t), &StorageQueue_attributes);

  /* creation of AudioQueue */
  AudioQueueHandle = osMessageQueueNew (8, sizeof(uint32_t), &AudioQueue_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of MenuTask */
  MenuTaskHandle = osThreadNew(StartMenuTask, NULL, &MenuTask_attributes);

  /* creation of TouchTask */
  TouchTaskHandle = osThreadNew(StartTouchTask, NULL, &TouchTask_attributes);

  /* creation of StorageTask */
  StorageTaskHandle = osThreadNew(StartStorageTask, NULL, &StorageTask_attributes);

  /* creation of AudioTask */
  AudioTaskHandle = osThreadNew(StartAudioTask, NULL, &AudioTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartMenuTask */
/**
  * @brief  Function implementing the MenuTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartMenuTask */

void StartMenuTask(void *argument)
{
    /* USER CODE BEGIN StartMenuTask */

	(void)argument;

	uint32_t touch_event = 0;

	Menu_ControlsInit();

	/* Resaltar el primer juego */
	if (osMutexAcquire(
	        DisplayMutexHandle,
	        osWaitForever) == osOK)
	{
	    Menu_DrawFocus();

	    osMutexRelease(DisplayMutexHandle);
	}

	for (;;)
    {
        /*
         * Esperar un evento de TouchQueue.
         * osWaitForever bloquea esta tarea
         * hasta recibir un mensaje.
         */
		osStatus_t status = osMessageQueueGet(
		    TouchQueueHandle,
		    &touch_event,
		    NULL,
		    MENU_POLL_TICKS
		);

		/* Actualizar sonido */
		Menu_BuzzerUpdate();

		/* Leer joystick */
		Menu_PollJoystick(status == osErrorTimeout);

		/* Leer boton externo */
		uint8_t joystick_event = Menu_PollButton(
		    &touch_event,
		    status == osErrorTimeout
		);

		/* Procesar evento tactil o confirmacion con PE3 */
		if (status == osOK || joystick_event)
        {
            /* Recuperar coordenadas X/Y */
            uint16_t x =
                (uint16_t)(touch_event & 0xFFFFU);

            uint16_t y =
                (uint16_t)((touch_event >> 16) & 0xFFFFU);


            /* Registrar coordenadas verticales originales */
            if (!joystick_event)
            {
                menu_touch_last_x = x;
                menu_touch_last_y = y;

                menu_touch_events++;
            }

            /* Convertir a coordenadas horizontales */
            if (x < 240U && y < 320U)
            {
                menu_touch_horizontal_x = y;
                menu_touch_horizontal_y = (uint16_t)(239U - x);



                /* Coordenadas horizontales */
                uint16_t hx = menu_touch_horizontal_x;
                uint16_t hy = menu_touch_horizontal_y;

                uint8_t nueva_pagina = 0U;
                menu_boton_debug = 0U;

                /* La X existe en las tres paginas */
                if (Menu_TouchDentro(hx, hy, 0, 0, 45, 45))
                {
                    menu_boton_debug = 6; // Cerrar: accion pendiente
                }


                /* ===== PAGINA 1 ===== */
                else if (menu_pagina_actual == 1U)
                {
                    if (Menu_TouchDentro(hx, hy, 16, 46, 151, 115))
                    {
                    	menu_boton_debug = 1; // Cyber Virus

                    	/* Resaltar el juego seleccionado */
                    	Menu_SetFocus(0U);

                    	/* Sonido de confirmacion */
                    	Menu_Beep(1800U, 120U);

                    	/* Permitir visualizar la seleccion */
                    	osDelay(120U);

                    	Menu_BuzzerStop();

                    	/* Ejecutar videojuego */
                    	Game_RequestLaunch(GAME_CYBER_VIRUS);
                    }

                    else if (Menu_TouchDentro(hx, hy, 169, 46, 305, 115))
                    {
                        menu_boton_debug = 2; // Beat Rush

                        /* Resaltar el juego seleccionado */
                        Menu_SetFocus(1U);

                        /* Sonido de confirmacion */
                        Menu_Beep(1800U, 120U);

                        /* Permitir visualizar la seleccion */
                        osDelay(120U);

                        Menu_BuzzerStop();

                        /* Ejecutar Beat Rush */
                        Game_RequestLaunch(GAME_02);
                    }

                    else if (Menu_TouchDentro(hx, hy, 16, 127, 151, 195))
                    {
                        menu_boton_debug = 3; // BitByBit
                        Menu_SetFocus(2U);
                        Menu_Beep(1800U, 120U);
                        osDelay(120U);
                        Menu_BuzzerStop();
                        Game_RequestLaunch(GAME_03);
                    }

                    else if (Menu_TouchDentro(hx, hy, 169, 127, 305, 195))
                    {
                        menu_boton_debug = 4; // Jump.EXE
                        Menu_SetFocus(3U);
                        Menu_Beep(1800U, 120U);
                        osDelay(120U);
                        Menu_BuzzerStop();
                        Game_RequestLaunch(GAME_04);
                    }

                    else if (Menu_TouchDentro(hx, hy, 286, 208, 318, 238))
                    {
                        nueva_pagina = 2U;
                    }
                }

                /* ===== PAGINA 2 ===== */
                else if (menu_pagina_actual == 2U)
                {
                    if (Menu_TouchDentro(hx, hy, 16, 46, 151, 115))
                    {
                        menu_boton_debug = 7; // Pop Protocol
                        Menu_SetFocus(0U);
                        Menu_Beep(1800U, 120U);
                        osDelay(120U);
                        Menu_BuzzerStop();
                        Game_RequestLaunch(GAME_05);
                    }

                    else if (Menu_TouchDentro(hx, hy, 169, 46, 305, 115))
                    {
                        menu_boton_debug = 8; // TicDogCat
                        Menu_SetFocus(1U);
                        Menu_Beep(1800U, 120U);
                        osDelay(120U);
                        Menu_BuzzerStop();
                        Game_RequestLaunch(GAME_06);
                    }

                    else if (Menu_TouchDentro(hx, hy, 16, 127, 151, 195))
                    {
                        menu_boton_debug = 9; // Run404
                        Menu_SetFocus(2U);
                        Menu_Beep(1800U, 120U);
                        osDelay(120U);
                        Menu_BuzzerStop();
                        Game_RequestLaunch(GAME_07);
                    }

                    else if (Menu_TouchDentro(hx, hy, 169, 127, 305, 195))
                    {
                        menu_boton_debug = 10; // DataWorm
                        Menu_SetFocus(3U);
                        Menu_Beep(1800U, 120U);
                        osDelay(120U);
                        Menu_BuzzerStop();
                        Game_RequestLaunch(GAME_08);
                    }

                    else if (Menu_TouchDentro(hx, hy, 0, 208, 45, 238))
                    {
                        nueva_pagina = 1U;
                    }

                    else if (Menu_TouchDentro(hx, hy, 286, 208, 318, 238))
                    {
                        nueva_pagina = 3U;
                    }
                }

                /* ===== PAGINA 3 ===== */
                else if (menu_pagina_actual == 3U)
                {
                    if (Menu_TouchDentro(hx, hy, 16, 46, 151, 115))
                    {
                        menu_boton_debug = 11; // PixelRally
                        Menu_SetFocus(0U);
                        Menu_Beep(1800U, 120U);
                        osDelay(120U);
                        Menu_BuzzerStop();
                        Game_RequestLaunch(GAME_09);
                    }

                    else if (Menu_TouchDentro(hx, hy, 169, 46, 305, 115))
                    {
                        menu_boton_debug = 12; // GlitchGalaxy
                        Menu_SetFocus(1U);
                        Menu_Beep(1800U, 120U);
                        osDelay(120U);
                        Menu_BuzzerStop();
                        Game_RequestLaunch(GAME_10);
                    }

                    else if (Menu_TouchDentro(hx, hy, 0, 208, 45, 238))
                    {
                        nueva_pagina = 2U;
                    }
                }

                /* ===== CAMBIO REAL DE IMAGEN ===== */
                if (nueva_pagina != 0U &&
                    nueva_pagina != menu_pagina_actual)
                {

                    if (osMutexAcquire(DisplayMutexHandle, osWaitForever) == osOK)
                    {
                    	if (MenuImages_Show(nueva_pagina) == 1U)
                    	{
                    	    menu_pagina_actual = nueva_pagina;

                    	    /* Seleccionar primer juego de la pagina */
                    	    menu_focus = 0U;

                    	    Menu_DrawFocus();

                    	    /* Sonido de cambio de pagina */
                    	    Menu_Beep(1200U, 65U);
                    	}

                        osMutexRelease(DisplayMutexHandle);
                    }
                }
                else if (menu_boton_debug != 0U)
                {
                    for (uint8_t i = 0U; i < 4U; i++)
                    {
                        const MenuRect *r = &menu_focus_rects[i];

                        if (Menu_FocusExists(i) &&
                            Menu_TouchDentro(
                                hx, hy,
                                r->x0, r->y0,
                                r->x1, r->y1))
                        {
                            Menu_SetFocus(i);

                            Menu_Beep(1800U, 90U);

                            break;
                        }
                    }
                }

            }
            else
            {
                menu_touch_transform_errors++;
                menu_touch_zona_debug = 0;
            }

        }
		else if (status != osErrorTimeout)
		{
		    menu_queue_errors++;
		}
    }

    /* USER CODE END StartMenuTask */
}


/* USER CODE BEGIN Header_StartTouchTask */
/**
* @brief Function implementing the TouchTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTouchTask */

void StartTouchTask(void *argument)
{
    /* USER CODE BEGIN StartTouchTask */

    (void)argument;

    uint8_t event_sent = 0;

    for (;;)
    {
        uint8_t pressed = 0;

        /* Comprobar si hay un dedo sobre la pantalla */
        if (STMPE811_IsTouched(&pressed) != HAL_OK)
        {
            touch_task_errors++;
            osDelay(5);
            continue;
        }

        if (!pressed)
        {
            /* Permitir un nuevo evento al soltar el dedo */
            event_sent = 0;
        }
        else
        {
            uint16_t x = 0;
            uint16_t y = 0;
            uint8_t valid = 0;

            /* Obtener coordenadas calibradas */
            if (STMPE811_ReadPixel(&x, &y, &valid) != HAL_OK)
            {
                touch_task_errors++;
            }
            else if (valid && !event_sent)
            {
                /*
                 * Empaquetar las coordenadas en 32 bits:
                 *
                 * Bits  0-15: X
                 * Bits 16-31: Y
                 */
                uint32_t touch_event =
                    ((uint32_t)y << 16) | (uint32_t)x;

                /* Enviar evento a TouchQueue */
                osStatus_t status = osMessageQueuePut(
                    TouchQueueHandle,
                    &touch_event,
                    0,
                    0
                );

                if (status == osOK)
                {
                    touch_task_last_x = x;
                    touch_task_last_y = y;
                    touch_task_events++;
                }
                else
                {
                    touch_task_queue_full++;
                }

                /* Un evento por pulsación */
                event_sent = 1;
            }
        }

        /* Ceder tiempo a las demás tareas */
        osDelay(5);
    }

    /* USER CODE END StartTouchTask */
}


/* USER CODE BEGIN Header_StartStorageTask */
/**
* @brief Function implementing the StorageTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartStorageTask */
void StartStorageTask(void *argument)
{
  /* USER CODE BEGIN StartStorageTask */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartStorageTask */
}

/* USER CODE BEGIN Header_StartAudioTask */
/**
* @brief Function implementing the AudioTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartAudioTask */
void StartAudioTask(void *argument)
{
  /* USER CODE BEGIN StartAudioTask */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartAudioTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
static uint8_t Menu_TouchDentro(
    uint16_t x, uint16_t y,
    uint16_t x_min, uint16_t y_min,
    uint16_t x_max, uint16_t y_max)
{
    return (x >= x_min && x < x_max &&
            y >= y_min && y < y_max) ? 1U : 0U;
}
static void Menu_ControlsInit(void)
{
    /* Inicializar muestras del joystick */
    for (uint32_t i = 0U; i < MENU_ADC_SAMPLES; i++)
    {
        menu_adc_samples[i] = 2048U;
    }

    /* Iniciar ADC con DMA circular */
    if (HAL_ADC_Start_DMA(
            &hadc1,
            (uint32_t *)(uintptr_t)menu_adc_samples,
            MENU_ADC_SAMPLES) == HAL_OK)
    {
        /* Evitar interrupciones periodicas innecesarias */
        __HAL_DMA_DISABLE_IT(
            hadc1.DMA_Handle,
            DMA_IT_HT | DMA_IT_TC
        );

        menu_joystick_ready = 1U;
    }

    /* Inicializar boton externo PE3 */
    menu_button_raw = (
        HAL_GPIO_ReadPin(
            GAME_BTN_GPIO_Port,
            GAME_BTN_Pin
        ) == GPIO_PIN_RESET
    );

    menu_button_stable = menu_button_raw;
    menu_button_armed = !menu_button_raw;
    menu_button_since = HAL_GetTick();
    /* ===== INICIALIZAR BUZZER ===== */

    RCC_ClkInitTypeDef clocks = {0};
    uint32_t latency;

    HAL_RCC_GetClockConfig(&clocks, &latency);

    menu_buzzer_hz = HAL_RCC_GetPCLK1Freq();

    if (clocks.APB1CLKDivider != RCC_HCLK_DIV1)
    {
        menu_buzzer_hz *= 2U;
    }

    menu_buzzer_hz /= (htim3.Init.Prescaler + 1U);

    /* Iniciar PWM sin sonido */
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, 0U);

    htim3.Instance->EGR = TIM_EGR_UG;

    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3) == HAL_OK)
    {
        menu_buzzer_ready = 1U;
    }
}
static uint8_t Menu_FocusExists(uint8_t focus)
{
    /* Primeros dos juegos: todas las paginas */
    if (focus < 2U)
        return 1U;

    /* Tercer y cuarto juego: paginas 1 y 2 */
    if (focus < 4U)
        return menu_pagina_actual < 3U;

    /* Flecha anterior */
    if (focus == 4U)
        return menu_pagina_actual > 1U;

    /* Flecha siguiente */
    if (focus == 5U)
        return menu_pagina_actual < 3U;

    return 0U;
}
static void Menu_FocusPixel(
    uint16_t hx,
    uint16_t hy,
    const uint16_t *source)
{
    volatile uint16_t *fb =
        (volatile uint16_t *)(uintptr_t)MENU_FB_ADDR;

    if (hx < 320U && hy < 240U)
    {
        uint32_t index =
            (uint32_t)hx * 240U + (239U - hy);

        if (source != NULL)
        {
            /* Restaurar pixel original */
            fb[index] = source[index];
        }
        else
        {
            /* Dibujar pixel blanco */
            fb[index] = 0xFFFFU;
        }
    }
}
static void Menu_PaintFocus(uint8_t restore)
{
    if (!MenuImages_IsLoaded(menu_pagina_actual) ||
        !Menu_FocusExists(menu_focus))
    {
        return;
    }

    const MenuRect *r = &menu_focus_rects[menu_focus];

    const uint16_t *source = NULL;

    if (restore)
    {
        source = (const uint16_t *)(uintptr_t)
            menu_original_addr[menu_pagina_actual - 1U];
    }

    /* Marco de dos pixeles de grosor */
    for (uint16_t t = 0U; t < 2U; t++)
    {
        /* Bordes horizontales */
        for (uint16_t x = r->x0 + t;
             x < r->x1 - t;
             x++)
        {
            Menu_FocusPixel(x, r->y0 + t, source);

            Menu_FocusPixel(
                x, r->y1 - 1U - t, source);
        }

        /* Bordes verticales */
        for (uint16_t y = r->y0 + t;
             y < r->y1 - t;
             y++)
        {
            Menu_FocusPixel(r->x0 + t, y, source);

            Menu_FocusPixel(
                r->x1 - 1U - t, y, source);
        }
    }

    __DSB();
}

static void Menu_DrawFocus(void)
{
    Menu_PaintFocus(0U);
}
static void Menu_SetFocus(uint8_t next)
{
    if (next == menu_focus ||
        !Menu_FocusExists(next) ||
        !MenuImages_IsLoaded(menu_pagina_actual))
    {
        return;
    }

    if (osMutexAcquire(
            DisplayMutexHandle,
            osWaitForever) == osOK)
    {
        /* Borrar solamente el marco anterior */
        Menu_PaintFocus(1U);

        /* Actualizar seleccion */
        menu_focus = next;

        /* Dibujar nuevo marco */
        Menu_DrawFocus();

        /* Sonido de navegacion */
        Menu_Beep(1200U, 65U);

        osMutexRelease(DisplayMutexHandle);
    }
}

static void Menu_MoveFocus(int8_t dx, int8_t dy)
{
    uint8_t row = menu_focus / 2U;
    uint8_t col = menu_focus % 2U;
    uint8_t next = menu_focus;

    /* Movimiento horizontal */
    if (dx != 0)
    {
    	/* Avanzar a la siguiente pagina */
    	if (dx > 0 &&
    	    col == 1U &&
    	    row < 2U &&
    	    menu_pagina_actual < 3U)
    	{
    	    Menu_ChangePage(menu_pagina_actual + 1U, 0U);
    	    return;
    	}

    	/* Regresar a la pagina anterior */
    	if (dx < 0 &&
    	    col == 0U &&
    	    row < 2U &&
    	    menu_pagina_actual > 1U)
    	{
    	    Menu_ChangePage(menu_pagina_actual - 1U, 1U);
    	    return;
    	}

        int8_t c = (int8_t)col + dx;

        if (c >= 0 && c <= 1)
        {
            next = (uint8_t)(row * 2U + (uint8_t)c);
        }
    }

    /* Movimiento hacia arriba */
    else if (dy < 0)
    {
        if (row == 2U)
        {
            next = (menu_pagina_actual == 3U)
                ? col
                : (uint8_t)(2U + col);
        }
        else if (row == 1U)
        {
            next = col;
        }
    }

    /* Movimiento hacia abajo */
    else if (dy > 0)
    {
        if (row == 0U && menu_pagina_actual < 3U)
        {
            next = (uint8_t)(2U + col);
        }
        else if (row < 2U)
        {
            next = (uint8_t)(4U + col);

            /* Buscar la flecha disponible */
            if (!Menu_FocusExists(next))
            {
                next = (uint8_t)(4U + (1U - col));
            }
        }
    }

    Menu_SetFocus(next);
}
static void Menu_PollJoystick(uint8_t allow_action)
{
    static uint8_t center_tracking = 0U;
    static uint32_t center_since = 0U;

    if (!menu_joystick_ready ||
        HAL_ADC_GetError(&hadc1) != HAL_ADC_ERROR_NONE)
    {
        return;
    }

    /* Promediar muestras del DMA */
    uint32_t sum_x = 0U;
    uint32_t sum_y = 0U;

    for (uint32_t i = 0U; i < MENU_ADC_SAMPLES; i += 2U)
    {
        sum_x += menu_adc_samples[i];
        sum_y += menu_adc_samples[i + 1U];
    }

    menu_joystick_x = sum_x / (MENU_ADC_SAMPLES / 2U);
    menu_joystick_y = sum_y / (MENU_ADC_SAMPLES / 2U);

    int8_t dx =
        (menu_joystick_x < MENU_JOY_X_MIN) ? -1 :
        (menu_joystick_x > MENU_JOY_X_MAX) ? 1 : 0;

    int8_t dy =
        (menu_joystick_y < MENU_JOY_Y_MIN) ? -1 :
        (menu_joystick_y > MENU_JOY_Y_MAX) ? 1 : 0;

    /* Exigir una posicion central estable */
    if (dx == 0 && dy == 0)
    {
        if (!center_tracking)
        {
            center_tracking = 1U;
            center_since = HAL_GetTick();
        }

        if ((HAL_GetTick() - center_since) >= 25U)
        {
            menu_joy_latched = 0U;
        }

        return;
    }

    center_tracking = 0U;

    if (!allow_action)
    {
        menu_joy_latched = 1U;
        return;
    }

    /* Una accion por movimiento */
    if (!menu_joy_latched)
    {
        menu_joy_latched = 1U;

        Menu_MoveFocus(dx, dx ? 0 : dy);
    }
}
static uint8_t Menu_PollButton(
    uint32_t *event,
    uint8_t allow_action)
{
    uint32_t now = HAL_GetTick();

    uint8_t raw = (
        HAL_GPIO_ReadPin(
            GAME_BTN_GPIO_Port,
            GAME_BTN_Pin
        ) == GPIO_PIN_RESET
    );

    /* Detectar cambio de estado */
    if (raw != menu_button_raw)
    {
        menu_button_raw = raw;
        menu_button_since = now;
    }

    /* Antirrebote sin bloquear las tareas */
    if (raw != menu_button_stable &&
        (now - menu_button_since) >=
        MENU_BUTTON_DEBOUNCE_MS)
    {
        menu_button_stable = raw;

        /* Permitir otra pulsacion al soltar */
        if (!raw)
        {
            menu_button_armed = 1U;
        }
        else if (menu_button_armed)
        {
            menu_button_armed = 0U;

            if (allow_action &&
                Menu_FocusExists(menu_focus))
            {
                const MenuRect *r =
                    &menu_focus_rects[menu_focus];

                /* Centro de la opcion seleccionada */
                uint16_t hx =
                    (r->x0 + r->x1) / 2U;

                uint16_t hy =
                    (r->y0 + r->y1) / 2U;

                /* Generar evento equivalente al touch */
                *event = ((uint32_t)hx << 16) |
                         (uint32_t)(239U - hy);

                return 1U;
            }
        }
    }

    return 0U;
}
static void Menu_BuzzerStop(void)
{
    if (!menu_buzzer_ready)
        return;

    __HAL_TIM_SET_COMPARE(
        &htim3,
        TIM_CHANNEL_3,
        0U
    );

    htim3.Instance->EGR = TIM_EGR_UG;

    menu_buzzer_playing = 0U;
}
static void Menu_Beep(
    uint32_t frequency,
    uint32_t duration)
{
    if (!menu_buzzer_ready || frequency == 0U)
        return;

    uint32_t period = menu_buzzer_hz / frequency;

    if (period < 2U || period > 65536U)
        return;

    __HAL_TIM_SET_AUTORELOAD(
        &htim3,
        period - 1U
    );

    __HAL_TIM_SET_COMPARE(
        &htim3,
        TIM_CHANNEL_3,
        period / 2U
    );

    htim3.Instance->EGR = TIM_EGR_UG;

    menu_buzzer_until = HAL_GetTick() + duration;

    menu_buzzer_playing = 1U;
}
static void Menu_BuzzerUpdate(void)
{
    if (menu_buzzer_playing &&
        (int32_t)(HAL_GetTick() - menu_buzzer_until) >= 0)
    {
        Menu_BuzzerStop();
    }
}
static void Menu_ChangePage(
    uint8_t next_page,
    uint8_t next_focus)
{
    if (next_page < 1U ||
        next_page > 3U ||
        next_page == menu_pagina_actual)
    {
        return;
    }

    if (osMutexAcquire(
            DisplayMutexHandle,
            osWaitForever) == osOK)
    {
        if (MenuImages_Show(next_page) == 1U)
        {
            menu_pagina_actual = next_page;

            menu_focus = next_focus;

            Menu_DrawFocus();

            Menu_Beep(1200U, 65U);
        }

        osMutexRelease(DisplayMutexHandle);
    }
}
/* USER CODE END Application */

