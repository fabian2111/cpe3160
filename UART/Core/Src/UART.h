/*
 * UART.h
 *
 *  Created on: Dec 17, 2026
 *      Author: miguel
 */


#include "main.h"

#define F_CK       4000000UL                     /* default MSI clock */
#define BAUD       115200UL
#define BRR_VALUE  ((F_CK + BAUD / 2) / BAUD)    /* = 35 */
#define ESC        0x1B

static void UART_init(void)
{
  RCC->APB1ENR1 |= RCC_APB1ENR1_USART2EN;

  USART2->CR1 = 0;                               /* 8N1, 16x oversampling */
  USART2->CR2 = 0;
  USART2->CR3 = 0;
  USART2->BRR = BRR_VALUE;
  USART2->CR1 |= USART_CR1_TE | USART_CR1_RE;
  USART2->CR1 |= USART_CR1_UE;
}

static void UART_write(char c)
{
  while (!(USART2->ISR & USART_ISR_TXE)) { }
  USART2->TDR = (uint8_t)c;
}

static void UART_print(const char *str)
{
  while (*str != '\0')
  {
    UART_write(*str++);
  }
}

static void USART_ESC_Code(const char *code)
{
  UART_write(ESC);
  UART_print(code);
}

void USART2_IRQHandler(void)
{
  if (USART2->ISR & USART_ISR_ORE)
  {
    USART2->ICR = USART_ICR_ORECF;
  }

  if (USART2->ISR & USART_ISR_RXNE)
  {
    char c = (char)USART2->RDR;                  /* reading clears RXNE */

    switch (c)
    {
      case 'R': USART_ESC_Code("[31m"); break;   /* red   */
      case 'G': USART_ESC_Code("[32m"); break;   /* green */
      case 'B': USART_ESC_Code("[34m"); break;   /* blue  */
      case 'W': USART_ESC_Code("[37m"); break;   /* white */
      default:  UART_write(c);          break;   /* echo  */
    }
  }
}
