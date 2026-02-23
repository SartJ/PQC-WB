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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define HQC_N 17669
#define HQC_N_BYTES ((HQC_N + 7) / 8) // 2209 bytes
#define HQC_W 66
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

COM_InitTypeDef BspCOMInit;

/* USER CODE BEGIN PV */
uint8_t msg[] = "Hello from STM32! \r\n";
/* The BSP defines this handle in stm32wbxx_nucleo.c, we just need to 'borrow' it here */
extern UART_HandleTypeDef hcom_uart[];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void PeriphCommonClock_Config(void);
static void MX_GPIO_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

typedef struct {
    uint8_t x[HQC_N_BYTES];
    uint8_t y[HQC_N_BYTES];
} HQC_PrivateKey;

typedef struct {
    uint8_t h[HQC_N_BYTES];
    uint8_t s[HQC_N_BYTES];
} HQC_PublicKey;

// Helper to print hex via UART
void print_hex(const char* label, uint8_t* data, uint32_t len) {
    char hex_out[3];
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)label, strlen(label), 100);
    for(uint32_t i = 0; i < 16; i++) { // Print first 16 bytes for brevity
        sprintf(hex_out, "%02X", data[i]);
        HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)hex_out, 2, 100);
    }
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)"...\r\n", 5, 100);
}

// XORs a shifted version of 'src' into 'dest' (Circular Shift modulo N)
void poly_mul_sparse(uint8_t *dest, const uint8_t *h, uint32_t shift) {
    for (uint32_t i = 0; i < HQC_N; i++) {
        uint32_t target_bit = (i + shift) % HQC_N;

        // Get bit at position i in h
        uint8_t bit = (h[i >> 3] >> (i & 7)) & 1;

        // XOR bit into dest at target_bit
        if (bit) {
            dest[target_bit >> 3] ^= (1 << (target_bit & 7));
        }
    }
}

// In HQC-128, x and y are generated with weight W
// For this step, we will use a fixed-weight random generator placeholder
void generate_fixed_weight(uint8_t *vector, uint16_t weight) {
    memset(vector, 0, HQC_N_BYTES);
    uint16_t placed = 0;
    while (placed < weight) {
        uint32_t rand_bit = rand() % HQC_N; // Use a real TRNG/PRNG for production
        if (!((vector[rand_bit >> 3] >> (rand_bit & 7)) & 1)) {
            vector[rand_bit >> 3] |= (1 << (rand_bit & 7));
            placed++;
        }
    }
}

void HQC_KeyGen(HQC_PrivateKey *priv, HQC_PublicKey *pub) {
    // 1. Generate h (Randomly)
    for(int i=0; i<HQC_N_BYTES; i++) pub->h[i] = (uint8_t)rand();

    // 2. Generate x and y with Hamming weight W=66
    generate_fixed_weight(priv->x, HQC_W);
    generate_fixed_weight(priv->y, HQC_W);

    // 3. Compute s = x + (h * y)
    memset(pub->s, 0, HQC_N_BYTES);

    // Sparse multiplication: s = h * y
    for (uint32_t i = 0; i < HQC_N; i++) {
        if ((priv->y[i >> 3] >> (i & 7)) & 1) {
            poly_mul_sparse(pub->s, pub->h, i);
        }
    }

    // s = s + x (XOR in GF(2))
    for (int i = 0; i < HQC_N_BYTES; i++) {
        pub->s[i] ^= priv->x[i];
    }
}

/*----------------------------------------------------------------------------*/

//void HQC_KeyGen(HQC_PrivateKey *priv, HQC_PublicKey *pub) {
//    // 1. Generate h (In reality, expand from a 32-byte seed)
//    memset(pub->h, 0xAA, HQC_N_BYTES); // Placeholder: 10101010...
//
//    // 2. Generate Private Keys x and y
//    // Important: These must have a Hamming weight of W.
//    // For now, we use placeholders.
//    memset(priv->x, 0x01, HQC_N_BYTES);
//    memset(priv->y, 0x02, HQC_N_BYTES);
//
//    // 3. Compute Public Key s = x + (h * y)
//    // TODO: Need a Circular Polynomial Multiplication function here.
//    // For this first step, let's just do an XOR as a placeholder for '+'
//    for(int i = 0; i < HQC_N_BYTES; i++) {
//        pub->s[i] = priv->x[i] ^ pub->h[i]; // s = x + h (simplified)
//    }
//}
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

  /* Configure the peripherals common clocks */
  PeriphCommonClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Initialize leds */
  BSP_LED_Init(LED_BLUE);
  BSP_LED_Init(LED_GREEN);
  BSP_LED_Init(LED_RED);

  /* Initialize USER push-button, will be used to trigger an interrupt each time it's pressed.*/
  BSP_PB_Init(BUTTON_SW1, BUTTON_MODE_EXTI);
  BSP_PB_Init(BUTTON_SW2, BUTTON_MODE_EXTI);
  BSP_PB_Init(BUTTON_SW3, BUTTON_MODE_EXTI);

  /* Initialize COM1 port (115200, 8 bits (7-bit data + 1 stop bit), no parity */
  BspCOMInit.BaudRate   = 115200;
  BspCOMInit.WordLength = COM_WORDLENGTH_8B;
  BspCOMInit.StopBits   = COM_STOPBITS_1;
  BspCOMInit.Parity     = COM_PARITY_NONE;
  BspCOMInit.HwFlowCtl  = COM_HWCONTROL_NONE;
  if (BSP_COM_Init(COM1, &BspCOMInit) != BSP_ERROR_NONE)
  {
    Error_Handler();
  }

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  /* Declare these as static or global to keep them off the local stack */
  static HQC_PrivateKey sk;
  static HQC_PublicKey pk;

  /* Infinite loop */
  while (1)
  {
    if (BSP_PB_GetState(BUTTON_SW1) == GPIO_PIN_SET)
    {
      HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)"\r\n--- HQC-128 Key Generation Start ---\r\n", 42, 100);

      // This is the core math step
      HQC_KeyGen(&sk, &pk);

      HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)"Generation Complete!\r\n", 22, 100);

      // Displaying truncated hex for verification
      print_hex("Secret Key X:  ", sk.x, HQC_N_BYTES);
      print_hex("Public Matrix H: ", pk.h, HQC_N_BYTES);
      print_hex("Public Key S:  ", pk.s, HQC_N_BYTES);

      HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)"--------------------------------------\r\n", 40, 100);

      /* Wait for button release (Debounce) */
      while (BSP_PB_GetState(BUTTON_SW1) == GPIO_PIN_SET);
    }
    HAL_Delay(100);
  }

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
