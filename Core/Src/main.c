/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : KAOS-RT uptime demo with RTT or USART1 DMA output
  ******************************************************************************
  * The KAOS-RT demo additions are licensed under Apache-2.0.
  *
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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "fsm.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define PRINTF_BUFFER_SIZE 64U

#if (KAOS_PRINTF_UART != 0)
#define PRINTF_LINE_END "\r\n"
#else
#define PRINTF_LINE_END "\n"
#define RTT_REQUEST_SIZE 8U
#endif

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart1;
DMA_HandleTypeDef hdma_usart1_tx;

/* USER CODE BEGIN PV */
static char stdout_line[sizeof("uptime: 4294967295 s" PRINTF_LINE_END)];

#if (KAOS_PRINTF_UART != 0)
static uint8_t uart_tx_buffer[PRINTF_BUFFER_SIZE];
static bool uart_tx_busy;
#else
static char rtt_buffer[PRINTF_BUFFER_SIZE];
static volatile char rtt_requests[RTT_REQUEST_SIZE];

typedef struct
{
  const char *name;
  volatile char *buffer;
  uint32_t size;
  volatile uint32_t write_offset;
  volatile uint32_t read_offset;
  uint32_t flags;
} rtt_channel_t;

/* RTT channel 0 carries requests to the MCU and printf output back. */
static struct
{
  char id[16];
  uint32_t up_count;
  uint32_t down_count;
  rtt_channel_t up;
  rtt_channel_t down;
} rtt =
{
  .id = "SEGGER RTT",
  .up_count = 1U,
  .down_count = 1U,
  .up =
  {
    .name = "Terminal",
    .buffer = rtt_buffer,
    .size = sizeof(rtt_buffer),
  },
  .down =
  {
    .name = "Requests",
    .buffer = rtt_requests,
    .size = sizeof(rtt_requests),
  },
};

#endif

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM2_Init(void);
#if (KAOS_PRINTF_UART != 0)
static void MX_DMA_Init(void);
static void MX_USART1_UART_Init(void);
#endif
/* USER CODE BEGIN PFP */
static uint32_t fsm_print_uptime(uint32_t state, fsm_events_t events);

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
  MX_TIM2_Init();
#if (KAOS_PRINTF_UART != 0)
  MX_DMA_Init();
  MX_USART1_UART_Init();
#endif
  /* USER CODE BEGIN 2 */
  /* Pass each complete line to _write(). */
  (void)setvbuf(stdout, stdout_line, _IOLBF, sizeof(stdout_line));
  start_fsm();
  (void)set_fsm(FSM_Uptime, fsm_print_uptime);
  (void)add_periodical_timer(FSM_Uptime, fsm_duration_from_ms(1000U), to_events_set(Sys_Timeout));

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  main_fsm();
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;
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

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 83;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 4294967295;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

#if (KAOS_PRINTF_UART != 0)
/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA2_Stream7_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream7_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream7_IRQn);

}
#endif

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void fsm_port_time_init(void)
{
  static bool started;
  if (started)
  {
    return;
  }

  /* Clear the update flag left by CubeMX's timer initialization. */
  __HAL_TIM_CLEAR_FLAG(&htim2, TIM_FLAG_UPDATE);

  if (HAL_TIM_Base_Start_IT(&htim2) != HAL_OK)
  {
    Error_Handler();
  }

  started = true;
}

#if (KAOS_PRINTF_UART != 0)
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart == &huart1)
  {
    (void)append_event(FSM_Uptime, Sys_UartTxDone);
  }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart == &huart1 && (HAL_UART_GetError(huart) & HAL_UART_ERROR_DMA) != 0U
      && HAL_DMA_GetState(huart->hdmatx) == HAL_DMA_STATE_READY)
  {
    (void)append_event(FSM_Uptime, Sys_UartTxDone);
  }
}

int _write(int file, char *data, int length)
{
  (void)file;
  if (uart_tx_busy || length <= 0 || (uint32_t)length > sizeof(uart_tx_buffer))
  {
    return length;
  }

  memcpy(uart_tx_buffer, data, (size_t)length);
  /* Publish the bytes in SRAM before the DMA controller reads them. */
  __DMB();
  uart_tx_busy = true;
  if (HAL_UART_Transmit_DMA(&huart1, uart_tx_buffer, (uint16_t)length) != HAL_OK)
  {
    uart_tx_busy = false;
  }

  return length;
}
#else
int _write(int file, char *data, int length)
{
  (void)file;
  const uint32_t request_end = rtt.down.write_offset;

  if (rtt.down.read_offset == request_end || length <= 0)
  {
    return length;
  }

  /* Reply once to the newest request and discard superseded requests. */
  __DMB();
  const char request = rtt_requests[(request_end - 1U) & (RTT_REQUEST_SIZE - 1U)];
  __DMB();
  rtt.down.read_offset = request_end;

  uint32_t offset = rtt.up.write_offset;
  const uint32_t free = (rtt.up.read_offset - offset - 1U) & (PRINTF_BUFFER_SIZE - 1U);

  if ((uint32_t)length >= free)
  {
    /* Drop this write without setting a stream error. */
    return length;
  }

  rtt_buffer[offset] = request;
  offset = (offset + 1U) & (PRINTF_BUFFER_SIZE - 1U);

  for (int i = 0; i < length; ++i)
  {
    rtt_buffer[offset] = data[i];
    offset = (offset + 1U) & (PRINTF_BUFFER_SIZE - 1U);
  }

  /* Publish the bytes before the debugger sees the new offset. */
  __DMB();
  rtt.up.write_offset = offset;
  return length;
}
#endif

static uint32_t fsm_print_uptime(uint32_t state, fsm_events_t events)
{
#if (KAOS_PRINTF_UART != 0)
  if (have_event(events, Sys_UartTxDone) != 0U)
  {
    uart_tx_busy = false;
  }
#else
  if (rtt.down.read_offset == rtt.down.write_offset)
  {
    return state;
  }
#endif

  if (have_event(events, Sys_Timeout) != 0U)
  {
    const uint32_t seconds = (uint32_t)(port_uptime_usec() / UINT64_C(1000000));
    printf("uptime: %" PRIu32 " s" PRINTF_LINE_END, seconds);
  }

  return state;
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
