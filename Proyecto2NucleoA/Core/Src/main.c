/* USER CODE BEGIN Header */
/**
  *******************************************************************************
  * PROYECTO 2 - VIDEOJUEGO - NÚCLEO A
  ******************************************************************************
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * DESCRIPCIÓN: Este es el código de la núcleo A del proyecto 2 del curso
  * IE3054 (Electrónica Digital 2). En la librería game_engine se desarrollan
  * funciones para las siguientes funciones
  * - Detección de colisiones
  * - Física del jugador
  * - Controles
  * - Gráficas de Pantalla
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ili9341.h"
#include "bitmaps.h"
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef struct
{
	float xo;
	float yo;
    float x;
    float y;
    float w;
    float h;
} Sprite;

typedef struct
{
    float x;
    float y;
    float w;
    float h;
} CollissionBox;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define TILE_SIZE 			16
#define SCREEN_WIDTH_PX 	240  //320
#define SCREEN_HEIGHT_PX	240
#define SCREEN_TILES_WIDTH  15 //20
#define SCREEN_TILES_HEIGHT 15

// Definición de colores (RGB565)
#define COLOR_SKY        0x07FF  // Celeste
#define COLOR_GROUND     0x0400  // Verde oscuro (Suelo)
#define COLOR_BLOCK      0xF800  // Rojo (Bloques tipo 2)
#define COLOR_DECO1      0xFFE0  // Amarillo (Decoración 3)
#define COLOR_DECO2      0xF81F  // Magenta (Decoración 4)


#define COLOR_PLAYER     0x0000  // Jugador

#define KEY_UP			 1
#define KEY_DOWN		 2
#define KEY_LEFT		 4
#define KEY_RIGHT		 8

#define COLLIDING_SCREEN_TOP    1
#define COLLIDING_SCREEN_BOTTOM	2
#define COLLIDING_SCREEN_LEFT	3
#define COLLIDING_SCREEN_RIGHT	4

#define MAP_WIDTH 240
#define MAP_HEIGHT 15
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
// Digital Command/Data (D/C) - Pin de control
#define LCD_DC_H()             (GPIOA->BSRR = GPIO_PIN_9)          // D/C en Alto (Datos)
#define LCD_DC_L()             (GPIOA->BSRR = (uint32_t)GPIO_PIN_9 << 16) // D/C en Bajo (Comando)

// Chip Select (CS) - Pin de habilitación
#define LCD_CS_H()             (GPIOB->BSRR = GPIO_PIN_6)          // CS en Alto (Desactivar)
#define LCD_CS_L()             (GPIOB->BSRR = (uint32_t)GPIO_PIN_6 << 16) // CS en Bajo (Activar)
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
SPI_HandleTypeDef hspi1;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
extern const uint16_t fondo[];

const int tilemap[15][240] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 2, 2, 2, 0, 0, 0, 2, 2, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 0, 0, 0, 0, 2, 3, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 2, 2, 0, 0, 0, 0, 0, 3, 0, 0, 3, 0, 0, 3, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 0, 0, 0, 0, 0, 3, 0, 0, 3, 0, 0, 3, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 8, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 2, 3, 2, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 7, 0, 0, 0, 0, 0, 0, 0, 0, 6, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 8, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 8, 8, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 7, 0, 0, 0, 0, 0, 0, 4, 5, 0, 0, 0, 0, 0, 0, 0, 0, 4, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 8, 0, 0, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0, 8, 8, 8, 0, 0, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 8, 8, 8, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 7, 0, 0, 0, 0, 0, 0, 0, 0, 4, 5, 0, 0, 0, 0, 0, 0, 4, 5, 0, 0, 0, 0, 0, 0, 0, 0, 4, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 8, 8, 0, 0, 8, 8, 8, 0, 0, 0, 0, 0, 0, 8, 8, 8, 8, 0, 0, 8, 8, 8, 0, 0, 0, 0, 0, 6, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 7, 0, 8, 8, 8, 8, 8, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 5, 0, 0, 0, 0, 0, 0, 0, 0, 4, 5, 0, 0, 0, 0, 0, 0, 4, 5, 0, 0, 0, 0, 0, 0, 0, 0, 4, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 8, 8, 8, 0, 0, 8, 8, 8, 8, 0, 0, 0, 0, 8, 8, 8, 8, 8, 0, 0, 8, 8, 8, 8, 0, 0, 0, 0, 4, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 5, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 9}
};

// Arreglo para mapear el índice al color
const uint16_t tile_colors[] = {
    COLOR_SKY,    // 0
    COLOR_GROUND, // 1
    COLOR_BLOCK,  // 2
    COLOR_DECO1,  // 3
    COLOR_DECO2   // 4
};

uint8_t uart_input[1];

uint8_t x_input = 0;
uint8_t y_input = 0;

Sprite 		  Player = {0,0,0,0, TILE_SIZE, 2*TILE_SIZE};
CollissionBox PlayerCollissionBox = {0,0, TILE_SIZE, 2*TILE_SIZE};

CollissionBox wallBoxes[100]; // Un array para guardar las cajas sólidas
int wallCount = 0;

// Salto parabólico: 10 pasos de subida, 1 de pausa (ápice), 10 de bajada
// Salto más alto: ~48 píxeles de altura total
const int8_t jump_lut[] = {
    -9, -8, -7, -6, -5, -4, -3, -2, -1, -1, -1, 0, // Subida potente (12 pasos)
     0,                                            // Ápice (punto muerto)
     0,  1,  1,  1,  2,  3,  4,  5,  6,  7,  8,  9  // Bajada acelerada (12 pasos)
};

uint8_t displayed_tiles[SCREEN_TILES_HEIGHT][SCREEN_TILES_WIDTH];

// ... tus otras variables ...
uint8_t last_offset_x = 255; // Inicializar con un valor imposible
// Asegúrate que displayed_tiles esté inicializado en un valor que no sea un tile (ej. 255)
// para forzar el primer dibujo.
void initTileCache() {
    for(int i=0; i<SCREEN_TILES_HEIGHT; i++) {
        for(int j=0; j<SCREEN_TILES_WIDTH + 1; j++) {
            displayed_tiles[i][j] = 255;
        }
    }
}


#define JUMP_STEPS (sizeof(jump_lut) / sizeof(jump_lut[0]))

int8_t jumpIndex = -1;  // -1 significa "en reposo"
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_SPI1_Init(void);
/* USER CODE BEGIN PFP */
void renderTilemap(float camera_x);
void controlProcessing(void);
uint8_t checkScreenCollission(CollissionBox b);
void Physics(void);
void buildCollisionMap(void);
uint8_t checkAABBCollission(CollissionBox A, CollissionBox B);
uint8_t isCollidingWithMap(CollissionBox box);
uint8_t isGrounded(CollissionBox box);
void renderTilemapBurst(float camera_x);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// Trazar el tilemap
void renderTilemap(float camera_x) {

    // Columna de inicio en tilemap (matriz)
    uint32_t start_col = (uint32_t)((int)camera_x / TILE_SIZE);

    // Offset horizontal respectro a matriz
    uint16_t offset_x = (uint16_t)((int)camera_x % TILE_SIZE);

    // Si el offset cambia, el cache por posición de pantalla queda invalidado
    // porque todo se movió físicamente.
    uint8_t force_redraw = (offset_x != last_offset_x);
    // Esto evita que el mapa deba redibujarse si el jugador no se mueve

    // Matriz temporal para marcar qué tiles ya se dibujaron en un batch vertical
    // SCREEN_TILES_WIDTH + 1 para cubrir el tile extra del scroll
    static uint8_t rendered_in_batch[SCREEN_TILES_HEIGHT][SCREEN_TILES_WIDTH + 1];
    memset(rendered_in_batch, 0, sizeof(rendered_in_batch));

    // Iterar sobre la porción del tilemap que se muestra en la pantalla
    for (uint8_t idy = 0; idy < SCREEN_TILES_HEIGHT; idy++) {
        for (uint8_t idx = 0; idx <= SCREEN_TILES_WIDTH; ) {

            // Si este tile ya fue dibujado por un batch vertical de una fila superior, saltar
            if (rendered_in_batch[idy][idx]) {
                idx++;
                continue;
            }

            // Columna del tilemap iterada
            uint32_t map_x = start_col + idx;

            // -- Tile iterado --
            // Si la posición dentro del mapa excede el tamaño del mapa, se dibuja el tile 0 (cielo).
            // Se usa un operador ternario (un if de una línea) para lograr esta condicional.
            uint8_t current_tile = (map_x < MAP_WIDTH) ? tilemap[idy][map_x] : 0;

            // Verificar si el tile necesita ser redibujado
            if (force_redraw || current_tile != displayed_tiles[idy][idx]) {

                // --- INICIO DEL BATCHING ---
                // Batching: Agrupamiento de arreglos rectangulares de tiles

                // Contador de tiles que pertenecen al batch (Horizontal)
                uint8_t batch_w = 1;

                // -- Buscar cuántos tiles a la derecha son iguales Y también necesitan redibujo --
                while ((idx + batch_w) <= SCREEN_TILES_WIDTH) {
                    uint32_t next_map_x = start_col + idx + batch_w;
                    uint8_t next_tile = (next_map_x < MAP_WIDTH) ? tilemap[idy][next_map_x] : 0;

                    if (next_tile == current_tile && (force_redraw || next_tile != displayed_tiles[idy][idx + batch_w])) {
                        batch_w++;
                    } else {
                        break;
                    }
                }

                // --- BATCHING VERTICAL ---
                // Ahora buscamos si las filas de abajo tienen exactamente el mismo segmento de tiles
                uint8_t batch_h = 1;
                while ((idy + batch_h) < SCREEN_TILES_HEIGHT) {
                    uint8_t row_match = 1;

                    for (uint8_t b = 0; b < batch_w; b++) {
                        uint32_t v_map_x = start_col + idx + b;
                        uint8_t v_tile = (v_map_x < MAP_WIDTH) ? tilemap[idy + batch_h][v_map_x] : 0;

                        // Si el tile de abajo es diferente o ya está bien en el cache, rompemos el batch vertical
                        if (v_tile != current_tile || (!force_redraw && v_tile == displayed_tiles[idy + batch_h][idx + b])) {
                            row_match = 0;
                            break;
                        }
                    }

                    if (row_match) {
                        batch_h++;
                    } else {
                        break;
                    }
                }

                // Dibujar el bloque completo (Batch Rectangular)
                int16_t x_pos = (idx * TILE_SIZE) - offset_x;
                int16_t y_pos = idy * TILE_SIZE;
                uint16_t color = tile_colors[current_tile];

                // Una sola llamada a la LCD para 'w * h' tiles
                //FillRect(x_pos, y_pos, TILE_SIZE * batch_w, TILE_SIZE * batch_h, 0x00F000);
                //HAL_Delay(1);
                FillRect(x_pos, y_pos, TILE_SIZE * batch_w, TILE_SIZE * batch_h, color);

                // Actualizamos el cache y la marca de "procesado" para todo el rectángulo
                for (uint8_t h = 0; h < batch_h; h++) {
                    for (uint8_t w = 0; w < batch_w; w++) {
                        displayed_tiles[idy + h][idx + w] = current_tile;
                        rendered_in_batch[idy + h][idx + w] = 1;
                    }
                }

                idx += batch_w; // Saltamos los tiles ya procesados horizontalmente
            } else {
                idx++; // Si no cambió, pasamos al siguiente
            }
        }
    }
    last_offset_x = offset_x;
}

void renderTilemapBurst(float camera_x) {
    uint32_t start_col = (uint32_t)((int)camera_x / TILE_SIZE);
    uint16_t offset_x = (uint16_t)((int)camera_x % TILE_SIZE);

    // Buffer de una sola línea de píxeles (640 bytes en RAM)
    // Usamos uint16_t para manejar los colores RGB565 directamente
    static uint16_t line_buffer[SCREEN_WIDTH_PX];

    // Iteramos por cada fila de píxeles de la pantalla (no por tiles)
    for (uint16_t y = 0; y < (SCREEN_TILES_HEIGHT * TILE_SIZE); y++) {

        // 1. Reconstrucción de la línea en RAM (Súper rápido)
        uint8_t idy = y / TILE_SIZE; // Fila de la matriz tilemap

        for (uint16_t x = 0; x < SCREEN_WIDTH_PX; x++) {
            uint32_t map_x = start_col + ((x + offset_x) / TILE_SIZE);
            uint8_t tile = (map_x < MAP_WIDTH) ? tilemap[idy][map_x] : 0;
            line_buffer[x] = tile_colors[tile];
        }

        // 2. Definir ventana para la línea actual (Burst de una sola fila)
        SetWindows(0, y, SCREEN_WIDTH_PX - 1, y);

        LCD_DC_H();
        LCD_CS_L();

        // 3. Envío en ráfaga a nivel de registros
        volatile uint8_t *spi_dr = (volatile uint8_t *)&SPI1->DR;

        for (uint16_t i = 0; i < SCREEN_WIDTH_PX; i++) {
            uint16_t color = line_buffer[i];

            // Byte alto
            while (!(SPI1->SR & SPI_SR_TXE));
            *spi_dr = (uint8_t)(color >> 8);

            // Byte bajo
            while (!(SPI1->SR & SPI_SR_TXE));
            *spi_dr = (uint8_t)color;
        }

        while (SPI1->SR & SPI_SR_BSY);
        LCD_CS_H();
    }
}

void drawSprite(Sprite s, uint16_t c)
{
	// 1. Dibujar fondo sobre la posición anterior del sprite
	FillRect(s.xo, s.yo, s.w, s.h, COLOR_SKY);

	// 2. Dibujar sprite reposicionada
	FillRect(s.x, s.y,s.w, s.h, c);
}

uint8_t isGrounded(CollissionBox box) {
    box.y += 1; // Bajamos la caja un píxel imaginario
    return isCollidingWithMap(box);
}

void controlProcessing(void) {
    uint8_t input = uart_input[0];
    CollissionBox nextPos = PlayerCollissionBox;

    // --- MOVIMIENTO HORIZONTAL (Eje X) ---
    if (input & KEY_LEFT)  nextPos.x -= 2;
    if (input & KEY_RIGHT) nextPos.x += 2;

    if (!isCollidingWithMap(nextPos)) {
        Player.x = nextPos.x;
        PlayerCollissionBox.x = nextPos.x;
    }

    // --- LÓGICA DE SALTO (Eje Y) ---
    if (jumpIndex == -1) {
        // Si no está saltando, checkear si quiere empezar (W y suelo)
        if ((input & KEY_UP) && isGrounded(PlayerCollissionBox)) {
            jumpIndex = 0;
        } else {
            // Gravedad constante cuando no salta (para caer de plataformas)
            nextPos.y += 2;
            if (!isCollidingWithMap(nextPos)) {
                Player.y = nextPos.y;
            }
        }
    } else {
        // Estamos ejecutando la LUT
        nextPos.y += jump_lut[jumpIndex];

        if (!isCollidingWithMap(nextPos)) {
            Player.y = nextPos.y;
            jumpIndex++;

            // Si terminamos la tabla, el salto acaba
            if (jumpIndex >= JUMP_STEPS) jumpIndex = -1;
        } else {
            // Si choca con el techo (valor < 0) o suelo (valor > 0)
            jumpIndex = -1;
        }
    }

    PlayerCollissionBox.y = Player.y;
}

void Physics(void)
{
	uint8_t col = checkScreenCollission(PlayerCollissionBox);
	if(col != COLLIDING_SCREEN_BOTTOM) Player.y += 1;
}

uint8_t checkScreenCollission(CollissionBox box)
{
    if (box.y <= 0)                      	return COLLIDING_SCREEN_TOP;
    if (box.y + box.h >= SCREEN_HEIGHT_PX)  return COLLIDING_SCREEN_BOTTOM;
    if (box.x <= 0)                      	return COLLIDING_SCREEN_LEFT;
    if (box.x + box.w >= SCREEN_WIDTH_PX)   return COLLIDING_SCREEN_RIGHT;
    return 0;
}

uint8_t checkAABBCollission(CollissionBox A, CollissionBox B)
{
    // Verificamos las 4 condiciones donde NO puede haber colisión:

    if (A.x > (B.x + B.w)) return 0; 	// 1. ¿A está a la derecha de B?
    if ((A.x + A.w) < B.x) return 0;	// 2. ¿A está a la izquierda de B?
    if (A.y > (B.y + B.h)) return 0;	// 3. ¿A está debajo de B?
    if ((A.y + A.h) < B.y) return 0;	// 4. ¿A está arriba de B?

    // Si no se cumplió ninguna de las anteriores, las cajas se solapan
    return 1;
}

void buildCollisionMap(void) {
    wallCount = 0;
    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            if (tilemap[y][x] == 1) { // Si es una pared
                wallBoxes[wallCount].x = x * TILE_SIZE;
                wallBoxes[wallCount].y = y * TILE_SIZE;
                wallBoxes[wallCount].w = TILE_SIZE;
                wallBoxes[wallCount].h = TILE_SIZE;
                wallCount++;
            }
        }
    }
}

uint8_t isCollidingWithMap(CollissionBox box) {
    // Calculamos los bordes de la caja en coordenadas del tilemap
    int left   = box.x / TILE_SIZE;
    int right  = (box.x + box.w - 1) / TILE_SIZE;
    int top    = box.y / TILE_SIZE;
    int bottom = (box.y + box.h - 1) / TILE_SIZE;

    // Revisar las esquinas de la caja dentro de la matriz
    if (tilemap[top][left] != 0) return 1;    // Esquina superior izquierda
    if (tilemap[top][right] != 0) return 1;   // Esquina superior derecha
    if (tilemap[bottom][left] != 0) return 1; // Esquina inferior izquierda
    if (tilemap[bottom][right] != 0) return 1;// Esquina inferior derecha

    return 0; // No hay colisión
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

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
  MX_USART2_UART_Init();
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */
    LCD_Init();
    LCD_Clear(0x00); // Fondo negro

    // 1. Configurar posición inicial del jugador
    Player.x = 10;
    Player.y = 10;
    Player.xo = 10;
    Player.yo = 10;

    // 2. Configurar su caja de colisiones inicial (Tamaño 8x8 por ejemplo)
    PlayerCollissionBox.x = Player.x;
    PlayerCollissionBox.y = Player.y;
    PlayerCollissionBox.w = 8;
    PlayerCollissionBox.h = 8;

    // 3. Dibujar el mapa por primera vez
    renderTilemap(0);

    // 4. Activar la recepción por interrupción (IMPORTANTÍSIMO)
    HAL_UART_Receive_IT(&huart2, uart_input, 1);

    // Scroll automático del mapa
    float pos_x = 0;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
//	  // A. Guardamos la posición actual como "vieja" antes de movernos
//	  Player.xo = Player.x;
//	  Player.yo = Player.y;
//
//	  // B. Procesamos el movimiento y las colisiones
//	  // Esta función ahora usa los bits de uart_input[0] y chequea el Tilemap
//	  controlProcessing();
//
//	  // C. Renderizado optimizado
//	  // Solo redibujamos si el jugador realmente cambió de posición
//	  if (Player.x != Player.xo || Player.y != Player.yo)
//	  {
//		  // Aquí tu función de dibujo debería borrar la posición vieja
//		  // (Player.xo, Player.yo) y pintar la nueva (Player.x, Player.y)
//		  drawSprite(Player, COLOR_PLAYER);
//
//	  }
//
//	  // D. Control de framerate
//	  // Un pequeño delay para que el juego no corra a velocidad luz
//	  HAL_Delay(15);

	  // --- ANIMACIÓN DE SCROLL AUTOMÁTICO ---

	        // Incremento de posición (Velocidad de scroll)
	        // 3.0f es una velocidad decente para notar la fluidez.
	        // Si el bus SPI es muy rápido, puedes subirlo a 5.0f.
	  	  pos_x += 5.0f;

	        // Lógica de "Loop" del mapa:
	        // Si llegamos al final del mapa (MAP_WIDTH * TILE_SIZE), restamos el ancho de pantalla
	        // para que no intente dibujar fuera de los límites de la matriz tilemap.
	        if (pos_x >= (uint32_t)((MAP_WIDTH - SCREEN_TILES_WIDTH) * TILE_SIZE)) {
	            pos_x = 0;
	        }

	        // Llamada al renderizado con Batching 2D y Caching
	  	  renderTilemapBurst(pos_x);

	        // Opcional: Dibujar al jugador en una posición fija de la pantalla
	        // para ver cómo el mundo se mueve "debajo" de él.
	        // drawSprite(Player, COLOR_PLAYER);

	        // Sincronización básica:
	        // Un delay pequeño ayuda a estabilizar los FPS y evitar "tearing" visual.
	        HAL_Delay(10);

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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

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
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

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
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LCD_RESET_GPIO_Port, LCD_RESET_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, LCD_CS_Pin|SD_CS_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LCD_RESET_Pin */
  GPIO_InitStruct.Pin = LCD_RESET_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(LCD_RESET_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LCD_DC_Pin */
  GPIO_InitStruct.Pin = LCD_DC_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(LCD_DC_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : LCD_CS_Pin SD_CS_Pin */
  GPIO_InitStruct.Pin = LCD_CS_Pin|SD_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    // Reenvía el caracter recibido a la PC para confirmar
    HAL_UART_Transmit(&huart2, uart_input, 1, 10);

    HAL_UART_Receive_IT(&huart2, uart_input, 1);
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
