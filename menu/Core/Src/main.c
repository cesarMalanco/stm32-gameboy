/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "main.h"
#include "cmsis_os.h"
#include "adc.h"
#include "dma.h"
#include "dma2d.h"
#include "fatfs.h"
#include "i2c.h"
#include "ltdc.h"
#include "spi.h"
#include "tim.h"
#include "gpio.h"
#include "fmc.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ili9341.h"
#include "stmpe811.h"
#include "sd_spi.h"
#include <string.h>
#include "menu_images.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* ===== MEMORIA GRAFICA ===== */

#define LCD_FRAMEBUFFER_ADDR  0xD0000000UL

#define MENU1_BUFFER_ADDR     0xD0080000UL
#define MENU2_BUFFER_ADDR     0xD00B0000UL
#define MENU3_BUFFER_ADDR     0xD00E0000UL

#define MENU_IMAGE_SIZE       153600U

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
volatile uint32_t sdram_test_result = 0;
volatile uint32_t lcd_test_status = 0;
volatile uint32_t touch_test_status = 0;
volatile uint16_t touch_chip_id = 0;
volatile uint32_t touch_init_status = 0;
volatile uint8_t touch_pressed_now = 0;
volatile uint8_t touch_seen = 0;
volatile uint16_t touch_raw_x = 0;
volatile uint16_t touch_raw_y = 0;
volatile uint32_t touch_raw_samples = 0;
volatile uint16_t touch_avg_x = 0;
volatile uint16_t touch_avg_y = 0;

volatile uint16_t touch_min_x = 0;
volatile uint16_t touch_max_x = 0;

volatile uint16_t touch_min_y = 0;
volatile uint16_t touch_max_y = 0;

volatile uint16_t touch_pixel_x = 0;
volatile uint16_t touch_pixel_y = 0;
volatile uint32_t touch_pixel_samples = 0;
volatile uint32_t touch_pixel_status = 0;

volatile uint32_t sd_driver_init_status = 0;
volatile uint32_t sd_driver_sector_count = 0;
volatile uint32_t sd_driver_read_status = 0;

uint8_t sd_driver_sector0[512] = {0};


/* ===== PRUEBA DE ARCHIVOS FATFS ===== */

volatile uint32_t sd_file_mount_result = 99;
volatile uint32_t sd_file_open_result = 99;
volatile uint32_t sd_file_read_result = 99;
volatile uint32_t sd_file_close_result = 99;

volatile uint32_t sd_file_bytes_read = 0;

char sd_file_text[64] = {0};

/* ===== PRUEBA DE IMAGEN RGB565 ===== */

volatile uint32_t sd_image_open_result = 99;
volatile uint32_t sd_image_read_result = 99;
volatile uint32_t sd_image_close_result = 99;

volatile uint32_t sd_image_file_size = 0;
volatile uint32_t sd_image_bytes_read = 0;

volatile uint32_t sd_menu_copy_status = 0;

volatile uint32_t menu1_load_result = 99;
volatile uint32_t menu2_load_result = 99;
volatile uint32_t menu3_load_result = 99;
volatile uint32_t menu_show_result = 99;

volatile uint32_t menu_pages_shown = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void MX_FREERTOS_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */


/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */

int main(void)
{
  /* USER CODE BEGIN 1 */

  /* Tabla de interrupciones del menu */
  SCB->VTOR = 0x08020000U;

  /* Asegurar que el cambio sea efectivo */
  __DSB();
  __ISB();

  /* Habilitar las interrupciones */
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
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_FMC_Init();
  MX_I2C3_Init();
  MX_LTDC_Init();
  MX_SPI5_Init();
  MX_DMA2D_Init();
  MX_SPI4_Init();
  MX_TIM3_Init();
  MX_FATFS_Init();
  /* USER CODE BEGIN 2 */



  /* Dirección de prueba fuera del framebuffer */
  volatile uint32_t *sdram =
      (volatile uint32_t *)0xD0040000UL;

  /* Escribir 64 valores */
  for (uint32_t i = 0; i < 64; i++)
  {
      sdram[i] = 0xA5A50000UL ^ i;
  }

  /* Comprobar los valores */
  sdram_test_result = 1;

  for (uint32_t i = 0; i < 64; i++)
  {
      if (sdram[i] != (0xA5A50000UL ^ i))
      {
          sdram_test_result = 2;
          break;
      }
  }

  /* Colocaremos un breakpoint aquí */
  __NOP();


  /* ===== PRUEBA DE PANTALLA ILI9341 ===== */

  /* 1. Inicializar controlador de pantalla */
  if (ILI9341_Init() != HAL_OK)
  {
      lcd_test_status = 2;
      Error_Handler();
  }


  /* Limpiar pantalla mientras carga el menu */
  volatile uint16_t *framebuffer =
      (volatile uint16_t *)0xD0000000UL;

  for (uint32_t i = 0; i < 240U * 320U; i++)
  {
      framebuffer[i] = 0x0000U;
  }

  __DSB();

  lcd_test_status = 1;



  /* ===== PRUEBA DE CONTROLADOR TOUCH ===== */

  uint8_t touch_id[2] = {0};

  /* 1. Comprobar si STMPE811 responde */
  if (HAL_I2C_IsDeviceReady(&hi2c3, 0x82, 3, 100) != HAL_OK)
  {
      touch_test_status = 2;
  }
  else
  {
      /* 2. Leer identificador del controlador */
      if (HAL_I2C_Mem_Read(
              &hi2c3,
              0x82,
              0x00,
              I2C_MEMADD_SIZE_8BIT,
              touch_id,
              2,
              100) != HAL_OK)
      {
          touch_test_status = 3;
      }
      else
      {
          /* 3. Combinar los dos bytes del identificador */
          touch_chip_id =
              ((uint16_t)touch_id[0] << 8) | touch_id[1];

          /* 4. Verificar el identificador */
          if (touch_chip_id == 0x0811)
          {
              touch_test_status = 1;
          }
          else
          {
              touch_test_status = 4;
          }
      }
  }

  /* Breakpoint de prueba */
  __NOP();


  /* ===== INICIALIZACION DEL TOUCH ===== */

    touch_pixel_status = 0;

    /* Inicializar STMPE811 una sola vez */
    if (STMPE811_Init() != HAL_OK)
    {
        touch_pixel_status = 2;
        Error_Handler();
    }

    /* Controlador inicializado correctamente */
    touch_pixel_status = 1;

  /* ===== PRUEBA DEL CONTROLADOR SD_SPI ===== */

  sd_driver_init_status = 0;
  sd_driver_sector_count = 0;
  sd_driver_read_status = 0;

  /* 1. Inicializar microSD */
  if (SD_SPI_Init() == HAL_OK)
  {
      sd_driver_init_status = 1;

      /* 2. Obtener cantidad de sectores */
      sd_driver_sector_count =
          SD_SPI_GetSectorCount();

      /* 3. Leer el primer sector */
      if (SD_SPI_ReadBlock(
              0U, sd_driver_sector0) == HAL_OK)
      {
          sd_driver_read_status = 1;
      }
      else
      {
          sd_driver_read_status = 2;
      }
  }
  else
  {
      sd_driver_init_status = 2;
  }


  /* ===== PRUEBA FATFS: LEER PRUEBA.TXT ===== */

  if (sd_driver_init_status == 1U)
  {
      /* 1. Montar el sistema de archivos */
      sd_file_mount_result =
          (uint32_t)f_mount(&USERFatFS, USERPath, 1);

      if (sd_file_mount_result == FR_OK)
      {
          FIL file;

          /* 2. Abrir archivo en modo lectura */
          sd_file_open_result =
              (uint32_t)f_open(
                  &file,
                  "0:/PRUEBA.TXT",
                  FA_READ
              );

          if (sd_file_open_result == FR_OK)
          {
              UINT bytes_read = 0;

              /* 3. Leer el contenido */
              sd_file_read_result =
                  (uint32_t)f_read(
                      &file,
                      sd_file_text,
                      sizeof(sd_file_text) - 1U,
                      &bytes_read
                  );

              sd_file_bytes_read = bytes_read;

              /* Terminar el texto correctamente */
              sd_file_text[bytes_read] = '\0';

              /* 4. Cerrar el archivo */
              sd_file_close_result =
                  (uint32_t)f_close(&file);
          }
      }
  }

  /* ===== CARGAR Y MOSTRAR MENU PRINCIPAL ===== */

  if (sd_file_mount_result == FR_OK)
  {
      /* Cargar primero MENU1 */
      menu1_load_result =
          MenuImages_Load(1U, "0:/MENU1.RAW");

      /* Mostrarlo inmediatamente */
      if (menu1_load_result == FR_OK)
      {
          menu_show_result = MenuImages_Show(1U);
      }

      /* Cargar las otras paginas despues */
      menu2_load_result =
          MenuImages_Load(2U, "0:/MENU2.RAW");

      menu3_load_result =
          MenuImages_Load(3U, "0:/MENU3.RAW");
  }


  /* Breakpoint final */
  __NOP();

  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();  /* Call init function for freertos objects (in cmsis_os2.c) */
  MX_FREERTOS_Init();

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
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
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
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

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM6 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM6)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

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
