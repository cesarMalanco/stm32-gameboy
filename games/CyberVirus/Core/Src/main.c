/* USER CODE BEGIN Header */
/**
 * *****************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 * *****************************************************************************
 * @attention
 * 
 * Copyright (c) 2026 STMicroelectronics.
 * All rights reserved.
 * 
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 * 
 * *****************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "robot_sprite.h"
#include "bg_principal_320x240.h"
#include "virus_normal_sprite.h"
#include "virus_rapido_sprite.h"
#include "hacker_sprite.h"
#include "fragment_1_sprite.h"
#include "fragment_2_sprite.h"
#include "battery_sprite.h"
#include "cover_320x240.h"
#include "instructions_320x240.h"
#include "gameover_320x240.h"
#include "win_320x240.h"
#include "mode_select_320x240.h"
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */


typedef enum
{
    GAME_STATE_COVER,
    GAME_STATE_INSTRUCTIONS,
    GAME_STATE_MODE_SELECT,
    GAME_STATE_PLAYING,
    GAME_STATE_GAMEOVER,
    GAME_STATE_WIN
} GameState;



typedef enum
{
    GAME_MODE_NONE = 0,
    GAME_MODE_TOUCH_ONLY = 1,
    GAME_MODE_TOUCH_JOYSTICK = 2
} GameMode;


typedef struct
{
    int16_t x;
    int16_t y;
    uint16_t width;
    uint16_t height;
} Player;

typedef enum
{
    ENEMY_NORMAL,
    ENEMY_FAST,
    ENEMY_HACKER,
    ENEMY_FRAGMENT_1,
    ENEMY_FRAGMENT_2
} EnemyType;

typedef struct
{
    int16_t x;
    int16_t y;
    uint16_t width;
    uint16_t height;
    uint8_t active;
    uint8_t hp;
    uint8_t speed;
    EnemyType type;
    uint32_t fastUntil;
} Enemy;

typedef struct
{
    int16_t x;
    int16_t y;
    uint16_t width;
    uint16_t height;
    uint8_t active;
} Battery;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define IMG_ROWS 320
#define IMG_COLUMNS 240
#define IMG_TOTAL_BUF32 IMG_ROWS * IMG_COLUMNS / 2
#define IMG_TOTAL_BUF16 IMG_ROWS*IMG_COLUMNS
#define JOY_X_MIN       1600
#define JOY_X_MAX       2450
#define JOY_Y_MIN       2000
#define JOY_Y_MAX       2850
#define PLAYER_SPEED    8
#define TOUCH_HIT_MARGIN 5
#define MAX_REGULAR_ENEMIES 7
#define MAX_ENEMIES 9
#define ENEMY_SPAWN_INTERVAL 1200
#define MAX_LIVES 3
#define DAMAGE_INVULNERABILITY 1000
#define GAME_DURATION_SECONDS 300
#define BATTERY_WIDTH BATTERY_SPRITE_WIDTH
#define BATTERY_HEIGHT BATTERY_SPRITE_HEIGHT
#define BATTERY_SPAWN_INTERVAL 15000

#define SHIELD_DURATION_MS 2000U
#define SHIELD_COOLDOWN_MS 12000U

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

I2C_HandleTypeDef hi2c3;

SPI_HandleTypeDef hspi5;

TIM_HandleTypeDef htim3;

SDRAM_HandleTypeDef hsdram2;

/* USER CODE BEGIN PV */
uint8_t gameOverTouchReleased = 0;
GameState gameState = GAME_STATE_COVER;
GameMode gameMode = GAME_MODE_NONE;
Player player =
{
    .x = 146,
    .y = 106,
    .width = 28,
    .height = 28
};

Enemy enemies[MAX_ENEMIES] = {0};
uint32_t lastEnemySpawn = 0;
uint32_t joystickX = 0;
uint32_t joystickY = 0;
uint8_t lives = MAX_LIVES;
uint32_t playerInvulnerableUntil = 0;

uint32_t lastShieldActivation = 0U;
uint8_t shieldHasBeenUsed = 0U;
uint8_t shieldButtonWasPressed = 0U;

uint8_t touchConsumed = 0;
Battery battery = {0};
uint32_t lastBatterySpawn = 0;
uint32_t gameStartTime = 0;
/* Selector: 0 = touch, 1 = touch + joystick */
static uint8_t selectedMode = 0U;
static uint8_t modeJoyLatched = 1U;
static uint8_t modeButtonWasPressed = 0U;
/* Buzzer pasivo: PC8, TIM3_CH3 */
static uint8_t buzzerReady = 0U;
static uint8_t buzzerPlaying = 0U;
static uint32_t buzzerUntil = 0U;
static uint32_t buzzerCounterHz = 0U;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C3_Init(void);
static void MX_SPI5_Init(void);
static void MX_FMC_Init(void);
static void MX_TIM3_Init(void);
static void MX_ADC1_Init(void);
/* USER CODE BEGIN PFP */
void DrawCover(void);
void DrawInstructions(void);
void DrawModeSelect(void);
static void UpdateModeSelect(void);
static uint8_t ReadModeJoystick(uint32_t *vertical);
static void Buzzer_Init(void);
static void Buzzer_Play(uint32_t frequency, uint32_t duration);
static void Buzzer_Update(void);
static void Buzzer_Stop(void);
void DrawGameScreen(void);
void DrawGameOver(void);
void DrawWin(void);
void WaitTouchRelease(void);
void ResetGame(void);
void DrawRobotSprite(int16_t x, int16_t y);
void DrawNormalVirusSprite(int16_t x, int16_t y);
void UpdateNormalEnemy(Enemy *enemy);
uint32_t SimpleRandom(void);
void SpawnNormalEnemy(Enemy *enemy);
void CheckEnemyTouch(Enemy *enemy);
void TrySpawnEnemy(void);
void CheckPlayerEnemyCollision(void);
void DrawFastVirusSprite(int16_t x, int16_t y);
void DrawHackerSprite(int16_t x, int16_t y);
void DrawFragment1Sprite(int16_t x, int16_t y);
void DrawFragment2Sprite(int16_t x, int16_t y);
void SpawnHackerFragments(int16_t x, int16_t y);
void SpawnBattery(void);
void DrawBattery(int16_t x, int16_t y);
void CheckBatteryCollision(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
#include "lcd_Touch_F4DISCO.c"
static volatile uint32_t frame_buffer[IMG_TOTAL_BUF32];
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
	/* Tabla de interrupciones de Cyber Virus */
	  SCB->VTOR = 0x08100000U;

	  /* Asegurar que el cambio sea efectivo */
	  __DSB();
	  __ISB();

	  /* Habilitar interrupciones */
	  __enable_irq();
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C3_Init();
  MX_SPI5_Init();
  MX_FMC_Init();
  MX_TIM3_Init();
  MX_ADC1_Init();
  /* USER CODE BEGIN 2 */
    Buzzer_Init();
    LCD_ILI9341_Init(&hspi5);
    LCD_ILI9341_Rotate(LCD_ILI9341_Orientation_Landscape_2);
    if (TP_Config() != 0)
    {
        LCD_ILI9341_Fill(ILI9341_COLOR_RED);
        while (1)
        {
        }
    }
    DrawCover();
    uint8_t menuButtonRaw =
        (HAL_GPIO_ReadPin(GAME_BTN_GPIO_Port,
                          GAME_BTN_Pin) == GPIO_PIN_RESET);

    uint8_t menuButtonStable = menuButtonRaw;

    uint32_t menuButtonSince = HAL_GetTick();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

    while (1)
    {
        Buzzer_Update();
        /* Boton USER (PA0): regresar al menu principal */
        if (HAL_GPIO_ReadPin(MENU_BTN_GPIO_Port,
                             MENU_BTN_Pin) == GPIO_PIN_SET)
        {
            HAL_Delay(30);  /* Antirrebote */

            if (HAL_GPIO_ReadPin(MENU_BTN_GPIO_Port,
                                 MENU_BTN_Pin) == GPIO_PIN_SET)
            {
                Buzzer_Stop();
                NVIC_SystemReset();
            }
        }

        TP_GetState();

        /* Detectar pulsacion del boton externo */
        uint32_t buttonNow = HAL_GetTick();

        uint8_t buttonRaw =
            (HAL_GPIO_ReadPin(GAME_BTN_GPIO_Port,
                              GAME_BTN_Pin) == GPIO_PIN_RESET);

        uint8_t menuButtonPressed = 0U;

        if (buttonRaw != menuButtonRaw)
        {
            menuButtonRaw = buttonRaw;
            menuButtonSince = buttonNow;
        }

        /* Antirrebote de 25 ms */
        if (menuButtonRaw != menuButtonStable &&
            (buttonNow - menuButtonSince) >= 25U)
        {
            menuButtonStable = menuButtonRaw;

            if (menuButtonStable)
            {
                menuButtonPressed = 1U;
            }
        }

        /* Cover -> instructions */
        if ((gameState == GAME_STATE_COVER) &&
            (menuButtonPressed ||
                (TP_State.TouchDetected &&
                 TP_State.X > 1 &&
                 TP_State.X < 238 &&
                 TP_State.Y > 1 &&
                 TP_State.Y < 318)))
        {
            gameState = GAME_STATE_INSTRUCTIONS;
            DrawInstructions();
            WaitTouchRelease();
        }


        /* Instructions -> Mode selection */
        else if ((gameState == GAME_STATE_INSTRUCTIONS) &&
                 (menuButtonPressed ||
                     (TP_State.TouchDetected &&
                      TP_State.X > 1 &&
                      TP_State.X < 238 &&
                      TP_State.Y > 1 &&
                      TP_State.Y < 318)))
        {
            gameMode = GAME_MODE_NONE;
            gameState = GAME_STATE_MODE_SELECT;
            selectedMode = 0U;
            modeJoyLatched = 1U; /* Primero exigir centro */
            modeButtonWasPressed = (HAL_GPIO_ReadPin(GAME_BTN_GPIO_Port,
                                   GAME_BTN_Pin) == GPIO_PIN_RESET);
            DrawModeSelect();
            WaitTouchRelease();
        }

        /* Mode selection: touch, joystick vertical, boton PE3 */
        else if (gameState == GAME_STATE_MODE_SELECT)
        {
            UpdateModeSelect();
        }

        else if (gameState == GAME_STATE_PLAYING)
        {

        	/* Escudo cibernetico: disponible solo en Modo 2 */
        	if (gameMode == GAME_MODE_TOUCH_JOYSTICK)
        	{
        	    uint32_t now = HAL_GetTick();

        	    uint8_t shieldButtonPressed =
        	        (HAL_GPIO_ReadPin(GAME_BTN_GPIO_Port,
        	                          GAME_BTN_Pin) == GPIO_PIN_RESET);

        	    /* Activar solo con una nueva pulsacion */
        	    if (shieldButtonPressed && !shieldButtonWasPressed)
        	    {
        	        if (!shieldHasBeenUsed ||
        	            (uint32_t)(now - lastShieldActivation) >=
        	                SHIELD_COOLDOWN_MS)
        	        {
        	            playerInvulnerableUntil =
        	                now + SHIELD_DURATION_MS;

        	            lastShieldActivation = now;
        	            shieldHasBeenUsed = 1U;
                    Buzzer_Play(1500U, 100U);
        	        }
        	    }


                shieldButtonWasPressed = shieldButtonPressed;

                /* Iniciar lectura del joystick en Modo 2 */
                HAL_ADC_Start(&hadc1);

                if (HAL_ADC_PollForConversion(&hadc1, 100) == HAL_OK)
                {
                    joystickX = HAL_ADC_GetValue(&hadc1);
                }

            if (HAL_ADC_PollForConversion(&hadc1, 100) == HAL_OK)
            {
                joystickY = HAL_ADC_GetValue(&hadc1);
            }
            HAL_ADC_Stop(&hadc1);


            /* Movimiento horizontal */

            /* Izquierda */
            if (joystickY < JOY_Y_MIN)
            {
                player.x -= PLAYER_SPEED;
            }

            /* Derecha */
            else if (joystickY > JOY_Y_MAX)
            {
                player.x += PLAYER_SPEED;
            }


            /* Vertical movement */
            if (joystickX < JOY_X_MIN)
            {
                player.y -= PLAYER_SPEED;
            }
            else if (joystickX > JOY_X_MAX)
            {
                player.y += PLAYER_SPEED;
            }
            } /* Fin de controles del Modo 2 */
            /* Keep the player inside the playable area */
            if (player.x < 0)
            {
                player.x = 0;
            }
            if (player.x > (320 - player.width))
            {
                player.x = 320 - player.width;
            }
            if (player.y < 20)
            {
                player.y = 20;
            }
            if (player.y > (240 - player.height))
            {
                player.y = 240 - player.height;
            }

            /* Check whether the robot collected the battery */
            CheckBatteryCollision();

            /* Allow a new touch hit after the finger is released */
            if (!TP_State.TouchDetected)
            {
                touchConsumed = 0;
            }

            /* Detectar golpes antes de mover los enemigos */
            for (uint8_t i = 0; i < MAX_ENEMIES; i++)
            {
                if (enemies[i].active)
                {
                    CheckEnemyTouch(&enemies[i]);
                }
            }

            /* Actualizar posicion de los enemigos supervivientes */
            for (uint8_t i = 0; i < MAX_ENEMIES; i++)
            {
                if (enemies[i].active)
                {
                    UpdateNormalEnemy(&enemies[i]);
                }
            }

            /* Apply collision damage */
            CheckPlayerEnemyCollision();

            /* GAME OVER */
            if (lives == 0)
            {
                gameState = GAME_STATE_GAMEOVER;
                gameOverTouchReleased = 0;
                DrawGameOver();
                Buzzer_Play(300U, 450U);
                continue;
            }

            /* Victory after surviving for five minutes */
            if ((HAL_GetTick() - gameStartTime) >=
                (GAME_DURATION_SECONDS * 1000UL))
            {
                gameState = GAME_STATE_WIN;
                gameOverTouchReleased = 0;
                DrawWin();
                Buzzer_Play(2200U, 450U);
                continue;
            }

            /* Spawn new enemies */
            if ((HAL_GetTick() - lastEnemySpawn) >= ENEMY_SPAWN_INTERVAL)
            {
                TrySpawnEnemy();
                lastEnemySpawn = HAL_GetTick();
            }

            /* Spawn a battery when needed */
            if ((HAL_GetTick() - lastBatterySpawn) >= BATTERY_SPAWN_INTERVAL)
            {
                SpawnBattery();
                lastBatterySpawn = HAL_GetTick();
            }
            DrawGameScreen();
            HAL_Delay(5);
        }

        /* GAME OVER */
        else if (gameState == GAME_STATE_GAMEOVER)
        {
            if (!gameOverTouchReleased)
            {
            	if (!TP_State.TouchDetected &&
            	    !menuButtonRaw &&
            	    !menuButtonStable)
                {
                    gameOverTouchReleased = 1;
                }
            }
            else if (TP_State.TouchDetected || menuButtonPressed)
            {
                WaitTouchRelease();
                gameState = GAME_STATE_COVER;
                gameOverTouchReleased = 0;
                DrawCover();

            }
        }

        /* Victory */
        else if (gameState == GAME_STATE_WIN)
        {
            if (!gameOverTouchReleased)
            {
                if (!TP_State.TouchDetected &&
                    !menuButtonRaw &&
                    !menuButtonStable)
                {
                    gameOverTouchReleased = 1;
                }
            }
            else if (TP_State.TouchDetected || menuButtonPressed)
            {
                WaitTouchRelease();
                gameState = GAME_STATE_COVER;
                gameOverTouchReleased = 0;
                DrawCover();
            }
        }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 360;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Activate the Over-Drive mode
  */
  if (HAL_PWREx_EnableOverDrive() != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */
  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */
  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ENABLE;
  hadc1.Init.ContinuousConvMode = ENABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 2;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_13;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_84CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_5;
  sConfig.Rank = 2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */
  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief I2C3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C3_Init(void)
{

  /* USER CODE BEGIN I2C3_Init 0 */
  /* USER CODE END I2C3_Init 0 */

  /* USER CODE BEGIN I2C3_Init 1 */
  /* USER CODE END I2C3_Init 1 */
  hi2c3.Instance = I2C3;
  hi2c3.Init.ClockSpeed = 100000;
  hi2c3.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c3.Init.OwnAddress1 = 0;
  hi2c3.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c3.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c3.Init.OwnAddress2 = 0;
  hi2c3.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c3.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c3) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c3, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c3, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C3_Init 2 */
  /* USER CODE END I2C3_Init 2 */

}

/**
  * @brief SPI5 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI5_Init(void)
{

  /* USER CODE BEGIN SPI5_Init 0 */
  /* USER CODE END SPI5_Init 0 */

  /* USER CODE BEGIN SPI5_Init 1 */
  /* USER CODE END SPI5_Init 1 */
  /* SPI5 parameter configuration*/
  hspi5.Instance = SPI5;
  hspi5.Init.Mode = SPI_MODE_MASTER;
  hspi5.Init.Direction = SPI_DIRECTION_2LINES;
  hspi5.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi5.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi5.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi5.Init.NSS = SPI_NSS_SOFT;
  hspi5.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
  hspi5.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi5.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi5.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi5.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi5) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI5_Init 2 */
  /* USER CODE END SPI5_Init 2 */

}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */
  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM3_Init 1 */
  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 99;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 2699;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */
  /* USER CODE END TIM3_Init 2 */

}

/* FMC initialization function */
static void MX_FMC_Init(void)
{

  /* USER CODE BEGIN FMC_Init 0 */
  /* USER CODE END FMC_Init 0 */

  FMC_SDRAM_TimingTypeDef SdramTiming = {0};

  /* USER CODE BEGIN FMC_Init 1 */
  /* USER CODE END FMC_Init 1 */

  /** Perform the SDRAM2 memory initialization sequence
  */
  hsdram2.Instance = FMC_SDRAM_DEVICE;
  /* hsdram2.Init */
  hsdram2.Init.SDBank = FMC_SDRAM_BANK2;
  hsdram2.Init.ColumnBitsNumber = FMC_SDRAM_COLUMN_BITS_NUM_8;
  hsdram2.Init.RowBitsNumber = FMC_SDRAM_ROW_BITS_NUM_12;
  hsdram2.Init.MemoryDataWidth = FMC_SDRAM_MEM_BUS_WIDTH_16;
  hsdram2.Init.InternalBankNumber = FMC_SDRAM_INTERN_BANKS_NUM_4;
  hsdram2.Init.CASLatency = FMC_SDRAM_CAS_LATENCY_3;
  hsdram2.Init.WriteProtection = FMC_SDRAM_WRITE_PROTECTION_DISABLE;
  hsdram2.Init.SDClockPeriod = FMC_SDRAM_CLOCK_PERIOD_3;
  hsdram2.Init.ReadBurst = FMC_SDRAM_RBURST_DISABLE;
  hsdram2.Init.ReadPipeDelay = FMC_SDRAM_RPIPE_DELAY_1;
  /* SdramTiming */
  SdramTiming.LoadToActiveDelay = 2;
  SdramTiming.ExitSelfRefreshDelay = 7;
  SdramTiming.SelfRefreshTime = 4;
  SdramTiming.RowCycleDelay = 7;
  SdramTiming.WriteRecoveryTime = 3;
  SdramTiming.RPDelay = 2;
  SdramTiming.RCDDelay = 2;

  if (HAL_SDRAM_Init(&hsdram2, &SdramTiming) != HAL_OK)
  {
    Error_Handler( );
  }

  /* USER CODE BEGIN FMC_Init 2 */
  /* USER CODE END FMC_Init 2 */
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */
  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, LCD_RDX_Pin|LCD_WRX_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : GAME_BTN_Pin */
  GPIO_InitStruct.Pin = GAME_BTN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GAME_BTN_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LCD_CS_Pin */
  GPIO_InitStruct.Pin = LCD_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(LCD_CS_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : MENU_BTN_Pin */
  GPIO_InitStruct.Pin = MENU_BTN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(MENU_BTN_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : LCD_RDX_Pin LCD_WRX_Pin */
  GPIO_InitStruct.Pin = LCD_RDX_Pin|LCD_WRX_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */
  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void DrawCover(void)
{
    LCD_ILI9341_DisplayImage((uint32_t*)cover_320x240);
    LCD_ILI9341_Puts(
        111,
        225,
        "PRESS TO START",
        &LCD_Font_7x10,
        ILI9341_COLOR_WHITE,
        ILI9341_COLOR_BLACK
    );
}


/* El fondo ya contiene los textos, igual que las otras pantallas. */
void DrawModeSelect(void)
{
    uint32_t *buf = (uint32_t *)frame_buffer;
    memcpy(buf, mode_select_320x240, sizeof(mode_select_320x240));
    uint16_t top = (selectedMode == 0U) ? 116U : 171U;
    uint16_t bottom = (selectedMode == 0U) ? 153U : 210U;
    LCD_ILI9341_DrawRectangle_ImageBuffer(27U, top, 293U, bottom,
                                        ILI9341_COLOR_WHITE, buf);
    LCD_ILI9341_DrawRectangle_ImageBuffer(28U, top + 1U, 292U, bottom - 1U,
                                        ILI9341_COLOR_WHITE, buf);
    LCD_ILI9341_DisplayImage(buf);
}

/* ADC rank 1 = PC3 (joystickX, movimiento vertical en el juego). */
static uint8_t ReadModeJoystick(uint32_t *vertical)
{
    uint8_t ok = 0U;
    if (HAL_ADC_Start(&hadc1) == HAL_OK)
    {
        if (HAL_ADC_PollForConversion(&hadc1, 5U) == HAL_OK)
        {
            *vertical = HAL_ADC_GetValue(&hadc1);
            ok = 1U;
        }
        HAL_ADC_Stop(&hadc1);
    }
    return ok;
}

static void UpdateModeSelect(void)
{
    uint8_t confirm = 0U;
    uint8_t pressed = (HAL_GPIO_ReadPin(GAME_BTN_GPIO_Port,
                       GAME_BTN_Pin) == GPIO_PIN_RESET);
    uint32_t vertical;
    if (ReadModeJoystick(&vertical))
    {
        if (vertical >= JOY_X_MIN && vertical <= JOY_X_MAX)
            modeJoyLatched = 0U;
        else if (!modeJoyLatched)
        {
            uint8_t next = (vertical < JOY_X_MIN) ? 0U : 1U;
            modeJoyLatched = 1U;
            if (next != selectedMode)
            {
                selectedMode = next;
                DrawModeSelect();
                Buzzer_Play(1200U, 65U);
            }
        }
    }
    if (pressed && !modeButtonWasPressed)
        confirm = 1U;
    modeButtonWasPressed = pressed;

    if (TP_State.TouchDetected && TP_State.X <= 239U && TP_State.Y <= 319U)
    {
        int16_t x = 319 - TP_State.Y;
        int16_t y = 239 - TP_State.X;
        if (x >= 27 && x <= 293)
        {
            if (y >= 116 && y <= 153)
            {
                selectedMode = 0U;
                confirm = 1U;
            }
            else if (y >= 171 && y <= 210)
            {
                selectedMode = 1U;
                confirm = 1U;
            }
        }
    }
    if (confirm)
    {
        gameMode = (selectedMode == 0U) ? GAME_MODE_TOUCH_ONLY : GAME_MODE_TOUCH_JOYSTICK;
        Buzzer_Stop();
        if (TP_State.TouchDetected) WaitTouchRelease();
        ResetGame();
        /* La pulsacion de confirmacion no debe activar el escudo. */
        shieldButtonWasPressed = (HAL_GPIO_ReadPin(GAME_BTN_GPIO_Port,
                                 GAME_BTN_Pin) == GPIO_PIN_RESET);
        gameState = GAME_STATE_PLAYING;
        DrawGameScreen();
        Buzzer_Play(1800U, 120U);
    }
}

/* PWM hardware: TIM3 ya estaba inicializado como timer base y no se usa
   en el juego. PC8 AF2, sin cambiar el resto de perifericos. */
static void Buzzer_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    TIM_OC_InitTypeDef pwm = {0};
    RCC_ClkInitTypeDef clocks = {0};
    uint32_t latency;
    uint32_t timerHz;
    __HAL_RCC_GPIOC_CLK_ENABLE();
    gpio.Pin = GPIO_PIN_8;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_PULLDOWN;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF2_TIM3;
    HAL_GPIO_Init(GPIOC, &gpio);
    HAL_RCC_GetClockConfig(&clocks, &latency);
    timerHz = HAL_RCC_GetPCLK1Freq();
    if (clocks.APB1CLKDivider != RCC_HCLK_DIV1) timerHz *= 2U;
    htim3.Init.Prescaler = timerHz / 1000000U - 1U;
    htim3.Init.Period = 999U;
    buzzerCounterHz = timerHz / (htim3.Init.Prescaler + 1U);
    if (HAL_TIM_PWM_Init(&htim3) != HAL_OK) return;
    pwm.OCMode = TIM_OCMODE_PWM1;
    pwm.Pulse = 0U;
    pwm.OCPolarity = TIM_OCPOLARITY_HIGH;
    pwm.OCFastMode = TIM_OCFAST_DISABLE;
    if (HAL_TIM_PWM_ConfigChannel(&htim3, &pwm, TIM_CHANNEL_3) != HAL_OK) return;
    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3) != HAL_OK) return;
    buzzerReady = 1U;
}

static void Buzzer_Stop(void)
{
    if (!buzzerReady) return;
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, 0U);
    htim3.Instance->EGR = TIM_EGR_UG;
    buzzerPlaying = 0U;
}

static void Buzzer_Play(uint32_t frequency, uint32_t duration)
{
    if (!buzzerReady || frequency == 0U) return;
    uint32_t period = buzzerCounterHz / frequency;
    if (period < 2U || period > 65536U) return;
    __HAL_TIM_SET_AUTORELOAD(&htim3, period - 1U);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, period / 2U);
    htim3.Instance->EGR = TIM_EGR_UG;
    buzzerUntil = HAL_GetTick() + duration;
    buzzerPlaying = 1U;
}

static void Buzzer_Update(void)
{
    if (buzzerPlaying && (int32_t)(HAL_GetTick() - buzzerUntil) >= 0)
        Buzzer_Stop();
}

void DrawInstructions(void)
{
    LCD_ILI9341_DisplayImage((uint32_t*)instructions_320x240);
}

void WaitTouchRelease(void)
{
    do
    {
        TP_GetState();
    }
    while (TP_State.TouchDetected);
    HAL_Delay(120);
}

void ResetGame(void)
{
    uint32_t now = HAL_GetTick();
    player.x = 146;
    player.y = 106;
    lives = MAX_LIVES;
    playerInvulnerableUntil = 0;

    lastShieldActivation = 0U;
    shieldHasBeenUsed = 0U;
    shieldButtonWasPressed = 0U;

    touchConsumed = 0;
    battery.active = 0;
    for (uint8_t i = 0; i < MAX_ENEMIES; i++)
    {
        enemies[i].active = 0;
        enemies[i].hp = 0;
    }

    /* Spawn the initial enemies */
    TrySpawnEnemy();
    TrySpawnEnemy();
    TrySpawnEnemy();

    /* Reset timers for a new game */
    gameStartTime = now;
    lastEnemySpawn = now;
    lastBatterySpawn = now;
}

void DrawGameScreen(void)
{
    /* Load the gameplay background */
    for (uint32_t i = 0; i < IMG_TOTAL_BUF32; i++)
    {
        frame_buffer[i] = bg_principal_320x240[i];
    }
    char livesText[] = "LIVES: 3";
    livesText[7] = '0' + lives;
    LCD_ILI9341_Puts_ImageBuffer(
        5,
        5,
        livesText,
        &LCD_Font_7x10,
        ILI9341_COLOR_WHITE,
        (uint32_t*)frame_buffer
    );

    /* HUD */
    /* Game timer */
    uint32_t elapsedSeconds =
    (HAL_GetTick() - gameStartTime) / 1000;
    uint32_t remainingSeconds;
    if (elapsedSeconds >= GAME_DURATION_SECONDS)
    {
        remainingSeconds = 0;
    }
    else
    {
        remainingSeconds =
        GAME_DURATION_SECONDS - elapsedSeconds;
    }
    uint8_t minutes = remainingSeconds / 60;
    uint8_t seconds = remainingSeconds % 60;
    char timerText[6];
    timerText[0] = '0';
    timerText[1] = '0' + minutes;
    timerText[2] = ':';
    timerText[3] = '0' + (seconds / 10);
    timerText[4] = '0' + (seconds % 10);
    timerText[5] = '\0';
    LCD_ILI9341_Puts_ImageBuffer(
        270,
        5,
        timerText,
        &LCD_Font_7x10,
        ILI9341_COLOR_WHITE,
        (uint32_t*)frame_buffer
    );
    for (uint8_t i = 0; i < MAX_ENEMIES; i++)
    {
        if (enemies[i].active)
        {
            if (enemies[i].type == ENEMY_NORMAL)
            {
                DrawNormalVirusSprite(
                    enemies[i].x,
                    enemies[i].y
                );
            }
            else if (enemies[i].type == ENEMY_FAST)
            {
                DrawFastVirusSprite(
                    enemies[i].x,
                    enemies[i].y
                );
            }
            else if (enemies[i].type == ENEMY_HACKER)
            {
                DrawHackerSprite(
                    enemies[i].x,
                    enemies[i].y
                );
            }
            else if (enemies[i].type == ENEMY_FRAGMENT_1)
            {
                DrawFragment1Sprite(
                    enemies[i].x,
                    enemies[i].y
                );
            }
            else if (enemies[i].type == ENEMY_FRAGMENT_2)
            {
                DrawFragment2Sprite(
                    enemies[i].x,
                    enemies[i].y
                );
            }
        }
    }

    /* Draw the battery */
    if (battery.active)
    {
        DrawBattery(
            battery.x,
            battery.y
        );
    }

    /* Draw the robot with a blink effect after taking damage */
    uint32_t now = HAL_GetTick();
    if ((int32_t)(now - playerInvulnerableUntil) < 0)
    {
        /* Blink every 100 ms during invulnerability */
        if (((now / 100) % 2) == 0)
        {
            DrawRobotSprite(player.x, player.y);
        }
    }
    else
    {
        DrawRobotSprite(player.x, player.y);
    }

    /* Display the completed frame */
    LCD_ILI9341_DisplayImage((uint32_t*)frame_buffer);
}

void DrawRobotSprite(int16_t x, int16_t y)
{
    for (uint16_t py = 0; py < ROBOT_SPRITE_HEIGHT; py++)
    {
        for (uint16_t px = 0; px < ROBOT_SPRITE_WIDTH; px++)
        {
            uint16_t index = py * ROBOT_SPRITE_WIDTH + px;
            uint8_t maskByte = robot_sprite_mask[index / 8];
            uint8_t maskBit = 7 - (index % 8);

            /* Draw only non-transparent pixels */
            if (maskByte & (1 << maskBit))
            {
                LCD_ILI9341_DrawPixel_ImageBuffer(
                    x + px,
                    y + py,
                    robot_sprite_rgb565[index],
                    (uint32_t*)frame_buffer
                );
            }
        }
    }
}

void DrawNormalVirusSprite(int16_t x, int16_t y)
{
    for (uint16_t py = 0; py < VIRUS_NORMAL_HEIGHT; py++)
    {
        for (uint16_t px = 0; px < VIRUS_NORMAL_WIDTH; px++)
        {
            uint16_t index = py * VIRUS_NORMAL_WIDTH + px;
            int16_t screenX = x + px;
            int16_t screenY = y + py;

            /*
             * Do not draw pixels that are still
             * outside the playable area.
             */
            if ((screenX < 0) ||
                (screenX >= 320) ||
                (screenY < 20) ||
                (screenY >= 240))
            {
                continue;
            }
            uint8_t maskByte = virus_normal_mask[index / 8];
            uint8_t maskBit = 7 - (index % 8);
            if (maskByte & (1 << maskBit))
            {
                LCD_ILI9341_DrawPixel_ImageBuffer(
                    (uint16_t)screenX,
                    (uint16_t)screenY,
                    virus_normal_rgb565[index],
                    (uint32_t*)frame_buffer
                );
            }
        }
    }
}

void UpdateNormalEnemy(Enemy *enemy)
{
    if (!enemy->active)
    {
        return;
    }

    /* Fragments start fast and then return to normal speed */
    if ((enemy->type == ENEMY_FRAGMENT_1 ||
        enemy->type == ENEMY_FRAGMENT_2) &&
        (enemy->fastUntil != 0) &&
        ((int32_t)(HAL_GetTick() - enemy->fastUntil) >= 0))
    {
        enemy->speed = 1;
        enemy->fastUntil = 0;
    }
    if (enemy->x < player.x)
    {
        enemy->x += enemy->speed;
    }
    else if (enemy->x > player.x)
    {
        enemy->x -= enemy->speed;
    }
    if (enemy->y < player.y)
    {
        enemy->y += enemy->speed;
    }
    else if (enemy->y > player.y)
    {
        enemy->y -= enemy->speed;
    }
}

uint32_t SimpleRandom(void)
{
    static uint32_t seed = 123456789;
    seed = (1103515245 * seed + 12345);
    return seed;
}

void SpawnNormalEnemy(Enemy *enemy)
{
    uint32_t side;
    uint32_t pos;
    if (enemy == NULL)
    {
        return;
    }
    side = SimpleRandom() % 4;
    switch (side)
    {
        /* Spawn from the top */
        case 0:
            pos = SimpleRandom() % (320 - enemy->width);
            enemy->x = pos;
            enemy->y = 20 - enemy->height - 1;
            break;

            /* Spawn from the bottom */
        case 1:
            pos = SimpleRandom() % (320 - enemy->width);
            enemy->x = pos;
            enemy->y = 240 + 1;
            break;

            /* Spawn from the left */
        case 2:
            pos = SimpleRandom() % (240 - 20 - enemy->height);
            enemy->x = 0 - enemy->width - 1;
            enemy->y = 20 + pos;
            break;

            /* Spawn from the right */
        case 3:
        default:
            pos = SimpleRandom() % (240 - 20 - enemy->height);
            enemy->x = 320 + 1;
            enemy->y = 20 + pos;
            break;
    }
    enemy->active = 1;
}

void CheckEnemyTouch(Enemy *enemy)
{
    if (!enemy->active)
    {
        return;
    }

    /* Ignore a touch that has already hit an enemy */
    if (touchConsumed)
    {
        return;
    }
    if ((TP_State.TouchDetected) &&
        (TP_State.X > 1) &&
        (TP_State.X < 238) &&
        (TP_State.Y > 1) &&
        (TP_State.Y < 318))
    {
        int16_t touchX = 319 - TP_State.Y;
        int16_t touchY = 239 - TP_State.X;
        if ((touchX >= enemy->x - TOUCH_HIT_MARGIN) &&
            (touchX < enemy->x + enemy->width + TOUCH_HIT_MARGIN) &&
            (touchY >= enemy->y - TOUCH_HIT_MARGIN) &&
            (touchY < enemy->y + enemy->height + TOUCH_HIT_MARGIN))
        {
            if (enemy->hp > 0)
            {
                enemy->hp--;
                Buzzer_Play(950U, 45U);
            }

            /* Mark this touch as consumed */
            touchConsumed = 1;

            /* Handle enemy defeat */
            if (enemy->hp == 0)
            {
                EnemyType deadType = enemy->type;
                int16_t deathX = enemy->x;
                int16_t deathY = enemy->y;

                /* Release the enemy slot */
                enemy->active = 0;
                Buzzer_Play(1700U, 70U);

                /* Spawn two fragments when a Hacker is defeated */
                if (deadType == ENEMY_HACKER)
                {
                    SpawnHackerFragments(
                        deathX,
                        deathY
                    );
                }
            }
        }
    }
}

void TrySpawnEnemy(void)
{
    uint8_t activeCount = 0;

    /* Count active enemies */
    for (uint8_t i = 0; i < MAX_ENEMIES; i++)
    {
        if (enemies[i].active)
        {
            activeCount++;
        }
    }

    /*
     * Keep two slots free for Hacker fragments.
     */
    if (activeCount >= MAX_REGULAR_ENEMIES)
    {
        return;
    }

    /* Find an available enemy slot */
    for (uint8_t i = 0; i < MAX_ENEMIES; i++)
    {
        if (!enemies[i].active)
        {
            uint32_t enemyChance = SimpleRandom() % 20;

            /*
             * Spawn probabilities:
             * 60% normal
             * 25% fast
             * 15% Hacker
             */
            if (enemyChance < 3)
            {
                /* Hacker */
                enemies[i].width = HACKER_WIDTH;
                enemies[i].height = HACKER_HEIGHT;
                enemies[i].hp = 5;
                enemies[i].speed = 1;
                enemies[i].type = ENEMY_HACKER;
                enemies[i].fastUntil = 0;
            }
            else if (enemyChance < 8)
            {
                /* Fast virus */
                enemies[i].width = VIRUS_RAPIDO_WIDTH;
                enemies[i].height = VIRUS_RAPIDO_HEIGHT;
                enemies[i].hp = 1;
                enemies[i].speed = 2;
                enemies[i].type = ENEMY_FAST;
                enemies[i].fastUntil = 0;
            }
            else
            {
                /* Normal virus */
                enemies[i].width = VIRUS_NORMAL_WIDTH;
                enemies[i].height = VIRUS_NORMAL_HEIGHT;
                enemies[i].hp = 1;
                enemies[i].speed = 1;
                enemies[i].type = ENEMY_NORMAL;
                enemies[i].fastUntil = 0;
            }

            /*
             * Place the enemy randomly just outside
             * one of the four screen edges and activate it.
             */
            SpawnNormalEnemy(&enemies[i]);
            return;
        }
    }
}

void CheckPlayerEnemyCollision(void)
{
    uint32_t now = HAL_GetTick();

    /* Ignore collisions while the player is invulnerable */
    if ((int32_t)(now - playerInvulnerableUntil) < 0)
    {
        return;
    }
    for (uint8_t i = 0; i < MAX_ENEMIES; i++)
    {
        if (!enemies[i].active)
        {
            continue;
        }

        /* Axis-aligned bounding-box collision */
        if ((player.x < enemies[i].x + enemies[i].width) &&
            (player.x + player.width > enemies[i].x) &&
            (player.y < enemies[i].y + enemies[i].height) &&
            (player.y + player.height > enemies[i].y))
        {
            if (lives > 0)
            {
                lives--;
                Buzzer_Play(350U, 160U);
            }
            playerInvulnerableUntil =
            now + DAMAGE_INVULNERABILITY;
            break;
        }
    }
}

void DrawGameOver(void)
{
    LCD_ILI9341_DisplayImage((uint32_t*)gameover_320x240);
    LCD_ILI9341_Puts(
        104,
        225,
        "PRESS TO RESTART",
        &LCD_Font_7x10,
        ILI9341_COLOR_WHITE,
        ILI9341_COLOR_BLACK
    );
}

void DrawWin(void)
{
    LCD_ILI9341_DisplayImage((uint32_t*)win_320x240);
}

void DrawFastVirusSprite(int16_t x, int16_t y)
{
    for (uint16_t py = 0; py < VIRUS_RAPIDO_HEIGHT; py++)
    {
        for (uint16_t px = 0; px < VIRUS_RAPIDO_WIDTH; px++)
        {
            uint16_t index = py * VIRUS_RAPIDO_WIDTH + px;
            int16_t screenX = x + px;
            int16_t screenY = y + py;
            if ((screenX < 0) ||
                (screenX >= 320) ||
                (screenY < 20) ||
                (screenY >= 240))
            {
                continue;
            }
            uint8_t maskByte = virus_rapido_mask[index / 8];
            uint8_t maskBit = 7 - (index % 8);
            if (maskByte & (1 << maskBit))
            {
                LCD_ILI9341_DrawPixel_ImageBuffer(
                    (uint16_t)screenX,
                    (uint16_t)screenY,
                    virus_rapido_rgb565[index],
                    (uint32_t*)frame_buffer
                );
            }
        }
    }
}

void DrawHackerSprite(int16_t x, int16_t y)
{
    for (uint16_t py = 0; py < HACKER_HEIGHT; py++)
    {
        for (uint16_t px = 0; px < HACKER_WIDTH; px++)
        {
            uint16_t index = py * HACKER_WIDTH + px;
            int16_t screenX = x + px;
            int16_t screenY = y + py;
            if ((screenX < 0) ||
                (screenX >= 320) ||
                (screenY < 20) ||
                (screenY >= 240))
            {
                continue;
            }
            uint8_t maskByte = hacker_mask[index / 8];
            uint8_t maskBit = 7 - (index % 8);
            if (maskByte & (1 << maskBit))
            {
                LCD_ILI9341_DrawPixel_ImageBuffer(
                    (uint16_t)screenX,
                    (uint16_t)screenY,
                    hacker_rgb565[index],
                    (uint32_t*)frame_buffer
                );
            }
        }
    }
}

void DrawFragment1Sprite(int16_t x, int16_t y)
{
    for (uint16_t py = 0; py < FRAGMENT_1_HEIGHT; py++)
    {
        for (uint16_t px = 0; px < FRAGMENT_1_WIDTH; px++)
        {
            uint16_t index = py * FRAGMENT_1_WIDTH + px;
            uint8_t maskByte = fragment_1_mask[index / 8];
            uint8_t maskBit = 7 - (index % 8);
            if (maskByte & (1 << maskBit))
            {
                for (uint8_t sy = 0; sy < 2; sy++)
                {
                    for (uint8_t sx = 0; sx < 2; sx++)
                    {
                        int16_t screenX = x + (px * 2) + sx;
                        int16_t screenY = y + (py * 2) + sy;
                        if ((screenX >= 0) &&
                            (screenX < 320) &&
                            (screenY >= 20) &&
                            (screenY < 240))
                        {
                            LCD_ILI9341_DrawPixel_ImageBuffer(
                                screenX,
                                screenY,
                                fragment_1_rgb565[index],
                                (uint32_t*)frame_buffer
                            );
                        }
                    }
                }
            }
        }
    }
}

void DrawFragment2Sprite(int16_t x, int16_t y)
{
    for (uint16_t py = 0; py < FRAGMENT_2_HEIGHT; py++)
    {
        for (uint16_t px = 0; px < FRAGMENT_2_WIDTH; px++)
        {
            uint16_t index = py * FRAGMENT_2_WIDTH + px;
            uint8_t maskByte = fragment_2_mask[index / 8];
            uint8_t maskBit = 7 - (index % 8);
            if (maskByte & (1 << maskBit))
            {
                /* Scale each source pixel to a 2x2 block */
                for (uint8_t sy = 0; sy < 2; sy++)
                {
                    for (uint8_t sx = 0; sx < 2; sx++)
                    {
                        int16_t screenX = x + (px * 2) + sx;
                        int16_t screenY = y + (py * 2) + sy;
                        if ((screenX >= 0) &&
                            (screenX < 320) &&
                            (screenY >= 20) &&
                            (screenY < 240))
                        {
                            LCD_ILI9341_DrawPixel_ImageBuffer(
                                screenX,
                                screenY,
                                fragment_2_rgb565[index],
                                (uint32_t*)frame_buffer
                            );
                        }
                    }
                }
            }
        }
    }
}

void SpawnHackerFragments(int16_t x, int16_t y)
{
    uint8_t created = 0;
    for (uint8_t i = 0; i < MAX_ENEMIES; i++)
    {
        if (!enemies[i].active)
        {
            enemies[i].active = 1;
            enemies[i].hp = 1;

            /* Give fragments a short initial speed boost */
            enemies[i].speed = 2;
            enemies[i].fastUntil = HAL_GetTick() + 500;
            enemies[i].x = x;
            enemies[i].y = y;

            /* First fragment */
            if (created == 0)
            {
                enemies[i].type = ENEMY_FRAGMENT_1;
                enemies[i].width = 32;
                enemies[i].height = 32;
                enemies[i].x -= 16;
            }
            else
            {
                enemies[i].type = ENEMY_FRAGMENT_2;
                enemies[i].width = 32;
                enemies[i].height = 32;
                enemies[i].x += 16;
            }
            created++;
            if (created >= 2)
            {
                break;
            }
        }
    }
}

void SpawnBattery(void)
{
    /* Do not spawn another battery while one is active */
    if (battery.active)
    {
        return;
    }

    /* Do not spawn a battery when lives are full */
    if (lives >= MAX_LIVES)
    {
        return;
    }
    battery.width = BATTERY_WIDTH;
    battery.height = BATTERY_HEIGHT;

    /* Choose a random horizontal position */
    battery.x =
    SimpleRandom() % (320 - battery.width);

    /*
     * Choose a random vertical position below the HUD.
     */
    battery.y =
    20 + (SimpleRandom() %
        (240 - 20 - battery.height));
    battery.active = 1;
}

void DrawBattery(int16_t x, int16_t y)
{
    for (uint16_t py = 0; py < BATTERY_SPRITE_HEIGHT; py++)
    {
        for (uint16_t px = 0; px < BATTERY_SPRITE_WIDTH; px++)
        {
            uint16_t index =
            py * BATTERY_SPRITE_WIDTH + px;
            int16_t screenX = x + px;
            int16_t screenY = y + py;
            if ((screenX < 0) ||
                (screenX >= 320) ||
                (screenY < 20) ||
                (screenY >= 240))
            {
                continue;
            }
            uint8_t maskByte =
            battery_sprite_mask[index / 8];
            uint8_t maskBit =
            7 - (index % 8);
            if (maskByte & (1 << maskBit))
            {
                LCD_ILI9341_DrawPixel_ImageBuffer(
                    screenX,
                    screenY,
                    battery_sprite_rgb565[index],
                    (uint32_t*)frame_buffer
                );
            }
        }
    }
}


void CheckBatteryCollision(void)
{
    if (!battery.active)
    {
        return;
    }

    uint8_t collected = 0U;

    /* MODO 1: recoger bateria tocando la pantalla */
    if (gameMode == GAME_MODE_TOUCH_ONLY)
    {
        if (!touchConsumed &&
            TP_State.TouchDetected &&
            TP_State.X > 1 &&
            TP_State.X < 238 &&
            TP_State.Y > 1 &&
            TP_State.Y < 318)
        {
            int16_t touchX = 319 - TP_State.Y;
            int16_t touchY = 239 - TP_State.X;

            if (touchX >= battery.x &&
                touchX < battery.x + battery.width &&
                touchY >= battery.y &&
                touchY < battery.y + battery.height)
            {
                collected = 1U;
                touchConsumed = 1U;
            }
        }
    }

    /* MODO 2: recoger bateria con el robot */
    else if (gameMode == GAME_MODE_TOUCH_JOYSTICK)
    {
        if (player.x < battery.x + battery.width &&
            player.x + player.width > battery.x &&
            player.y < battery.y + battery.height &&
            player.y + player.height > battery.y)
        {
            collected = 1U;
        }
    }

    /* Recuperar una vida */
    if (collected)
    {
        if (lives < MAX_LIVES)
        {
            lives++;
            Buzzer_Play(2100U, 110U);
        }

        battery.active = 0U;
        lastBatterySpawn = HAL_GetTick();
    }
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
    /* User can add his own implementation to report the HAL error return state */
    __disable_irq();
    while (1)
    {
    }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
    /* User can add his own implementation to report the file name and line number,
    ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
