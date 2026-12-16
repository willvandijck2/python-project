// Minimale code om een DS18B20 uit te lezen op een Nucleo-F091RC.
// Datapin: PC1 (A4 op het Nucleo Extension Shield V2).
// De temperatuur wordt via USART2 (USB, 9600 baud) verstuurd.

// Includes.
#include "stm32f091xc.h"
#include "stdio.h"
#include "stdbool.h"
#include "usart2.h"
#include "main.h"

// Datapin van de DS18B20: PC1.
// OPM: PC1 heeft op het shield een 10k pull-up naar 3V3 (via SW4). Druk SW4 niet in tijdens het meten.
#define DQ_PORT		GPIOC
#define DQ_PIN		1

static volatile uint32_t ticks = 0;

static void InitDs18b20(void);
static bool ReadDs18b20(float *temperature);

// Entry point.
int main(void)
{
	float temperature = 0;
	char buffer[30];

	// Initialisaties.
	SystemClock_Config();
	InitUsart2(9600);
	InitDs18b20();

	while (1)
	{
		if(ReadDs18b20(&temperature))
			sprintf(buffer, "%.2f C\r\n", temperature);
		else
			sprintf(buffer, "Geen sensor\r\n");

		StringToUsart2(buffer);
		WaitForMs(250);
	}
}

// Handler die iedere 1ms afloopt.
void SysTick_Handler(void)
{
	ticks++;
}

// Wachtfunctie via de SysTick.
void WaitForMs(uint32_t timespan)
{
	uint32_t startTime = ticks;

	while(ticks < startTime + timespan);
}

// ---------------------------------------------------------------------------
// DS18B20 (1-Wire)
// ---------------------------------------------------------------------------

// Wachtfunctie in microseconden via TIM14 (vrij lopende teller van 1 MHz).
static void DelayUs(uint16_t us)
{
	TIM14->CNT = 0;
	while(TIM14->CNT < us);
}

static void InitDs18b20(void)
{
	// Klokken: GPIOC en TIM14.
	RCC->AHBENR |= RCC_AHBENR_GPIOCEN;
	RCC->APB1ENR |= RCC_APB1ENR_TIM14EN;

	// TIM14 als vrij lopende teller van 1 MHz (48 MHz / 48).
	TIM14->PSC = 47;
	TIM14->ARR = 0xFFFF;
	TIM14->EGR = TIM_EGR_UG;
	TIM14->CR1 |= TIM_CR1_CEN;

	// Pin als open-drain output, lijn losgelaten (hoog via pull-up).
	DQ_PORT->OTYPER |= (1 << DQ_PIN);
	DQ_PORT->ODR |= (1 << DQ_PIN);
	DQ_PORT->MODER = (DQ_PORT->MODER & ~(3 << (DQ_PIN * 2))) | (1 << (DQ_PIN * 2));
}

static inline void DqLow(void)		{ DQ_PORT->BSRR = (1 << (DQ_PIN + 16)); }
static inline void DqRelease(void)	{ DQ_PORT->BSRR = (1 << DQ_PIN); }
static inline bool DqSample(void)	{ return (DQ_PORT->IDR & (1 << DQ_PIN)) != 0; }

static bool OneWireReset(void)
{
	bool present;

	__disable_irq();
	DqLow();
	DelayUs(480);
	DqRelease();
	DelayUs(70);
	present = !DqSample();		// Sensor trekt de lijn laag als hij er is.
	__enable_irq();
	DelayUs(410);

	return present;
}

static void OneWireWriteBit(bool bit)
{
	__disable_irq();
	DqLow();
	if(bit)
	{
		DelayUs(6);
		DqRelease();
		DelayUs(64);
	}
	else
	{
		DelayUs(60);
		DqRelease();
		DelayUs(10);
	}
	__enable_irq();
}

static bool OneWireReadBit(void)
{
	bool bit;

	__disable_irq();
	DqLow();
	DelayUs(6);
	DqRelease();
	DelayUs(9);
	bit = DqSample();
	__enable_irq();
	DelayUs(55);

	return bit;
}

static void OneWireWriteByte(uint8_t data)
{
	for(uint8_t i = 0; i < 8; i++)
		OneWireWriteBit((data >> i) & 0x01);		// LSB eerst.
}

static uint8_t OneWireReadByte(void)
{
	uint8_t data = 0;

	for(uint8_t i = 0; i < 8; i++)
		if(OneWireReadBit())
			data |= (1 << i);

	return data;
}

// Temperatuur lezen (één sensor op de lijn). Geeft false terug als er geen sensor antwoordt.
static bool ReadDs18b20(float *temperature)
{
	if(!OneWireReset())
		return false;

	OneWireWriteByte(0xCC);			// Skip ROM.
	OneWireWriteByte(0x44);			// Convert T.
	WaitForMs(750);					// Conversietijd bij 12 bit.

	if(!OneWireReset())
		return false;

	OneWireWriteByte(0xCC);			// Skip ROM.
	OneWireWriteByte(0xBE);			// Read scratchpad.
	uint8_t lsb = OneWireReadByte();
	uint8_t msb = OneWireReadByte();

	int16_t raw = (int16_t)((msb << 8) | lsb);
	*temperature = raw / 16.0f;

	return true;
}

// ---------------------------------------------------------------------------

// Klokken instellen (48 MHz) en SysTick op 1 ms.
void SystemClock_Config(void)
{
	RCC->CR |= RCC_CR_HSITRIM_4;
	RCC->CR  |= RCC_CR_HSION;
	while((RCC->CR & RCC_CR_HSIRDY) == 0);

	RCC->CFGR &= ~RCC_CFGR_SW;
	while((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI);

	RCC->CR &= ~RCC_CR_PLLON;
	while((RCC->CR & RCC_CR_PLLRDY) != 0);

	RCC->CFGR |= RCC_CFGR_PLLSRC_HSI_PREDIV;
	RCC->CFGR2 |= RCC_CFGR2_PREDIV_DIV2;
	RCC->CFGR |= RCC_CFGR_PLLMUL12;

	FLASH->ACR |= FLASH_ACR_LATENCY;

	RCC->CR |= RCC_CR_PLLON;
	while((RCC->CR & RCC_CR_PLLRDY) == 0);

	RCC->CFGR |= RCC_CFGR_SW_PLL;
	while((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

	RCC->CFGR |= RCC_CFGR_HPRE_DIV1;
	RCC->CFGR |= RCC_CFGR_PPRE_DIV1;

	SystemCoreClockUpdate();
	SysTick_Config(48000);
}
