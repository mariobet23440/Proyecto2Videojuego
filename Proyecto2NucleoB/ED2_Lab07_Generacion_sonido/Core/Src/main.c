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
  * Autor: David Carranza
  * Carnet: 23979
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* USER CODE BEGIN PTD */
typedef enum {
    ESTADO_MENU,
    ESTADO_JUGANDO,
    ESTADO_VICTORIA,
    ESTADO_DERROTA
} GameState_t;

typedef struct {
    uint16_t frequency;
    uint16_t duration_ms;
} Note;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
DAC_HandleTypeDef hdac;
DMA_HandleTypeDef hdma_dac1;

SPI_HandleTypeDef hspi2;

TIM_HandleTypeDef htim3;
TIM_HandleTypeDef htim6;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
volatile uint8_t estado_actual = ESTADO_MENU;


// --- FRECUENCIAS ---
#define REST      0
#define NOTE_AS3  233 // sib
#define NOTE_C4   262
#define NOTE_CS4  277 // do#
#define NOTE_D4   294
#define NOTE_DS4  311 // re#
#define NOTE_F4   349
#define NOTE_FS4  370 // fa#
#define NOTE_G4   392
#define NOTE_GS4  415 // sol#
#define NOTE_A4   440
#define NOTE_AS4  466 // sib
#define NOTE_B4   494
#define NOTE_C5   523
#define NOTE_CS5  554 // DO#
#define NOTE_D5   587
#define NOTE_DS5  622 // RE#
#define NOTE_F5   698
#define NOTE_FS5  740 // FA#
#define NOTE_GS5  831 // SOL#
#define NOTE_A5   880
#define NOTE_AS5  932 // SIB
#define NOTE_B5   988

// --- TIEMPOS RITMICOS (BPM 130) ---
#define T_N   350  // Negra
#define T_C   175  // Corchea
#define T_S   87   // Semicorchea
#define T_P   525  // Negra con puntillo

// Tabla senoidal de 32 muestras para una calidad de audio superior
/*const uint8_t sine_table[32] = {
    128, 153, 177, 199, 219, 234, 246, 253, 255, 253, 246, 234, 219, 199, 177, 153,
    128, 103, 79, 57, 37, 22, 10, 3, 0, 3, 10, 22, 37, 57, 79, 103
};*/

// --- ESTRUCTURA DE LA CANCION: BEN 10 ---
Note cancion_ben10[] = {
    // [INTRO]
    {NOTE_AS4, T_N}, {NOTE_A4, T_N}, {NOTE_F4, T_N}, {NOTE_D4, T_N},
    {NOTE_AS3, T_S}, {NOTE_AS3, T_S}, {NOTE_AS3, T_S}, {NOTE_AS3, T_S}, {NOTE_AS3, T_S}, {NOTE_AS3, T_S},

    // [VERSO A]
    {NOTE_GS4, T_C}, {NOTE_AS4, T_C}, {NOTE_AS4, T_C}, {NOTE_CS5, T_N},
    {NOTE_FS4, T_C}, {NOTE_GS4, T_C}, {NOTE_GS4, T_C}, {NOTE_AS4, T_N},
    {NOTE_DS4, T_C}, {NOTE_FS4, T_C}, {NOTE_FS4, T_C}, {NOTE_GS4, T_C}, {NOTE_DS4, T_C}, {NOTE_DS4, T_N},

    {NOTE_GS4, T_C}, {NOTE_AS4, T_C}, {NOTE_AS4, T_C}, {NOTE_CS5, T_N},
    {NOTE_FS4, T_C}, {NOTE_GS4, T_C}, {NOTE_GS4, T_C}, {NOTE_AS4, T_N},
    {NOTE_DS4, T_C}, {NOTE_FS4, T_C}, {NOTE_FS4, T_C}, {NOTE_GS4, T_C}, {NOTE_DS4, T_C}, {NOTE_DS4, T_C}, {NOTE_CS4, T_N},

    // [VERSO A] CLIMAX
    {NOTE_GS4, T_C}, {NOTE_AS4, T_C}, {NOTE_CS5, T_C}, {NOTE_CS5, T_C}, {NOTE_AS4, T_C}, {NOTE_DS5, T_C}, {NOTE_CS5, T_N},
    {NOTE_AS4, T_C}, {NOTE_GS4, T_S}, {NOTE_FS4, T_S}, {NOTE_GS4, T_S}, {NOTE_FS4, T_S}, {NOTE_DS4, T_C}, {NOTE_CS4, T_N},
    {NOTE_FS4, T_N}, {NOTE_DS4, T_N}, // ¡BEN 10!

    {NOTE_FS4, T_C}, {NOTE_GS4, T_C}, {NOTE_AS4, T_C}, {NOTE_CS5, T_N},

    // [ESTRIBILLO]
    {NOTE_CS5, T_C}, {NOTE_B4, T_C}, {NOTE_AS4, T_C}, {NOTE_GS4, T_C}, {NOTE_FS4, T_C}, {NOTE_DS4, T_C}, {NOTE_FS4, T_C}, {NOTE_FS4, T_C}, {NOTE_FS4, T_N},
    {NOTE_CS5, T_C}, {NOTE_B4, T_C}, {NOTE_AS4, T_C}, {NOTE_GS4, T_C}, {NOTE_FS4, T_C}, {NOTE_DS4, T_C}, {NOTE_FS4, T_C}, {NOTE_FS4, T_C}, {NOTE_FS4, T_N},
    {NOTE_CS5, T_C}, {NOTE_B4, T_C}, {NOTE_AS4, T_C}, {NOTE_GS4, T_C}, {NOTE_FS4, T_C}, {NOTE_DS4, T_C}, {NOTE_B4, T_C}, {NOTE_B4, T_C}, {NOTE_B4, T_N},

    // Final Estribillo
    {NOTE_CS5, T_S}, {NOTE_CS5, T_S}, {NOTE_CS5, T_S}, {NOTE_CS5, T_S}, {NOTE_CS5, T_S}, {NOTE_CS5, T_S},
    {NOTE_CS5, T_C}, {NOTE_CS5, T_C}, {NOTE_C5, T_C}, {NOTE_C5, T_C}, {NOTE_CS5, T_N},
    {NOTE_AS4, T_N}, {NOTE_FS4, T_N}, // ¡BEN 10!

    // [INSTRUMENTAL]
    {NOTE_FS4, T_C}, {NOTE_FS4, T_C}, {NOTE_FS4, T_N},
    {NOTE_FS4, T_C}, {NOTE_FS4, T_C}, {NOTE_DS4, T_C}, {NOTE_DS4, T_N},
    {NOTE_FS4, T_C}, {NOTE_FS4, T_C}, {NOTE_FS4, T_N},
    {NOTE_FS4, T_C}, {NOTE_FS4, T_C}, {NOTE_DS4, T_C}, {NOTE_DS4, T_N},
    {NOTE_FS4, T_C}, {NOTE_FS4, T_C}, {NOTE_FS4, T_C}, {NOTE_FS4, T_N},

    // [OUTRO]
    {NOTE_B4, T_C}, {NOTE_AS4, T_C}, {NOTE_GS4, T_C}, {NOTE_FS4, T_C}, {NOTE_GS4, T_C}, {NOTE_FS4, T_C}, {NOTE_DS4, T_C}, {NOTE_DS4, T_N},

    {REST, 0}
};

// Oogway Ascends (Ejemplo para Victoria/Pausa)
Note cancion_oogway[] = {
    {NOTE_D4, 600}, {NOTE_F4, 600}, {NOTE_D5, 600}, {NOTE_C5, 600}, {NOTE_A4, 1200}, {REST, 0}
};

// Punteros para la lógica de estados
Note *musica_menu = cancion_ben10;
Note *musica_combate = cancion_ben10;
Note *musica_victoria = cancion_oogway;

// Buffer para UART
uint8_t buffer[1];
uint8_t comando;
uint8_t the_breaker;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_TIM3_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_DAC_Init(void);
static void MX_TIM6_Init(void);
static void MX_SPI2_Init(void);
/* USER CODE BEGIN PFP */
void UART_Print(char *msg);
void Play_Song_DAC(Note *song);
void Play_Song_PWM(Note *song, uint8_t breaker);
void OutputLogic(uint8_t current_state);
uint8_t TransitionTable(uint8_t current_state, uint8_t input);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void UART_Print(char *msg) {
    HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), 100);
}

/**
  * @brief  Reproductor de música mediante PWM.
  * @param  song: Puntero al arreglo de notas.
  */
void Play_Song_PWM(Note *song, uint8_t expected_state) {
    // 1. Iniciamos el PWM en el Timer 3 Canal 1
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);

    for (int i = 0; song[i].duration_ms != 0; i++) {
        // Condición para terminar el bucle inmediatamente
    	if(estado_actual != expected_state) break;


    	uint16_t freq = song[i].frequency;
        uint16_t dur = song[i].duration_ms;

        if (freq == REST) {
            // Silencio: Duty Cycle al 0%
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0);
        }
        else {
            /* 2. CÁLCULO DEL PERIODO (ARR)
               F_timer = 1,000,000 Hz (Prescaler 83 en bus de 84MHz)
               ARR = (F_timer / F_nota) - 1
            */
            uint32_t arr_value = (1000000 / freq) - 1;

            __HAL_TIM_SET_AUTORELOAD(&htim3, arr_value);

            // Duty Cycle al 50% para máxima potencia sonora
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, (arr_value + 1) / 2);
            __HAL_TIM_SET_COUNTER(&htim3, 0);
        }

        uint32_t tempo_transcurrido = 0;
        while(tempo_transcurrido < dur)
        {
        	if(estado_actual != expected_state)
        	{
        		__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0);
        		HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
        	}

        	HAL_Delay(10);
        	tempo_transcurrido += 10;
        }


        // 3. Breve silencio de articulación (evita que las notas se peguen)
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0);
        HAL_Delay(20);
    }

    // 4. Detenemos el PWM al finalizar la canción
    HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
}

/**
  * @brief  Music Player
  */
void OutputLogic(uint8_t current_state) {
    switch (current_state) {
        case ESTADO_MENU:
			//UART_Print("\r\n>> MENU - Reproduciendo música de menú <<\r\n");
			Play_Song_PWM(musica_menu, ESTADO_MENU);
            break;

        case ESTADO_VICTORIA:
			//UART_Print("\r\n>> VICTORIA - Reproduciendo música de victoria... <<\r\n");
			Play_Song_PWM(musica_victoria, ESTADO_VICTORIA);
            break;

        default:
            break;
    }
}

/**
  * @brief  Transition Table -> Ejecutar cuando el buffer cambie
  */
uint8_t TransitionTable(uint8_t current_state, uint8_t input)
{
	switch (current_state) {
		case ESTADO_MENU:
			if(input == '1'){
				current_state = ESTADO_JUGANDO;
				UART_Print("\r\n>> COMANDO - Transición de Menú a Jugar <<\r\n");
			}
			break;

		case ESTADO_JUGANDO:
			if(input == '2'){
				current_state = ESTADO_VICTORIA;
				UART_Print("\r\n>> COMANDO - Transición de Jugar a Victoria <<\r\n");
			}
			break;

		case ESTADO_VICTORIA:
			if (input == '3')
			{
				current_state = ESTADO_MENU;
				UART_Print("\r\n>> COMANDO - Transición de Victoria a Menú <<\r\n");
			}
			break;

		default:
			break;
	}

	return current_state;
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
  MX_DMA_Init();
  MX_TIM3_Init();
  MX_USART2_UART_Init();
  MX_DAC_Init();
  MX_TIM6_Init();
  MX_SPI2_Init();
  /* USER CODE BEGIN 2 */
	UART_Print("==================================\r\n");
	UART_Print("    BEN 10: NUCLEO EDITION       \r\n");
	UART_Print("==================================\r\n");

	UART_Print("Comandos\r\n");
	UART_Print("1 : Jugar\r\n");
	UART_Print("2 : Victoria\r\n");
	UART_Print("3 : Reiniciar\r\n");

	HAL_SPI_Receive_IT(&hspi2, buffer, 1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
      OutputLogic(estado_actual);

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
  * @brief DAC Initialization Function
  * @param None
  * @retval None
  */
static void MX_DAC_Init(void)
{

  /* USER CODE BEGIN DAC_Init 0 */

  /* USER CODE END DAC_Init 0 */

  DAC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN DAC_Init 1 */

  /* USER CODE END DAC_Init 1 */

  /** DAC Initialization
  */
  hdac.Instance = DAC;
  if (HAL_DAC_Init(&hdac) != HAL_OK)
  {
    Error_Handler();
  }

  /** DAC channel OUT1 config
  */
  sConfig.DAC_Trigger = DAC_TRIGGER_T6_TRGO;
  sConfig.DAC_OutputBuffer = DAC_OUTPUTBUFFER_ENABLE;
  if (HAL_DAC_ConfigChannel(&hdac, &sConfig, DAC_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN DAC_Init 2 */

  /* USER CODE END DAC_Init 2 */

}

/**
  * @brief SPI2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI2_Init(void)
{

  /* USER CODE BEGIN SPI2_Init 0 */

  /* USER CODE END SPI2_Init 0 */

  /* USER CODE BEGIN SPI2_Init 1 */

  /* USER CODE END SPI2_Init 1 */
  /* SPI2 parameter configuration*/
  hspi2.Instance = SPI2;
  hspi2.Init.Mode = SPI_MODE_SLAVE;
  hspi2.Init.Direction = SPI_DIRECTION_2LINES;
  hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi2.Init.NSS = SPI_NSS_SOFT;
  hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi2.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI2_Init 2 */

  /* USER CODE END SPI2_Init 2 */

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
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 83;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 0;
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
  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */
  HAL_TIM_MspPostInit(&htim3);

}

/**
  * @brief TIM6 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM6_Init(void)
{

  /* USER CODE BEGIN TIM6_Init 0 */

  /* USER CODE END TIM6_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM6_Init 1 */

  /* USER CODE END TIM6_Init 1 */
  htim6.Instance = TIM6;
  htim6.Init.Prescaler = 83;
  htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim6.Init.Period = 100;
  htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim6) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_UPDATE;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim6, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM6_Init 2 */

  /* USER CODE END TIM6_Init 2 */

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
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Stream5_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Stream5_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream5_IRQn);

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
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi)
{
	if(hspi->Instance == SPI2)
	{
		// Actualizar el estado inmediatamente después de recibir el dato
		estado_actual = TransitionTable(estado_actual, buffer[0]);
	}

	HAL_SPI_Receive_IT(&hspi2, buffer, 1);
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
