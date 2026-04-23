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
#include "game_engine.h"
#include "game_fsm.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

// Llaves de control de jugador 1
#define P1_KEY_UP	     1
#define P1_KEY_DOWN		 2
#define P1_KEY_LEFT		 4
#define P1_KEY_RIGHT     8
#define P1_KEY_FIRE		 16

// Llaves de control de jugador 2
#define P2_KEY_UP	     1
#define P2_KEY_DOWN		 2
#define P2_KEY_LEFT		 4
#define P2_KEY_RIGHT     8
#define P2_KEY_FIRE		 16

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
SPI_HandleTypeDef hspi1;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */

uint16_t tilemap[TMP_Y_TILES][TMP_X_TILES] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 2, 3, 2, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 7, 0, 0, 0, 0, 0, 0, 0, 0, 4},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 5, 0, 0, 0, 0, 0, 0, 0, 0, 4},
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}
};

// Arreglo para mapear el índice al color
const uint16_t tile_colors[] = {
    COLOR_SKY,    // 0
    COLOR_GROUND, // 1
    COLOR_BLOCK,  // 2
    COLOR_DECO1,  // 3
    COLOR_DECO2,   // 4
	COLOR_BLOCK,  // 5
	COLOR_DECO1,  // 6
	COLOR_DECO2,   // 7
	COLOR_BLOCK,  // 8
	COLOR_DECO1,  // 9
	COLOR_DECO2   // 10
};

// Estado del juego
uint8_t uart_input[1] = {0};
uint16_t jump_index = 0;

// 1. DEFINICIÓN DE OBJETOS (Fuera de main para que sean globales)
// Usamos llaves anidadas para cada sub-estructura
Player p1 = {
    .id = 1,
    .sprite = { .x = 50, .y = 150, .w = 16, .h = 16, .direction = DIRECTION_LEFT},
    .health = { .current = 100, .max = 100 },
    .keyset = { .up = 0x01, .left = 0x02, .right = 0x04, .fire = 0x08 },
    .style  = { .color = COLOR_RED}
};

Player p2 = {
    .id = 2,
    .sprite = { .x = 250, .y = 150, .w = 16, .h = 16, .direction = DIRECTION_RIGHT },
    .health = { .current = 100, .max = 100 },
    .keyset = { .up = 0x10, .left = 0x20, .right = 0x40, .fire = 0x80 },
	.style  = { .color = COLOR_BLUE}
};

// Estilos de las barras (pueden ser constantes)
const BarStyle style_p1 = { .x = 5,  .y = 30, .w = 100, .h = 15, .color_full = 0x07E0, .color_empty = 0xF800, .inverted = 0 };
const BarStyle style_p2 = { .x = 215, .y = 30, .w = 100, .h = 15, .color_full = 0x07E0, .color_empty = 0xF800, .inverted = 1 };
const BarFont  font_p1  = { .text = "PLAYER 1", .x = 5, .y = 5, .fontSize = 2, .color = COLOR_BLACK, .background = COLOR_SKY};
const BarFont  font_p2  = { .text = "PLAYER 2", .x = 180, .y = 5, .fontSize = 2, .color = COLOR_BLACK, .background = COLOR_SKY};

uint16_t p1_jump_idx = 0;
uint16_t p2_jump_idx = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_SPI1_Init(void);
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
    //LCD_Clear(0x00); // Fondo negro

//    // 1. Configurar posición inicial del jugador
//    p1.sprite.xo = 50;
//    p1.sprite.yo = 50;
//    p1.sprite.x  = 50;
//    p1.sprite.y  = 50;
//
//    p2.sprite.xo = 100;
//	p2.sprite.yo = 500;
//	p2.sprite.x  = 100;
//	p2.sprite.y  = 50;
//
//    // 2. Inicializar proyectiles
//    initProjectiles();
//
//    // 3. Dibujar el mapa
//    renderTilemap(tilemap, tile_colors);
//
//    // 4. Escrubf udrbvagw
//    LCD_Print(font_p1.text, font_p1.x, font_p1.y, font_p1.fontSize, font_p1.color, font_p1.background);
//    LCD_Print(font_p2.text, font_p2.x, font_p2.y, font_p2.fontSize, font_p2.color, font_p2.background);
//
//    // 4. Activar la recepción por interrupción (IMPORTANTÍSIMO)
//    HAL_UART_Receive_IT(&huart2, uart_input, 1);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
//	  // -- A. Lógica de entradas --
//	  p1 = Input(uart_input[0], p1, tilemap, &p1_jump_idx);
//	  p2 = Input(uart_input[0], p2, tilemap, &p2_jump_idx);
//
//	  // Actualizar proyectiles y detectar colisiones
//	  updateProjectiles(&p1,&p2, tilemap);
//
//	  // --- B. RENDERIZADO ---
//	  // Solo dibujamos lo que cambió para no saturar el bus SPI
//	  renderPlayerOptimized(&p1);
//	  renderPlayerOptimized(&p2);
//	  renderProjectiles();
//	  RenderHPBar(p1.health.current, p1.health.max, style_p1);
//	  RenderHPBar(p2.health.current, p2.health.max, style_p2);
//
//	  // --- C. ACTUALIZACIÓN ---
//	  updatePlayerPos(&p1);
//	  updatePlayerPos(&p2);
//
//	  // Control de framerate (aprox 30-60 fps)
//	  HAL_Delay(16);

	  // ---------------- EJEMPLO FSM --------------------------

	  // --- B. EJECUTAR MÁQUINA DE ESTADOS ---
	  // Esta función vive en game_fsm.c y controla todo
	  GameStateMachine(uart_input[0]);

	  // --- C. CONTROL DE FRAMERATE (Sincronización) ---
	  // Aproximadamente 30-60 cuadros por segundo
	  // Esto evita que el juego corra a velocidades absurdas
	  HAL_Delay(33);

	  // (Opcional) Limpiar el input después de procesarlo para evitar repeticiones accidentales
	  // serial_input = 0;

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
