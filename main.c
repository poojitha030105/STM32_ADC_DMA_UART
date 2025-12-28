#include <stdint.h>
#include "stm32f411xe.h"

/* ================= CLOCK ================= */
#define SYS_FREQ        16000000
#define APB1_CLK        SYS_FREQ

/* ================= UART ================= */
#define GPIOAEN         (1U << 0)
#define UART2EN         (1U << 17)

#define CR1_TE          (1U << 3)
#define CR1_UE          (1U << 13)
#define SR_TXE          (1U << 7)

#define UART_BAUDRATE   115200

/* ================= GLOBAL ================= */
volatile uint16_t adc_value;

/* ================= FUNCTION PROTOTYPES ================= */
static void uart_set_baudrate(USART_TypeDef *USARTx, uint32_t clk, uint32_t baud);
static uint16_t compute_uart_bd(uint32_t clk, uint32_t baud);

void uart2_tx_init(void);
void uart2_write(int ch);

void tim2_100hz_init(void);
void adc1_init(void);
void dma2_init(void);

/* ================= MAIN ================= */
int main(void)
{
    uart2_tx_init();
    dma2_init();
    adc1_init();
    tim2_100hz_init();

    while (1)
    {
        /* Everything handled by hardware + DMA ISR */
    }
}

/* ================= UART ================= */
void uart2_tx_init(void)
{
    RCC->AHB1ENR |= GPIOAEN;
    RCC->APB1ENR |= UART2EN;

    /* PA2 -> AF7 (USART2_TX) */
    GPIOA->MODER &= ~(3U << 4);
    GPIOA->MODER |=  (2U << 4);

    GPIOA->AFR[0] &= ~(0xF << 8);
    GPIOA->AFR[0] |=  (7U  << 8);

    uart_set_baudrate(USART2, APB1_CLK, UART_BAUDRATE);

    USART2->CR1 |= CR1_TE;
    USART2->CR1 |= CR1_UE;
}

void uart2_write(int ch)
{
    while (!(USART2->SR & SR_TXE)) {}
    USART2->DR = (ch & 0xFF);
}

static void uart_set_baudrate(USART_TypeDef *USARTx, uint32_t clk, uint32_t baud)
{
    USARTx->BRR = compute_uart_bd(clk, baud);
}

static uint16_t compute_uart_bd(uint32_t clk, uint32_t baud)
{
    return ((clk + (baud / 2U)) / baud);
}

/* ================= TIMER2 (100 Hz + TRGO) ================= */
void tim2_100hz_init(void)
{
    RCC->APB1ENR |= (1U << 0);   // TIM2EN

    TIM2->PSC = 1599;            // 16MHz / 1600 = 10kHz
    TIM2->ARR = 99;              // 10kHz / 100 = 100Hz

    /* TRGO = Update Event */
    TIM2->CR2 |= (2U << 4);

    TIM2->CR1 |= (1U << 0);      // Enable timer
}

/* ================= ADC1 (Triggered by TIM2) ================= */
void adc1_init(void)
{
    RCC->AHB1ENR |= GPIOAEN;
    RCC->APB2ENR |= (1U << 8);   // ADC1EN

    /* PA0 analog mode */
    GPIOA->MODER |= (3U << 0);

    ADC1->CR2 = 0;
    ADC1->SQR3 = 0;              // Channel 0
    ADC1->CR2 |= (1U << 8);      // DMA enable
    ADC1->CR2 |= (1U << 9);      // DDS
    ADC1->CR2 |= (1U << 28);     // EXTEN rising edge
    ADC1->CR2 |= (3U << 24);     // EXTSEL = TIM2_TRGO
    ADC1->CR2 |= (1U << 0);      // ADC ON
}

/* ================= DMA2 (ADC → RAM) ================= */
void dma2_init(void)
{
    RCC->AHB1ENR |= (1U << 22);  // DMA2EN

    DMA2_Stream0->CR = 0;
    DMA2_Stream0->PAR  = (uint32_t)&ADC1->DR;
    DMA2_Stream0->M0AR = (uint32_t)&adc_value;
    DMA2_Stream0->NDTR = 1;

    DMA2_Stream0->CR |= (0U << 25);   // Channel 0
    DMA2_Stream0->CR |= (1U << 8);    // Circular
    DMA2_Stream0->CR |= (1U << 4);    // TC interrupt
    DMA2_Stream0->CR |= (1U << 0);    // Enable DMA

    NVIC_EnableIRQ(DMA2_Stream0_IRQn);
}

/* ================= DMA ISR ================= */
void DMA2_Stream0_IRQHandler(void)
{
    if (DMA2->LISR & (1U << 5))   // TCIF0
    {
        DMA2->LIFCR |= (1U << 5);

        /* Send ADC value via UART */
        uint16_t val = adc_value;
        uart2_write('0' + (val / 1000) % 10);
        uart2_write('0' + (val / 100)  % 10);
        uart2_write('0' + (val / 10)   % 10);
        uart2_write('0' + (val % 10));
        uart2_write('\r');
        uart2_write('\n');
    }
}
