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

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/

/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
void rtc_clock_init(void)
{
    RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;          // clock the power controller
    PWR->CR1      |= PWR_CR1_DBP;                 // allow writes to the backup domain

    RCC->BDCR |= RCC_BDCR_LSEON;                  // turn on the 32.768 kHz crystal
    while (!(RCC->BDCR & RCC_BDCR_LSERDY));       // wait until it's stable

    RCC->BDCR &= ~RCC_BDCR_RTCSEL;                // clear the source select bits
    RCC->BDCR |= RCC_BDCR_RTCSEL_0;               // RTCSEL = 01 -> LSE
    RCC->BDCR |= RCC_BDCR_RTCEN;                  // enable the RTC
}

void set_alarm(void){

	  RTC -> CR &= ~(0x1 << 8);              // 1. clear ALRAE
	  while (!(RTC -> ISR & (0x1 << 0)));    //    wait for ALRAWF

	  RTC->ALRMAR = (0x1 << 31)   // MSK4 = 1, ignore date/day
	              | (0x0 << 23)   // MSK3 = 0
	              | (0x1 << 20)   // HT = 1
	              | (0x2 << 16)   // HU = 2
	              | (0x0 << 15)   // MSK2 = 0
	              | (0x3 << 12)   // MNT = 3
	              | (0x0 << 8)    // MNU = 0
	              | (0x0 << 7)    // MSK1 = 0
	              | (0x0 << 4)    // ST = 0
	              | (0x0 << 0);   // SU = 0

	  RTC -> ISR &= ~(0x1 << 8);             // clear stale ALRAF
	  RTC -> CR  |=  (0x1 << 8);             // 3. set ALRAE
}

void set_clock(void){

	 while (1){ // have to poll until the INITF holds a 1
		  if (RTC -> ISR & (0x1 << 6)){
			  break;

		  }
	  }

	  //Async and Sync Prescalar

//	  RTC -> PRER = 127;
//	  RTC -> PRER = 255;
	 RTC -> PRER = (127 << 16);              // PREDIV_A = 127 (bits 22:16)
	 RTC -> PRER |= (255 << 0);              // PREDIV_S = 255 (bits 14:0)

	  //Loading time and  date

//	  RTC -> TR &= ~(0x1 << 22);
//	  RTC -> TR |= (0x1 << 22); // sets it in PM mode
//
//
//	  RTC ->TR &= ~(0x1 << 20); // sets 1 in the tenths place of the hour
//	  RTC ->TR |= (0x2 << 20);
//
//	  RTC -> TR &= ~(0x3 <<16); // clear the 16-19 fields to  to make it 12:00 pm o clock

	 RTC -> CR &= ~(0x1 << 6);        // FMT = 0, 24-hour format

	 RTC -> TR = (0x1 << 20)          // HT = 1
	           | (0x2 << 16)          // HU = 2  -> 12 hours
	           | (0x2 << 12)          // MNT = 2
	           | (0x9 << 8)           // MNU = 9 -> 29 minutes
	           | (0x5 << 4)           // ST = 5
	           | (0x0 << 0);          // SU = 0  -> 50 seconds

	 RTC -> DR = (0x2 << 20)          // YT = 2
	           | (0x6 << 16)          // YU = 6  -> year 26
	           | (0x7 << 13)          // WDU = 7 -> Sunday
	           | (0x1 << 12)          // MT = 1
	           | (0x2 << 8)           // MU = 2  -> December
	           | (0x1 << 4)           // DT = 1
	           | (0x3 << 0);          // DU = 3  -> the 13th



}

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();

  BSP_LED_Init(LED_GREEN);
  BSP_PB_Init(BUTTON_USER, BUTTON_MODE_EXTI);

  rtc_clock_init();
  //setting up the LED

  GPIOA -> MODER &= ~(0x3 << 10);
  GPIOA -> MODER |= (0x1 << 10);
  GPIOA -> BSRR = (0x1 << 21); // start with it off

 // Clearing the Write protection

  RTC -> WPR = 0xCA;
  RTC -> WPR = 0x53;

//Calendar initialization and configuration


  RTC -> ISR |= (0x1 << 7);   // Enter initialization mode

  set_clock();                // polls INITF, then sets PRER, TR, DR

  RTC -> ISR &= ~(0x1 << 7);  // leave init mode

  set_alarm();                // runs with the calendar counting

  RTC -> WPR = 0xFF;          // re-lock
  while (1)
  {

    if(RTC -> ISR & (0x1 << 8)){

    	  // alarm fired
    	    RTC->WPR = 0xCA;
    	    RTC->WPR = 0x53;
    	    RTC->ISR &= ~(0x1 << 8);   // clear it
    	    RTC->WPR = 0xFF;

    	    GPIOA -> BSRR = (0x1 << 5);

    }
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
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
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

  /** Initializes the CPU, AHB and APB buses clocks
  */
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
