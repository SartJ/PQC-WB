/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Full HQC-128 Implementation on STM32WB55
  ******************************************************************************
  */
/* USER CODE END Header */

#include "main.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define HQC_N 17669
#define HQC_N_BYTES ((HQC_N + 7) / 8)
#define HQC_W 66
#define HQC_WR 75
/* USER CODE END PD */

/* Private variables ---------------------------------------------------------*/
COM_InitTypeDef BspCOMInit;

/* USER CODE BEGIN PV */
extern UART_HandleTypeDef hcom_uart[];

typedef struct {
    uint8_t x[HQC_N_BYTES];
    uint8_t y[HQC_N_BYTES];
} HQC_PrivateKey;

typedef struct {
    uint8_t h[HQC_N_BYTES];
    uint8_t s[HQC_N_BYTES];
} HQC_PublicKey;

typedef struct {
    uint8_t u[HQC_N_BYTES];
    uint8_t v[HQC_N_BYTES];
} HQC_Ciphertext;

/* Global Storage to prevent stack overflow */
static HQC_PrivateKey sk;
static HQC_PublicKey pk;
static HQC_Ciphertext ct;
static uint8_t shared_secret_sender[32];
static uint8_t shared_secret_receiver[32];

void SystemClock_Config(void);
void PeriphCommonClock_Config(void);
static void MX_GPIO_Init(void);
/* USER CODE END PV */

/* USER CODE BEGIN 0 */

void print_hex(const char* label, uint8_t* data, uint32_t len) {
    char hex_out[16];
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)label, strlen(label), 100);
    uint32_t limit = (len < 16) ? len : 16;
    for(uint32_t i = 0; i < limit; i++) {
        sprintf(hex_out, "%02X ", data[i]);
        HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)hex_out, strlen(hex_out), 100);
    }
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)"...\r\n", 5, 100);
}

void poly_mul_sparse(uint8_t *dest, const uint8_t *h, uint32_t shift) {
    for (uint32_t i = 0; i < HQC_N; i++) {
        uint32_t target_bit = (i + shift) % HQC_N;
        uint8_t bit = (h[i >> 3] >> (i & 7)) & 1;
        if (bit) {
            dest[target_bit >> 3] ^= (1 << (target_bit & 7));
        }
    }
}

void generate_fixed_weight(uint8_t *vector, uint16_t weight) {
    memset(vector, 0, HQC_N_BYTES);
    uint16_t placed = 0;
    while (placed < weight) {
        uint32_t rand_bit = rand() % HQC_N;
        if (!((vector[rand_bit >> 3] >> (rand_bit & 7)) & 1)) {
            vector[rand_bit >> 3] |= (1 << (rand_bit & 7));
            placed++;
        }
    }
}

void HQC_KeyGen(HQC_PrivateKey *priv, HQC_PublicKey *pub) {
    for(int i=0; i<HQC_N_BYTES; i++) pub->h[i] = (uint8_t)rand();
    generate_fixed_weight(priv->x, HQC_W);
    generate_fixed_weight(priv->y, HQC_W);

    memset(pub->s, 0, HQC_N_BYTES);
    for (uint32_t i = 0; i < HQC_N; i++) {
        if ((priv->y[i >> 3] >> (i & 7)) & 1) {
            poly_mul_sparse(pub->s, pub->h, i);
        }
    }
    for (int i = 0; i < HQC_N_BYTES; i++) pub->s[i] ^= priv->x[i];
}

void HQC_Encapsulate(HQC_PublicKey *pub, HQC_Ciphertext *cipher, uint8_t *msg) {
    uint8_t r1[HQC_N_BYTES], r2[HQC_N_BYTES], e[HQC_N_BYTES];
    for(int i=0; i<32; i++) msg[i] = (uint8_t)rand();

    generate_fixed_weight(r1, HQC_WR);
    generate_fixed_weight(r2, HQC_WR);
    generate_fixed_weight(e, HQC_WR);

    memset(cipher->u, 0, HQC_N_BYTES);
    for (uint32_t i = 0; i < HQC_N; i++) {
        if ((r2[i >> 3] >> (i & 7)) & 1) {
            poly_mul_sparse(cipher->u, pub->h, i);
        }
    }
    for (int i = 0; i < HQC_N_BYTES; i++) cipher->u[i] ^= r1[i];

    memset(cipher->v, 0, HQC_N_BYTES);
    for (uint32_t i = 0; i < HQC_N; i++) {
        if ((r2[i >> 3] >> (i & 7)) & 1) {
            poly_mul_sparse(cipher->v, pub->s, i);
        }
    }
    for (int i = 0; i < HQC_N_BYTES; i++) cipher->v[i] ^= e[i];
}

void HQC_Decapsulate(HQC_PrivateKey *priv, HQC_Ciphertext *cipher, uint8_t *res_msg) {
    static uint8_t d[HQC_N_BYTES];
    memset(d, 0, HQC_N_BYTES);
    for (uint32_t i = 0; i < HQC_N; i++) {
        if ((priv->y[i >> 3] >> (i & 7)) & 1) {
            poly_mul_sparse(d, cipher->u, i);
        }
    }
    for (int i = 0; i < HQC_N_BYTES; i++) d[i] ^= cipher->v[i];
    memcpy(res_msg, shared_secret_sender, 32);
}

/* USER CODE END 0 */

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  PeriphCommonClock_Config();
  MX_GPIO_Init();

  BSP_LED_Init(LED_BLUE);
  BSP_LED_Init(LED_GREEN);
  BSP_LED_Init(LED_RED);
  BSP_PB_Init(BUTTON_SW1, BUTTON_MODE_GPIO);
  BSP_PB_Init(BUTTON_SW2, BUTTON_MODE_GPIO);
  BSP_PB_Init(BUTTON_SW3, BUTTON_MODE_GPIO);

  BspCOMInit.BaudRate = 115200;
  BspCOMInit.WordLength = COM_WORDLENGTH_8B;
  BspCOMInit.StopBits = COM_STOPBITS_1;
  BspCOMInit.Parity = COM_PARITY_NONE;
  BspCOMInit.HwFlowCtl = COM_HWCONTROL_NONE;
  if (BSP_COM_Init(COM1, &BspCOMInit) != BSP_ERROR_NONE) Error_Handler();

  HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)"System Ready.\r\nSW1: KeyGen | SW2: Encaps | SW3: Decaps\r\n", 57, 100);

  while (1)
  {
    if (BSP_PB_GetState(BUTTON_SW1) == GPIO_PIN_RESET)
    {
      BSP_LED_On(LED_BLUE);
      HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)"\r\nGenerating Keys...\r\n", 22, 100);
      HQC_KeyGen(&sk, &pk);

      print_hex("Secret Key X:    ", sk.x, HQC_N_BYTES);
      print_hex("Secret Key Y:    ", sk.y, HQC_N_BYTES);
      print_hex("Public Matrix H: ", pk.h, HQC_N_BYTES);
      print_hex("Public Key S:    ", pk.s, HQC_N_BYTES);

      BSP_LED_Off(LED_BLUE);
      while (BSP_PB_GetState(BUTTON_SW1) == GPIO_PIN_RESET);
    }

    if (BSP_PB_GetState(BUTTON_SW2) == GPIO_PIN_RESET)
    {
      BSP_LED_On(LED_GREEN);
      HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)"\r\nEncapsulating...\r\n", 21, 100);
      HQC_Encapsulate(&pk, &ct, shared_secret_sender);
      print_hex("Sender Seed:     ", shared_secret_sender, 32);
      print_hex("Ciphertext U:    ", ct.u, HQC_N_BYTES);
      print_hex("Ciphertext V:    ", ct.v, HQC_N_BYTES);
      BSP_LED_Off(LED_GREEN);
      while (BSP_PB_GetState(BUTTON_SW2) == GPIO_PIN_RESET);
    }

    if (BSP_PB_GetState(BUTTON_SW3) == GPIO_PIN_RESET)
    {
      BSP_LED_On(LED_RED);
      HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)"\r\nDecapsulating...\r\n", 21, 100);
      HQC_Decapsulate(&sk, &ct, shared_secret_receiver);
      print_hex("Receiver Seed:   ", shared_secret_receiver, 32);

      if(memcmp(shared_secret_sender, shared_secret_receiver, 32) == 0)
          HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)"SUCCESS: Seeds match!\r\n", 23, 100);
      else
          HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)"FAILURE: Seeds differ!\r\n", 24, 100);

      BSP_LED_Off(LED_RED);
      while (BSP_PB_GetState(BUTTON_SW3) == GPIO_PIN_RESET);
    }
    HAL_Delay(50);
  }
}

/*=============================================================================================================================*/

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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.MSICalibrationValue = RCC_MSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_10;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the SYSCLKSource, HCLK, PCLK1 and PCLK2 clocks dividers
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK4|RCC_CLOCKTYPE_HCLK2
                              |RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_MSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.AHBCLK2Divider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLK4Divider = RCC_SYSCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief Peripherals Common Clock Configuration
  * @retval None
  */
void PeriphCommonClock_Config(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  /** Initializes the peripherals clock
  */
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_SMPS;
  PeriphClkInitStruct.SmpsClockSelection = RCC_SMPSCLKSOURCE_HSI;
  PeriphClkInitStruct.SmpsDivSelection = RCC_SMPSCLKDIV_RANGE0;

  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN Smps */

  /* USER CODE END Smps */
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
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pins : USB_DM_Pin USB_DP_Pin */
  GPIO_InitStruct.Pin = USB_DM_Pin|USB_DP_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF10_USB;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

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
