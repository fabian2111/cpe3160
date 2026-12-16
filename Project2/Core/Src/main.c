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
#include "math.h"
#include "Keypad.h"
#include "DAC.h"



#define TRI_N 60


/*  function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);

uint32_t calc_arr(int freq){
	uint32_t clock = 32 * pow(10, 6);
	uint32_t psc = TIM2->PSC;
	uint32_t arr = (clock/((psc + 1) * freq)) - 1;
	return arr;
}

uint32_t calc_ccr1(uint32_t arr, float duty_cycle, int type){
	if(type == 9) return (duty_cycle * (arr + 1)) - 1;
	return (0.9 * (arr + 1)) - 1;
}


uint32_t default_arr = 319999;
uint32_t default_ccr1 = 159999;

void tim2_init(){
	  __enable_irq();
	  NVIC->ISER[0] = (1 << (TIM2_IRQn & 0x1F));
	  RCC->APB1ENR1 |= (RCC_APB1ENR1_TIM2EN);
//	  TIM2->CCR1 = 39999;
	  TIM2->CCR1 = default_ccr1;
//	  TIM2->ARR = 79999;
	  TIM2->ARR = default_arr;
	  TIM2->PSC = 0;
	  TIM2->DIER |= (TIM_DIER_CC1IE | TIM_DIER_UIE);
	  TIM2->SR &= ~(TIM_SR_CC1IF | TIM_SR_UIF);
	  TIM2->CR1 |= TIM_CR1_CEN;
}


int increment = 100;
float duty_cycle = 0.5;

// types: 6 - sine, 7 - triangle, 8 - sawtooth, 9 - square
int type = 9;

//lower the volt_increment and the size of the array
volatile uint16_t voltage = 0;
int volt_increment = 100;

uint16_t sine_vals[] =
		{1500, 1649, 1798, 1943, 2084, 2219, 2346, 2466, 2576,
		 2674, 2762, 2836, 2898, 2945, 2978, 2996, 3000,
		 2987, 2960, 2919, 2863, 2794, 2712, 2618, 2513, 2397,
		 2273, 2141, 2002, 1858, 1711, 1562, 1412, 1263,
		 1116, 973, 836, 705, 582, 468, 365, 272, 193,
		 125, 73, 34, 0, 12, 26, 61, 111, 175, 251,
		 340, 441, 553, 674, 803, 939, 1080, 1226, 1375};

int len = 62;
volatile int curPos = 0;
volatile int triangleFlag = 0;

// [ADDED] sine_step = how many table entries to jump per point. 1 = all 62 points, 2 = every other entry (31 points).
//         Used at 500 Hz so each point gets ~2x as long for the ISR to finish.
volatile int sine_step = 1;
// [ADDED] tri_n = points per triangle period currently in use (60 normally, 30 at 500 Hz). Replaces using TRI_N directly in the ISR.
volatile int tri_n = TRI_N;
// [ADDED] tri_mv = mV added per triangle point. 100 mV with 60 points, 200 mV with 30 points so the peak is still 3000 mV.
volatile int tri_mv = 100;

//uint32_t sine_ccr = 1269;

//uint32_t sine_ccr = 5161;

//uint32_t sine_ccr_incr = sine_ccr;

//uint32_t tri_ccr = 667;
uint32_t tri_ccr = 10666;   // still used by the sawtooth

//uint32_t tri_ccr_incr = tri_ccr;


void TIM2_IRQHandler(void){
	if(TIM2->SR & TIM_SR_UIF){
		TIM2->SR &= ~(TIM_SR_UIF);
		//sine
		if(type == 6){


//			curPos = 0;
//			voltage = sine_vals[curPos];
//			TIM2->CCR1 = sine_ccr;
			voltage = sine_vals[curPos];
//			curPos++;
			curPos += sine_step;   // [CHANGED] was curPos++. Jump by sine_step so 500 Hz can skip every other table entry (fewer points = more time per point)
			if(curPos >= len) curPos = 0;
		}
		//triangle
		else if(type == 7) {
//			triangleFlag = !triangleFlag;
//			if(!triangleFlag){
//				volt_increment = -25;
//			}
//			else {
//				volt_increment = 25;
//			}
//
//			voltage += volt_increment;
//			TIM2->CCR1 = tri_ccr;

//			if(curPos <= TRI_N/2){
			if(curPos <= tri_n/2){   // [CHANGED] was TRI_N/2. tri_n can now be 30 at 500 Hz
//				voltage = curPos * 100;
				voltage = curPos * tri_mv;   // [CHANGED] was curPos * 100. tri_mv is 200 at 500 Hz so the peak still reaches 3000 mV
			}
			else {
//				voltage = (TRI_N - curPos) * 100;
				voltage = (tri_n - curPos) * tri_mv;   // [CHANGED] was (TRI_N - curPos) * 100, same reason as above
			}
			curPos++;
//			if(curPos >= TRI_N) curPos = 0;
			if(curPos >= tri_n) curPos = 0;   // [CHANGED] was TRI_N. Wrap at the number of points actually in use
		}
		//sawtooth
		else if(type == 8){
			voltage = 0;
			TIM2->CCR1 = tri_ccr;

		} else {
			voltage = 3000;
		}

		uint16_t value = DAC_volt_conv(voltage);
		DAC_write(value);
	}

	else if(TIM2->SR & TIM_SR_CC1IF){

		TIM2->SR &= ~(TIM_SR_CC1IF);

//		if(type == 7 || type == 8){
		if(type == 8){
			TIM2->CCR1 += tri_ccr;
			voltage += volt_increment;
		}


//		if(type == 6){
//			voltage = sine_vals[curPos];
//			curPos++;
//			TIM2->CCR1 += sine_ccr;
//		}


		if(type == 9) voltage = 0;

//		voltage += volt_increment;
		uint16_t value = DAC_volt_conv(voltage);
		DAC_write(value);
	}
}

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* MCU Configuration--------------------------------------------------------*/
  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();
  SystemClock_Config();
  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  /* Initialize leds */
  BSP_LED_Init(LED_GREEN);
  /* Initialize USER push-button, will be used to trigger an interrupt each time it's pressed.*/
  BSP_PB_Init(BUTTON_USER, BUTTON_MODE_EXTI);

  RCC->AHB2ENR |= (RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_GPIOCEN);

  uint32_t new_ccr1 = TIM2->CCR1;
  uint32_t new_arr = TIM2->ARR;

  keypad_init();
  DAC_init();
  tim2_init();

  //need to figure out how to change clock speed to 32 Mhz, idk if this matters too much


  while (1)
  {
	  int input_num = key_pressed();

	  // move code so that it changes the arr, ccr1, etc anytime
	  // the button is pressed

	  if(input_num != -1){

		  TIM2->CR1 &= ~(TIM_CR1_CEN);

		  new_arr = TIM2->ARR;
		  new_ccr1 = TIM2->CCR1;
		  voltage = 0;
		  TIM2->CNT = 0;
		  curPos = 0;


		  if(input_num >= 1 && input_num <= 5){

			  if(type == 6 || type == 9) TIM2->CNT = 0;
			  increment = input_num * 100;

			  // [ADDED] at 500 Hz the ISR can't finish 60 points per period in time, so use half the points: sine skips every other
			  //         table entry (31 points) and triangle uses 30 points of 200 mV. All other frequencies keep the full point count.
			  if(increment == 500){
				  sine_step = 2;         // [ADDED] sine: use every other table entry
				  tri_n = TRI_N/2;       // [ADDED] triangle: 30 points per period
				  tri_mv = 200;          // [ADDED] triangle: 200 mV per point so 15 steps still reach 3000 mV
			  }
			  else {
				  sine_step = 1;         // [ADDED] sine: all 62 table entries
				  tri_n = TRI_N;         // [ADDED] triangle: 60 points per period
				  tri_mv = 100;          // [ADDED] triangle: 100 mV per point (30 steps up to 3000 mV)
			  }

			  new_arr = calc_arr(increment);

//			  if(type == 6) new_arr = calc_arr(increment * len);
			  if(type == 6) new_arr = calc_arr(increment * (len / sine_step));   // [CHANGED] points per period is now len/sine_step (62 or 31)
//			  if(type == 7) new_arr = calc_arr(increment * TRI_N);
			  if(type == 7) new_arr = calc_arr(increment * tri_n);   // [CHANGED] points per period is now tri_n (60 or 30)
			  new_ccr1 = calc_ccr1(new_arr, duty_cycle, type);

//			  if(type == 6) sine_ccr = new_arr/len;
			  // change was "if(type == 7 || type == 8)".
//			  if(type == 7 || type == 8) tri_ccr = new_arr/120;
			  if(type == 8) tri_ccr = new_arr/30;

		  }
		  if(input_num >= 6 && input_num <= 9){
			  type = input_num;
			  new_arr = default_arr;
			  increment = 100;

			  sine_step = 1;   // [ADDED] switching waveform returns to 100 Hz, so go back to the full 62 sine points
			  tri_n = TRI_N;   // [ADDED] and the full 60 triangle points
			  tri_mv = 100;    // [ADDED] and 100 mV per triangle step

//			  if(type == 6) new_ccr1 = sine_ccr;
			  if(type == 6) new_arr = calc_arr(increment * len);
			  else if(type == 7) new_arr = calc_arr(increment * TRI_N);
//			  else if(type == 7 || type == 8) {   // original
			  else if(type == 8) {

//				  triangleFlag = 0;
				  volt_increment = 100;
//				  new_ccr1 = tri_ccr;
				  uint32_t steps = 3000/volt_increment;
				  new_ccr1 = new_arr/steps;
				  tri_ccr = new_ccr1;
			  }
			  else if(type == 9) new_ccr1 = calc_ccr1(new_arr, duty_cycle, type);
		  }


		  if(input_num >= 10 && input_num <= 12){
			  if(input_num == 10 && duty_cycle > 0.1){
				  duty_cycle = duty_cycle - 0.1;
			  }
			  if(input_num == 11){
				  duty_cycle = 0.5;
			  }
			  if(input_num == 12 && duty_cycle < 0.9){
				  duty_cycle = duty_cycle + 0.1;
			  }

			  new_ccr1 = calc_ccr1(new_arr, duty_cycle, type);

		  }


		  if(type == 6 || type == 7) new_ccr1 = new_arr + 1;

		  TIM2->ARR = new_arr;
		  TIM2->CCR1 = new_ccr1;
		  TIM2->SR &= ~(TIM_SR_CC1IF | TIM_SR_UIF);

		  TIM2->CR1 |= (TIM_CR1_CEN);


	  }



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

  /** Configure the main internal regulator output voltage
  */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSICalibrationValue = 0;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_10;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_MSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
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
