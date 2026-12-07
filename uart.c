#include "uart.h"
#include "stm32f10x.h"

#define UART_BAUD 9600U

void UART_Init(void)
{
    SystemCoreClockUpdate();
    uint32_t pclk2 = SystemCoreClock;
    uint32_t prescaler = (RCC->CFGR & RCC_CFGR_PPRE2) >> 11;
    if (prescaler >= 4U) {
        pclk2 >>= prescaler - 3U;
    }

    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_USART1EN;
    (void)RCC->APB2ENR;

    // PA9: AF push-pull, 10 MHz. PA10: input with pull-up.
    GPIOA->BSRR = 1U << 10;
    GPIOA->CRH = (GPIOA->CRH & ~((0xFU << 4) | (0xFU << 8)))
                | (0x9U << 4) | (0x8U << 8);

    USART1->CR1 = 0;
    USART1->CR2 = 0; // One stop bit.
    USART1->CR3 = 0; // No hardware flow control.
    USART1->BRR = (pclk2 + UART_BAUD / 2U) / UART_BAUD;
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
}

void UART_Write(uint8_t data)
{
    while ((USART1->SR & USART_SR_TXE) == 0U) {
    }
    USART1->DR = data;
}

uint8_t UART_Read(void)
{
    while ((USART1->SR & USART_SR_RXNE) == 0U) {
#ifdef PICSIMLAB
        // A GPIO input read lets the QEMU bridge advance the virtual RX pin.
        (void)GPIOA->IDR;
#endif
    }
    return (uint8_t)USART1->DR;
}