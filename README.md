
# STM32 Game Boy

![Language](https://img.shields.io/badge/Language-C-blue)
![Platform](https://img.shields.io/badge/Platform-STM32F429-green)
![RTOS](https://img.shields.io/badge/RTOS-FreeRTOS-orange)
![Version](https://img.shields.io/badge/Version-1.0.0-blue)
![Games](https://img.shields.io/badge/Games-10-success)

Consola de videojuegos embebida desarrollada sobre la placa
STM32F429I-DISC1, capaz de almacenar, instalar y ejecutar
diez videojuegos independientes mediante una microSD y
un bootloader personalizado.

El proyecto integra sistemas operativos de tiempo real,
gestión de memoria, protocolos de comunicación, procesamiento
gráfico y programación de sistemas embebidos en lenguaje C.

## Características principales

- Diez videojuegos ejecutados de forma nativa.
- Bootloader personalizado V5 Visual.
- Instalación dinámica de videojuegos desde una microSD.
- Interfaz gráfica con tres páginas de navegación.
- Pantalla de carga con barra de progreso.
- Controles mediante pantalla táctil, joystick y botón.
- Retroalimentación sonora mediante buzzer.
- Verificación de integridad mediante CRC32.
- Gestión de tareas mediante FreeRTOS.
- Inicio rápido de videojuegos previamente instalados.

## Hardware

| Componente | Especificación |
|---|---|
| Placa | STM32F429I-DISC1 |
| Microcontrolador | STM32F429ZIT6 |
| Procesador | ARM Cortex-M4 |
| Memoria Flash | 2 MB |
| SDRAM externa | 8 MB |
| Pantalla | TFT LCD 240 x 320 |
| Control táctil | STMPE811 |
| Almacenamiento | MicroSD FAT32 |
| Controles | Joystick analógico y botón |
| Audio | Buzzer mediante PWM |

## Periféricos

| Periférico | Aplicación |
|---|---|
| SPI4 | Comunicación con la microSD |
| SPI5 | Configuración de la pantalla LCD |
| LTDC | Control y actualización de la pantalla |
| I2C3 | Comunicación con el controlador táctil |
| ADC | Lectura de los ejes del joystick |
| GPIO | Lectura de botones |
| TIM3 | Generación de sonido mediante PWM |
| FMC | Acceso a la SDRAM externa |
| RTC | Registros de respaldo para solicitar videojuegos |
| CRC | Verificación de integridad |

## Arquitectura del sistema

El sistema está dividido en tres componentes principales:

1. Bootloader: administra la instalación, validación y
   ejecución de los videojuegos.
2. Menú: proporciona la interfaz gráfica y permite
   seleccionar los videojuegos.
3. Videojuegos: aplicaciones independientes compiladas
   para una región compartida de memoria Flash.

### Distribución de memoria Flash

| Región | Dirección inicial | Dirección final | Capacidad |
|---|---|---|---|
| Bootloader | 0x08000000 | 0x0801FFFF | 128 KiB |
| Menú | 0x08020000 | 0x080FFFFF | 896 KiB |
| Videojuego | 0x08100000 | 0x081FFFFF | 1 MiB |

Los videojuegos comparten una misma región de ejecución.
Solo un videojuego permanece instalado simultáneamente,
lo que permite superar las limitaciones de almacenamiento
interno del microcontrolador.

## Bootloader V5 Visual

El bootloader administra el proceso de instalación y
ejecución de los videojuegos sin necesidad de conectar
la consola a una computadora.

```mermaid
flowchart TD
    A[Encendido o reinicio] --> B[Bootloader]
    B --> C{Solicitud de juego}
    C -->|No| D[Menú principal]
    D --> E[Seleccionar videojuego]
    E --> F[Guardar ID y reiniciar]
    F --> B
    C -->|Sí| G{Juego instalado válido}
    G -->|Sí| M[Ejecutar videojuego]
    G -->|No| H[Leer BIN desde microSD]
    H --> I[Almacenar temporalmente en SDRAM]
    I --> J[Validar tamaño y CRC32]
    J --> K[Programar memoria Flash]
    K --> L[Verificar instalación]
    L --> M
    M --> N[Botón USER]
    N --> B
```

### Optimizaciones

- Comunicación SPI de hasta 16 MHz en el bootloader.
- Lectura de múltiples sectores mediante CMD18.
- Almacenamiento temporal de binarios en SDRAM.
- Validación mediante CRC32 por hardware.
- Detección de videojuegos previamente instalados.
- Reducción de operaciones innecesarias de borrado y escritura.

## Almacenamiento microSD

La microSD utiliza el sistema de archivos FAT32,
administrado mediante FatFs y un controlador SPI.

Contiene las imágenes del menú en formato RAW RGB565
y los binarios de los diez videojuegos.

Las imágenes son precargadas en SDRAM para reducir
el tiempo de navegación entre las páginas del menú.

Los videojuegos no se ejecutan directamente desde la
microSD: se instalan en la memoria Flash interna y se
ejecutan como aplicaciones nativas del microcontrolador.

## FreeRTOS

FreeRTOS permite organizar la ejecución de tareas
independientes y administrar su comunicación mediante
la interfaz CMSIS-RTOS2.

En el menú se utilizan tareas para gestionar la entrada
táctil y la navegación, junto con colas de mensajes y
mecanismos de sincronización.

En varios videojuegos se separan las responsabilidades
de entrada, lógica y renderizado mediante tareas
independientes.

La implementación específica puede variar entre juegos.

## Catálogo de videojuegos

| ID | Videojuego | Archivo |
|---|---|---|
| 01 | Cyber Virus | GAME01.BIN |
| 02 | Beat Rush | GAME02.BIN |
| 03 | Bit by Bit | GAME03.BIN |
| 04 | Jump.EXE | GAME04.BIN |
| 05 | Pop Protocol | GAME05.BIN |
| 06 | TicDogCat | GAME06.BIN |
| 07 | Run404 | GAME07.BIN |
| 08 | Data Worm | GAME08.BIN |
| 09 | Pixel Rally | GAME09.BIN |
| 10 | Glitch Galaxy | GAME10.BIN |

## Estructura del repositorio

```text
stm32-gameboy/
├── bootloader/   # Bootloader V5 Visual
├── menu/         # Menú principal
├── games/        # Código fuente de los videojuegos
├── firmware/     # Firmware HEX funcional
├── microsd/      # Imágenes RAW y videojuegos BIN
├── docs/         # Documentación técnica
├── .gitignore
└── README.md
```

## Instalación

### Requisitos

- STM32F429I-DISC1.
- STM32CubeIDE.
- STM32CubeProgrammer.
- MicroSD formateada en FAT32 con MBR.
- Periféricos y conexiones correspondientes.

### Procedimiento

1. Copiar el contenido de `microsd/` a la raíz de
   la tarjeta microSD.
2. Conectar la STM32 mediante ST-LINK.
3. Programar el HEX del bootloader incluido en `firmware/`.
4. Programar el HEX del menú sin realizar un borrado
   completo de la memoria Flash.
5. Desconectar la alimentación e insertar la microSD.
6. Encender la consola y seleccionar un videojuego.

Los proyectos fuente pueden abrirse individualmente
desde STM32CubeIDE.

## Tecnologías utilizadas

- C
- ARM Cortex-M4
- STM32 HAL
- FreeRTOS
- CMSIS-RTOS2
- FatFs
- STM32CubeIDE
- STM32CubeMX
- STM32CubeProgrammer
- Git y GitHub

## Desarrolladores
- Danna Cristina Castro Hernández
- César Andrés Zuleta Malanco 
