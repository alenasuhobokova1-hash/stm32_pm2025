#include <stdint.h>
#include "stm32f10x.h"

#define PIN_DC 1U
#define PIN_RES 2U
#define PIN_CS 4U
#define PIN_SCK 5U
#define PIN_MOSI 7U

void sys_delay(uint32_t ticks) {
    for (volatile uint32_t i = 0; i < ticks; i++);
}

void SPI1_Init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN | RCC_APB2ENR_SPI1EN;

    GPIOA->CRL &= ~(0xF0FF0FF0U);

    GPIOA->CRL |= (0x3U << 4) | (0x3U << 8) | (0x3U << 16);

    GPIOA->CRL |= (0xBU << 20) | (0xBU << 28);

    GPIOA->ODR |= (1U << PIN_CS) | (1U << PIN_RES);

    SPI1->CR1 = SPI_CR1_CPOL | SPI_CR1_CPHA | SPI_CR1_MSTR |
                SPI_CR1_BR | SPI_CR1_SSM | SPI_CR1_SSI | SPI_CR1_SPE;
}

void SPI1_Write(uint8_t data) {
    while (!(SPI1->SR & SPI_SR_TXE));

    SPI1->DR = data;

    while (!(SPI1->SR & SPI_SR_RXNE));
    (void)SPI1->DR;

    while (SPI1->SR & SPI_SR_BSY);
}

uint8_t SPI1_Read(void) {
    while (!(SPI1->SR & SPI_SR_TXE));
    SPI1->DR = 0;
    while (!(SPI1->SR & SPI_SR_RXNE));
    uint8_t data = (uint8_t)SPI1->DR;
    while (SPI1->SR & SPI_SR_BSY);
    return data;
}

void oled_send_cmd(uint8_t cmd) {
    GPIOA->ODR &= ~(1U << PIN_CS);
    GPIOA->ODR &= ~(1U << PIN_DC);
    sys_delay(100);
    SPI1_Write(cmd);
    GPIOA->ODR |= (1U << PIN_CS);
}

void oled_send_data(uint8_t data) {
    GPIOA->ODR &= ~(1U << PIN_CS);
    GPIOA->ODR |= (1U << PIN_DC);
    sys_delay(100);
    SPI1_Write(data);
    GPIOA->ODR |= (1U << PIN_CS);
}

void oled_setup(void) {
    GPIOA->ODR &= ~(1U << PIN_RES);
    sys_delay(50000);
    GPIOA->ODR |= (1U << PIN_RES);
    sys_delay(50000);

    oled_send_cmd(0xAE);

    oled_send_cmd(0xA8);
    oled_send_cmd(0x3F);
    oled_send_cmd(0xD3);
    oled_send_cmd(0x00);
    oled_send_cmd(0x40);
    oled_send_cmd(0xDA);
    oled_send_cmd(0x12);
    oled_send_cmd(0xA4);
    oled_send_cmd(0xA6);

    oled_send_cmd(0x20);
    oled_send_cmd(0x00);

    oled_send_cmd(0x8D);
    oled_send_cmd(0x14);
}

static const uint8_t digit_font[10][5] = {
    {0x3E, 0x51, 0x49, 0x45, 0x3E},
    {0x00, 0x42, 0x7F, 0x40, 0x00},
    {0x42, 0x61, 0x51, 0x49, 0x46},
    {0x21, 0x41, 0x45, 0x4B, 0x31},
    {0x18, 0x14, 0x12, 0x7F, 0x10},
    {0x27, 0x45, 0x45, 0x45, 0x39},
    {0x3C, 0x4A, 0x49, 0x49, 0x30},
    {0x01, 0x71, 0x09, 0x05, 0x03},
    {0x36, 0x49, 0x49, 0x49, 0x36},
    {0x06, 0x49, 0x49, 0x29, 0x1E}
};

static uint8_t screen_buffer[128U * 64U / 8U];
static volatile uint8_t current_digit = 0;

static void oled_draw_digit(uint8_t digit) {
    for (uint32_t i = 0; i < sizeof(screen_buffer); i++) {
        screen_buffer[i] = 0;
    }

    for (uint8_t col = 0; col < 5; col++) {
        for (uint8_t row = 0; row < 7; row++) {
            if (digit_font[digit][col] & (1U << row)) {
                for (uint8_t dy = 0; dy < 6; dy++) {
                    uint8_t y = 11U + row * 6U + dy;
                    for (uint8_t dx = 0; dx < 6; dx++) {
                        uint8_t x = 49U + col * 6U + dx;
                        screen_buffer[(y / 8U) * 128U + x] |= (uint8_t)(1U << (y % 8U));
                    }
                }
            }
        }
    }

    oled_send_cmd(0x21);
    oled_send_cmd(0x00);
    oled_send_cmd(0x7F);
    oled_send_cmd(0x22);
    oled_send_cmd(0x00);
    oled_send_cmd(0x07);

    for (uint32_t i = 0; i < sizeof(screen_buffer); i++) {
        oled_send_data(screen_buffer[i]);
    }
}

void TIM1_Init(void) {
    SystemCoreClockUpdate();
    uint32_t timer_clock = SystemCoreClock;
    uint32_t apb2_prescaler = (RCC->CFGR & RCC_CFGR_PPRE2) >> 11;

    if (apb2_prescaler >= 4U) {
        timer_clock >>= (apb2_prescaler - 3U);
        timer_clock *= 2U;
    }

    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    RCC->APB2RSTR |= RCC_APB2RSTR_TIM1RST;
    RCC->APB2RSTR &= ~RCC_APB2RSTR_TIM1RST;

    TIM1->CR1 = TIM_CR1_ARPE;
    TIM1->PSC = timer_clock / 10000U - 1U;
    TIM1->ARR = 10000U - 1U;
    TIM1->CNT = 0;
    TIM1->EGR = TIM_EGR_UG;
    TIM1->SR = 0;

    NVIC_ClearPendingIRQ(TIM1_UP_IRQn);
    NVIC_SetPriority(TIM1_UP_IRQn, 2U);
    NVIC_EnableIRQ(TIM1_UP_IRQn);
    TIM1->DIER = TIM_DIER_UIE;
    TIM1->CR1 |= TIM_CR1_CEN;
}

void TIM1_UP_IRQHandler(void) {
    if (TIM1->SR & TIM_SR_UIF) {
        TIM1->SR = (uint16_t)~TIM_SR_UIF;
        current_digit = (uint8_t)((current_digit + 1U) % 10U);
        oled_draw_digit(current_digit);
    }
}

int main(void) {
    SPI1_Init();
    oled_setup();
    oled_draw_digit(0);
    oled_send_cmd(0xAF);
    TIM1_Init();

    while (1) {
        __WFI();
    }
}