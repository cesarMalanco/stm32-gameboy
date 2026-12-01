/* USER CODE BEGIN Header */
/**
 ******************************************************************************
  * @file    user_diskio.c
  * @brief   This file includes a diskio driver skeleton to be completed by the user.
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

#ifdef USE_OBSOLETE_USER_CODE_SECTION_0
/*
 * Warning: the user section 0 is no more in use (starting from CubeMx version 4.16.0)
 * To be suppressed in the future.
 * Kept to ensure backward compatibility with previous CubeMx versions when
 * migrating projects.
 * User code previously added there should be copied in the new user sections before
 * the section contents can be deleted.
 */
/* USER CODE BEGIN 0 */
/* USER CODE END 0 */
#endif

/* USER CODE BEGIN DECL */

/* Includes ------------------------------------------------------------------*/
#include <string.h>
#include "ff_gen_drv.h"
#include "sd_spi.h"

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/

/* Private variables ---------------------------------------------------------*/
/* Disk status */
static volatile DSTATUS Stat = STA_NOINIT;

/* USER CODE END DECL */

/* Private function prototypes -----------------------------------------------*/
DSTATUS USER_initialize (BYTE pdrv);
DSTATUS USER_status (BYTE pdrv);
DRESULT USER_read (BYTE pdrv, BYTE *buff, DWORD sector, UINT count);
#if _USE_WRITE == 1
  DRESULT USER_write (BYTE pdrv, const BYTE *buff, DWORD sector, UINT count);
#endif /* _USE_WRITE == 1 */
#if _USE_IOCTL == 1
  DRESULT USER_ioctl (BYTE pdrv, BYTE cmd, void *buff);
#endif /* _USE_IOCTL == 1 */

Diskio_drvTypeDef  USER_Driver =
{
  USER_initialize,
  USER_status,
  USER_read,
#if  _USE_WRITE
  USER_write,
#endif  /* _USE_WRITE == 1 */
#if  _USE_IOCTL == 1
  USER_ioctl,
#endif /* _USE_IOCTL == 1 */
};

/* Private functions ---------------------------------------------------------*/

/**
  * @brief  Initializes a Drive
  * @param  pdrv: Physical drive number (0..)
  * @retval DSTATUS: Operation status
  */
DSTATUS USER_initialize (
	BYTE pdrv           /* Physical drive nmuber to identify the drive */
)
{
  /* USER CODE BEGIN INIT */

	(void)pdrv;

	/* Evitar inicializar dos veces la tarjeta */
	if (SD_SPI_IsReady())
	{
	    return 0;
	}

	/* Inicializar tarjeta usando SPI4 */
	if (SD_SPI_Init() == HAL_OK)
	{
	    return 0;
	}

	/* No se pudo inicializar */
	return STA_NOINIT;

  /* USER CODE END INIT */
}

/**
  * @brief  Gets Disk Status
  * @param  pdrv: Physical drive number (0..)
  * @retval DSTATUS: Operation status
  */
DSTATUS USER_status (
	BYTE pdrv       /* Physical drive number to identify the drive */
)
{
  /* USER CODE BEGIN STATUS */

	(void)pdrv;

	if (SD_SPI_IsReady())
	{
	    return 0;
	}

	return STA_NOINIT;

  /* USER CODE END STATUS */
}

/**
  * @brief  Reads Sector(s)
  * @param  pdrv: Physical drive number (0..)
  * @param  *buff: Data buffer to store read data
  * @param  sector: Sector address (LBA)
  * @param  count: Number of sectors to read (1..128)
  * @retval DRESULT: Operation result
  */
DRESULT USER_read (
	BYTE pdrv,      /* Physical drive nmuber to identify the drive */
	BYTE *buff,     /* Data buffer to store read data */
	DWORD sector,   /* Sector address in LBA */
	UINT count      /* Number of sectors to read */
)
{
  /* USER CODE BEGIN READ */

	(void)pdrv;

	/* Comprobar parametros */
	if (buff == NULL || count == 0U)
	{
	    return RES_PARERR;
	}

	/* Tarjeta no inicializada */
	if (!SD_SPI_IsReady())
	{
	    return RES_NOTRDY;
	}

	/* Verificar que los sectores solicitados existan */
	uint32_t total = SD_SPI_GetSectorCount();

	if ((uint64_t)sector >= total ||
	    (uint64_t)count > total - (uint64_t)sector)
	{
	    return RES_PARERR;
	}

	/* FatFs puede solicitar varios sectores */
	for (UINT i = 0; i < count; i++)
	{
	    uint32_t current_sector =
	        (uint32_t)sector + (uint32_t)i;

	    uint8_t *destination =
	        buff + ((uint32_t)i * SD_SPI_BLOCK_SIZE);

	    if (SD_SPI_ReadBlock(
	            current_sector, destination) != HAL_OK)
	    {
	        return RES_ERROR;
	    }
	}

	return RES_OK;

  /* USER CODE END READ */
}

/**
  * @brief  Writes Sector(s)
  * @param  pdrv: Physical drive number (0..)
  * @param  *buff: Data to be written
  * @param  sector: Sector address (LBA)
  * @param  count: Number of sectors to write (1..128)
  * @retval DRESULT: Operation result
  */
#if _USE_WRITE == 1
DRESULT USER_write (
	BYTE pdrv,          /* Physical drive nmuber to identify the drive */
	const BYTE *buff,   /* Data to be written */
	DWORD sector,       /* Sector address in LBA */
	UINT count          /* Number of sectors to write */
)
{

	/* USER CODE BEGIN WRITE */

	(void)pdrv;
	(void)buff;
	(void)sector;
	(void)count;

	/* Escritura no implementada: solo lectura */
	return RES_WRPRT;

	/* USER CODE END WRITE */

}
#endif /* _USE_WRITE == 1 */

/**
  * @brief  I/O control operation
  * @param  pdrv: Physical drive number (0..)
  * @param  cmd: Control code
  * @param  *buff: Buffer to send/receive control data
  * @retval DRESULT: Operation result
  */
#if _USE_IOCTL == 1
DRESULT USER_ioctl (
	BYTE pdrv,      /* Physical drive nmuber (0..) */
	BYTE cmd,       /* Control code */
	void *buff      /* Buffer to send/receive control data */
)
{

	/* USER CODE BEGIN IOCTL */

	(void)pdrv;

	/* Verificar que la tarjeta este inicializada */
	if (!SD_SPI_IsReady())
	{
	    return RES_NOTRDY;
	}

	switch (cmd)
	{
	    case CTRL_SYNC:
	    {
	        /*
	         * No tenemos escrituras pendientes.
	         * Las lecturas SPI son bloqueantes.
	         */
	        return RES_OK;
	    }

	    case GET_SECTOR_COUNT:
	    {
	        if (buff == NULL)
	            return RES_PARERR;

	        /* Cantidad total de sectores */
	        *(DWORD *)buff =
	            (DWORD)SD_SPI_GetSectorCount();

	        return RES_OK;
	    }

	    case GET_SECTOR_SIZE:
	    {
	        if (buff == NULL)
	            return RES_PARERR;

	        /* Cada sector contiene 512 bytes */
	        *(WORD *)buff =
	            (WORD)SD_SPI_BLOCK_SIZE;

	        return RES_OK;
	    }

	    case GET_BLOCK_SIZE:
	    {
	        /*
	         * Tamaño del bloque de borrado no
	         * implementado. No formatearemos
	         * la tarjeta desde la STM32.
	         */
	        return RES_PARERR;
	    }

	    default:
	    {
	        return RES_PARERR;
	    }
	}

	/* USER CODE END IOCTL */

}
#endif /* _USE_IOCTL == 1 */

