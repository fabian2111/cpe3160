/* USER CODE BEGIN Header */
/**

/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

#define LCD_ADDR 0x27
#define LCD_RS (1 << 0)
#define LCD_E  (1 << 2)
#define LCD_BL (1 << 3)
static int i2c_error = 0;
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
void I2C1_Init(void)
{
  //RCC->AHB2ENR |= (1U << 1);              /* GPIOB clock */
  RCC->AHB2ENR |= (RCC_AHB2ENR_GPIOCEN);

  /* PB8 and PB9: 2 mode bits per pin, 10 = alternate function */
  GPIOB->MODER &= ~((3 << 16) | (3 << 18));
  GPIOB->MODER |=  ((2 << 16) | (2 << 18));
  GPIOB->OTYPER |= (1 << 8) | (1 << 9); /* open-drain */
  GPIOB->PUPDR &= ~((3 << 16) | (3 << 18)); /* no internal pulls */

  /* AFR[1] covers pins 8-15, 4 bits per pin, AF4 = I2C1 */
  GPIOB->AFR[1] &= ~((0xFU << 0) | (0xFU << 4));
  GPIOB->AFR[1] |=  ((4U << 0) | (4U << 4));

  /* I2C1SEL bits 13:12, 10 = HSI16 */
  RCC->CCIPR &= ~(3 << 12);
  RCC->CCIPR |=  (2 << 12);
  RCC->APB1ENR1 |= (1 << 21);            /* I2C1 clock */

  I2C1->CR1 &= ~(1 << 0);                /* PE = 0 while configuring */
  I2C1->TIMINGR = (3   << 28)            // PRESC
                | (4   << 20)            //SCLDEL
                | (2   << 16)            // SDADEL
                | (0x0F << 8)            //SCLH
                | (0x13 << 0);           // SCLL

  I2C1->CR1 |= (1U << 0);                 // PE = 1 */
}

/* Wait for a status flag; fail on NACK or after 10 ms */
int I2C1_Wait(uint32_t flag)
{
  uint32_t start = HAL_GetTick();
  while (!(I2C1->ISR & flag))
  {
    if ((I2C1->ISR & (1U << 4)) || (HAL_GetTick() - start > 10))
      return -1;
  }
  return 0;
}

void I2C1_WriteByte(uint8_t data)
{
  I2C1->CR2 = (LCD_ADDR << 1)            /* SADD    */
            | (1U << 16)                 /* NBYTES  */
            | (1U << 25)                 /* AUTOEND */
            | (1U << 13);                //START

  if (I2C1_Wait(1U << 1) == 0 )// TXIS )
  {
    I2C1->TXDR = data;
    if (I2C1_Wait(1U << 5 /* STOPF */) != 0) i2c_error = -1;
  }
  else
  {
    i2c_error = -1;
    I2C1->CR1 &= ~(1 << 0);              /* software reset */
    while (I2C1->CR1 & (1 << 0)) {}
    I2C1->CR1 |= (1 << 0);
  }
  I2C1->ICR = (1 << 5) | (1 << 4);   /* clear STOPF, NACKF */
}

/* Put 4 bits on D4..D7 and pulse E */
void LCD_Shift(uint8_t code, uint8_t rs)
{
  uint8_t out = (code << 4) | rs | LCD_BL;
  I2C1_WriteByte(out | LCD_E);
  I2C1_WriteByte(out);
}

void LCD_Send(uint8_t value, uint8_t rs)
{
	LCD_Shift(value >> 4, rs);
	LCD_Shift(value & 0x0F, rs);
}

int LCD_Init(void)
{
  I2C1_Init();
  i2c_error = 0;
  HAL_Delay(50);                          /* LCD power-up time */

  /* HD44780 sequence to enter 4-bit mode */
  LCD_Shift(0x3, 0); HAL_Delay(5);
  LCD_Shift(0x3, 0); HAL_Delay(1);
  LCD_Shift(0x3, 0); HAL_Delay(1);
  LCD_Shift(0x2, 0); HAL_Delay(1);

  LCD_Send(0x28, 0);                      // 4-bit, 2 lines, 5x8 font
  LCD_Send(0x0C, 0);                      // display on, cursor off
  LCD_Send(0x06, 0);                      // cursor moves right
  LCD_Send(0x01, 0); HAL_Delay(2);        // clear is slow

  return i2c_error;
}

void LCD_SetCursor(uint8_t row, uint8_t col)
{
  LCD_Send(0x80 | ((row ? 0x40 : 0x00) + col), 0);
}

void LCD_Print(const char *s)
{
  while (*s) LCD_Send((uint8_t)*s++, LCD_RS);
}


int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  BSP_LED_Init(LED_GREEN);
  BSP_PB_Init(BUTTON_USER, BUTTON_MODE_EXTI);
  if (LCD_Init() == 0)
  {
    LCD_SetCursor(0, 0);
    LCD_Print("I need an A+");

    LCD_SetCursor(1,0);
    LCD_Print("Hitler");
  }
  else
  {
    BSP_LED_On(LED_GREEN);   //if I2C fails then this
  }
  while (1)
  {
  }
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 10;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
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

  /*Configure GPIO pins : USART_TX_Pin USART_RX_Pin */
  GPIO_InitStruct.Pin = USART_TX_Pin|USART_RX_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF7_USART2;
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
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */

  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
