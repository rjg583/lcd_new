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
#ifndef INC_DAJP_F303K8_DRIVER_H_
#define INC_DAJP_F303K8_DRIVER_H_

#include <stdbool.h> // Required for bool, true and false
#include "stdint.h"  // Required for uint32_t etc.
#include "stm32g4xx_hal.h"
#include <stdbool.h>  // Required for bool, true and false
#include <pthread.h>
#include "my_music_utils.h"

// PB_LCD_Microdelay attempts to delay by the requested number of microseconds
// (The factors were determined experimentally for the STM32F discovery
// board running at 16 MHz with no compiler optimisations.)
void LCR_MicroDelay (unsigned int delayInMicroSeconds) {
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	  DWT->CYCCNT = 0;
	  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
	uint32_t start = DWT->CYCCNT;
	  uint32_t ticks = delayInMicroSeconds * (SystemCoreClock / 1000000U);
	  while ((DWT->CYCCNT - start) < ticks);
}
// Provides a delay of approximately delay microseconds


// PWM setup


// Switch Definitions


// ADC Definitions


// Serial Definitions


// Function Generator Definitions


// ADC Sampling Definitions


// LCD Definitions
void LCD_Set_Data(uint8_t data);
void LCD_Set_RS(uint8_t data);
//void LCD_Set_RW(uint8_t data);
void LCD_Set_E(uint8_t data);
void LCD_Update(void);

extern void LCR_LCD_Init(void);
extern void LCR_LCD_Clear (void);
extern void LCR_LCD_GoToXY (int x, int y);
extern void LCR_LCD_WriteChar (char ch);
extern void LCR_LCD_WriteString (char *ch, int maxLength);
extern void LCR_LCD_DefineChar (int ch, char *data);

// Setting up the GPIO for the buttons, switches and ADC
extern void LCR_Init_Inputs(void);

#endif /* INC_DAJP_F303K8_DRIVER_H_ */
#define LCD_DELAY_CONST 500

void LCD_Set_Data(uint8_t data) {
	// This takes the lowest four bits in data and puts them on the
	// relevant pins of the LCD (LCD_D4 to LCD_D7) in four-bit mode.
	GPIOB->BSRR = (data & 0x1) ? 0x1 << 5 : 0x1 << (5+16);
	GPIOB->BSRR = (data & 0x2) ? 0x1 << 4 : 0x1 << (4+16);
	GPIOB->BSRR = (data & 0x4) ? 0x1 << 10 : 0x1 << (10+16);
	GPIOA->BSRR = (data & 0x8) ? 0x1 << 8 : 0x1 << (8+16);
}
void LCD_Set_RS(uint8_t data) {
	// Sets the RS control line to either high or low:
	GPIOB->BSRR = data ? 0x1 << 6 : 0x1 << (6+16);
}

//void LCD_Set_RW(uint8_t data) {
	// Sets the RW control line to either high or low:
	//GPIOA->BSRR  = data ? 0x1 << 7 : 0x1 << (7+16);
//}
void LCD_Set_E(uint8_t data) {
	// Sets the E control line to either high or low:
	GPIOA->BSRR = data ? 0x1 << 7 : 0x1 << (7+16);
}
uint8_t LCR_LCD_IsBusy () {
  // For now, I'll just use the delay version of this.  Wait for a ms:
  LCR_MicroDelay(2000);
  return 0;
}

enum eLCD_OP { READ_INSTRUCTION, WRITE_INSTRUCTION, READ_DATA, WRITE_DATA };

void LCR_LCD_Write (enum eLCD_OP op, uint8_t data) {
  // Writes a byte to the LCD.  This assumes four-bit mode.
  if (op == WRITE_DATA) LCD_Set_RS(1);
  else if (op == WRITE_INSTRUCTION) LCD_Set_RS(0);
  else return;

  unsigned int toWrite_High = (data >> 4) & 0x0f;
  unsigned int toWrite_Low = data & 0x0f;
  LCD_Set_Data(toWrite_High);
  LCR_MicroDelay(LCD_DELAY_CONST); LCD_Set_E(1);
  LCR_MicroDelay(LCD_DELAY_CONST); LCD_Set_E(0);
  LCD_Set_Data(toWrite_Low);
  LCR_MicroDelay(LCD_DELAY_CONST); LCD_Set_E(1);
  LCR_MicroDelay(LCD_DELAY_CONST); LCD_Set_E(0);
}
enum eTermType { PULLUP = 1, PULLDOWN = 2, PULLBOTH = 3, NOPULL = 0 };

void PB_LCD_Set_As_Output(int bit, GPIO_TypeDef* port) {
  unsigned long bitMask = ~(3UL << (2 * bit));
  port->MODER = (port->MODER & bitMask) | (1UL << (2 * bit));
  port->OTYPER &= ~(1UL << bit);
  port->OSPEEDR = (port->OSPEEDR & bitMask) | (2UL << (2 * bit));
  port->PUPDR = (port->PUPDR & bitMask) | (0UL << (2 * bit));
}

void LCR_LCD_Init (void) {

	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	DWT->CYCCNT = 0;
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
  // Enable GPIOA, GPIOB, and GPIOF clocks
  RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_GPIOBEN | RCC_AHB2ENR_GPIOFEN;

  // Control GPIO pins: PB6 (RS), PA7 (E)
  PB_LCD_Set_As_Output(6, GPIOB);
  PB_LCD_Set_As_Output(7, GPIOA);

  // Data GPIO pins: PB5 (D4), PB4 (D5), PB10 (D6), PA8 (D7)
  PB_LCD_Set_As_Output(5, GPIOB);
  PB_LCD_Set_As_Output(4, GPIOB);
  PB_LCD_Set_As_Output(10, GPIOB);
  PB_LCD_Set_As_Output(8, GPIOA);

  LCR_MicroDelay(15000);
  LCD_Set_RS(0);
  LCD_Set_Data(3);
  LCR_MicroDelay(5000); LCD_Set_E(1);
  LCR_MicroDelay(5000); LCD_Set_E(0);
  LCR_MicroDelay(5000); LCD_Set_E(1);
  LCR_MicroDelay(5000); LCD_Set_E(0);
  LCR_MicroDelay(5000); LCD_Set_E(1);
  LCR_MicroDelay(5000); LCD_Set_E(0);

  // Switch to 4-bit mode
  LCD_Set_Data(2);
  LCR_MicroDelay(5000); LCD_Set_E(1);
  LCR_MicroDelay(5000); LCD_Set_E(0);

  // Function set: 4-bit, 2-line, 5x8 font
  while (LCR_LCD_IsBusy());
  LCR_LCD_Write(WRITE_INSTRUCTION, 0x28);

  // Display ON, cursor OFF
  while (LCR_LCD_IsBusy());
  LCR_LCD_Write(WRITE_INSTRUCTION, 0x0c);

  // Clear display
  while (LCR_LCD_IsBusy());
  LCR_LCD_Write(WRITE_INSTRUCTION, 0x01);

  // Entry mode: increment cursor right
  while (LCR_LCD_IsBusy());
  LCR_LCD_Write(WRITE_INSTRUCTION, 0x06);


  // The three writes in the following block are a workaround for
  // an interesting problem.  If this is a power on, then the LCD
  // will have powered up in the default eight-bit mode.  In this
  // case, all three writes will be treated as eight-bit writes,
  // confirming the eight-bit mode.  However if this was a reset
  // of the processor, then the LCD won't have been reset, and
  // will already be in four-bit mode.  So you can't just start
  // writing assuming that the LCD was in eight-bit mode.
  //
  // If it was in four-bit mode, then the first two of these
  // writes will be treated as one combination eight-bit write,
  // setting the LCD back into eight-bit mode.  The third write
  // is then an eight-bit write confirming this.  Once the LCD is
  // in the known eight-bit mode, it can be put into four-bit
  // mode unambiguously.
  //
  // You can't wait for the LCD to say it's ready yet, as the
  // instruction set has to be chosen first (see datasheet).
  // So these operations have to go slowly:


  // Display ON/OFF Control: ON, no cursor
  while (LCR_LCD_IsBusy());
  LCR_LCD_Write(WRITE_INSTRUCTION, 0x0c);

  // Clear the display
  while (LCR_LCD_IsBusy());
  LCR_LCD_Write(WRITE_INSTRUCTION, 0x01);

  // Entry Mode Set: increment address (move right)
  while (LCR_LCD_IsBusy());
  LCR_LCD_Write(WRITE_INSTRUCTION, 0x06);
}
void LCR_LCD_Clear (void) {
  while (LCR_LCD_IsBusy());
  LCR_LCD_Write(WRITE_INSTRUCTION, 0x01);
}
void LCR_LCD_GoToXY (int x, int y) {
  while (LCR_LCD_IsBusy());
  if( y == 0 ) {
    LCR_LCD_Write(WRITE_INSTRUCTION, 0x80 | (x & 0x3F));
  }
  else if( y == 1 ) {
    LCR_LCD_Write(WRITE_INSTRUCTION, 0xC0 | (x & 0x3F));
  }
}
void LCR_LCD_WriteChar (char ch) {
  // Write a character to the data register on the LCD:
  while (LCR_LCD_IsBusy());
  LCR_LCD_Write(WRITE_DATA, ch);
}
void LCR_LCD_WriteString (char *s, int maxLength) {
  while(*s && maxLength-- > 0) {
	// LCR_MicroDelay(10000); // This works, but
    while (LCR_LCD_IsBusy()){} // This does not
    LCR_LCD_Write(WRITE_DATA, *s++);
  }
}
void LCR_LCD_DefineChar (int ch, char *data) {
	// Defines the character (ch can be 0 - 7 inclusive) to have the
	// pattern defined in the first eight entries in the data array.
	if (ch < 0 || ch > 7) return;
	LCR_LCD_Write(WRITE_INSTRUCTION, 0x40 + ch * 8);
	for (int u = 0; u < 8; u++) {
		LCR_LCD_Write(WRITE_DATA, data[u]);
	}
	LCR_LCD_Write(WRITE_INSTRUCTION, 0x80);
}

//Potentiometers



/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define UART_MAX_SIZE 64
#define AUDIO_BUF_SIZE 1024
#define SAMPLE_RATE 44100
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

COM_InitTypeDef BspCOMInit;
ADC_HandleTypeDef hadc1;

I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart4;
UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
#define POT1_THRESHOLD 25U
#define POT2_THRESHOLD 25U
#define ADC_MAX        4095U

uint32_t last_pot1 = 0xFFFFFFFFUL;
uint32_t last_pot2 = 0xFFFFFFFFUL;
char lcd_buf[17];

uint16_t audioBuffer[AUDIO_BUF_SIZE];
uint32_t phasePointer = 0;

volatile uint8_t fill_ping = 0;
volatile uint8_t fill_pong = 0;

uint8_t UART_rxBuffer[128];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_ADC1_Init(void);
static void MX_UART4_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

uint8_t byte;
uint8_t scale;

uint32_t rxStuffHereFlag = 0;
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size) {
    if (huart->Instance == USART1) {
        // 'Size' gives you the exact number of bytes actually received
        // Process data up to rx_buffer[Size - 1]
    	rxStuffHereFlag = Size;

    	// Abort any remaining DMA transfer before re-initiating
        HAL_UART_AbortReceive(huart);

        // Re-start reception
        HAL_UARTEx_ReceiveToIdle_DMA(&huart1, UART_rxBuffer, UART_MAX_SIZE);
    }
}

enum key{
	error,
	c,
	csharp,
	d,
	dsharp,
	e,
	f,
	fsharp,
	g,
	gsharp,
	a,
	asharp,
	b

};
enum scaletype{
	scale_error,
	major,
	natural_minor,
	harmonic_minor,
	major_pentatonic,
	minor_pentatonic,
	blues,
	chromatic,
	whole_tone,
	Lydian,
	Ionian,
	Mixolydian,
	Dorian,
	Phrygian,
	Locrian,
	Reserved
};

const char *key_to_name(enum key k) {
    switch (k) {
        case error:  return "ERR";
        case c:      return "C";
        case csharp: return "C#";
        case d:      return "D";
        case dsharp: return "D#";
        case e:      return "E";
        case f:      return "F";
        case fsharp: return "F#";
        case g:      return "G";
        case gsharp: return "G#";
        case a:      return "A";
        case asharp: return "A#";
        case b:      return "B";
        default:     return "ERR";
    }
}
const char *scale_type_to_name(enum scaletype s) {
    switch (s) {
    	case scale_error:	   return "Error";
        case major:            return "Major";
        case natural_minor:    return "Natural Minor";
        case harmonic_minor:   return "Harm Minor";
        case major_pentatonic: return "Major Pent";
        case minor_pentatonic: return "Minor Pent";
        case blues:            return "Blues";
        case chromatic:        return "Chromatic";
        case whole_tone:       return "Whole Tone";
        case Lydian:           return "Lydian";
        case Ionian:           return "Ionian";
        case Mixolydian:       return "Mixolydian";
        case Dorian:           return "Dorian";
        case Phrygian:         return "Phrygian";
        case Locrian:          return "Locrian";
        case Reserved:         return "Reserved";

        default:                     return "ERR";
    }
}
void lcd_print_key_and_scale(enum key k, enum scaletype s) {
    char line[17]; // 16 chars + '\0' for a standard 16-column LCD

    // Example output: "C# Harm Minor   "
    snprintf(line, sizeof(line), "%-2s %-13s", key_to_name(k), scale_type_to_name(s));

    LCR_LCD_GoToXY(0, 0);
    LCR_LCD_WriteString(line, 16);
}

uint32_t Read_ADC_Channel(uint32_t channel) {
    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel = channel;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_47CYCLES_5;
    sConfig.SingleDiff = ADC_SINGLE_ENDED;
    sConfig.OffsetNumber = ADC_OFFSET_NONE;
    sConfig.Offset = 0;

    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK) {
        Error_Handler();
    }

    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, 10);
    uint32_t val = HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);

    return val; // Returns 0 to 4095 (12-bit resolution)
}

int wavetype=0;
void toggleWavetypes(){
	LCR_LCD_Clear();
	wavetype++;
	LCR_LCD_GoToXY(0, 0);
	LCR_LCD_WriteString("Wave type:", 16);
	if (wavetype==1){
		LCR_LCD_GoToXY(0, 1);
		LCR_LCD_WriteString("Sine ", 16);

	}
	if (wavetype==2){
			LCR_LCD_GoToXY(0, 1);
			LCR_LCD_WriteString("Square ", 16);

		}
	if (wavetype==3){
			LCR_LCD_GoToXY(0, 1);
			LCR_LCD_WriteString("Triangle ", 16);


		}
	if (wavetype==4){
			LCR_LCD_GoToXY(0, 1);
			LCR_LCD_WriteString("Sawtooth", 16);

		}
	if (wavetype==5){
			wavetype=1;
			LCR_LCD_GoToXY(0, 1);
			LCR_LCD_WriteString("Sine ", 16);
		}
}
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

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_ADC1_Init();
  MX_UART4_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  HAL_Delay(50);
  LCR_LCD_Init();
  HAL_Delay(50);
  LCR_LCD_Init();
  HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);
  /* USER CODE END 2 */

  /* Initialize leds */
  BSP_LED_Init(LED_GREEN);

  /* Initialize USER push-button, will be used to trigger an interrupt each time it's pressed.*/
  BSP_PB_Init(BUTTON_USER, BUTTON_MODE_EXTI);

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
  char lcd_buf[17]; // 16 chars + null terminator for a 16x2 LCD
  LCR_LCD_Clear();
  uint8_t byte = UART_rxBuffer[0];
  uint8_t scale = (byte >> 7) & 0x01U;



  while (1)
  {
	  lcd_print_key_and_scale(1,2);

	  uint32_t pot1 = 0;
	 	  uint32_t pot2 = 0;
	 	  uint8_t got_pot1 = 0;
	 	  uint8_t got_pot2 = 0;

	 	  if (HAL_ADC_Start(&hadc1) == HAL_OK)
	 	  {
	 	    /* Rank 1: Potentiometer 1 */
	 	    if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
	 	    {
	 	      pot1 = HAL_ADC_GetValue(&hadc1);
	 	      got_pot1 = 1;
	 	    }

	 	    /* Rank 2: Potentiometer 2 */
	 	    if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
	 	    {
	 	      pot2 = HAL_ADC_GetValue(&hadc1);
	 	      got_pot2 = 1;
	 	    }

	 	    HAL_ADC_Stop(&hadc1);
	 	  }

	 	  uint32_t diff1 = (pot1 > last_pot1) ? (pot1 - last_pot1) : (last_pot1 - pot1);
	 	  uint32_t diff2 = (pot2 > last_pot2) ? (pot2 - last_pot2) : (last_pot2 - pot2);

	 	  uint8_t pot1_changed = (got_pot1 && (last_pot1 == 0xFFFFFFFFUL || diff1 >= POT1_THRESHOLD));
	 	  uint8_t pot2_changed = (got_pot2 && (last_pot2 == 0xFFFFFFFFUL || diff2 >= POT2_THRESHOLD));

	 	  if (pot1_changed || pot2_changed)
	 	  {
	 	    if (pot1_changed)
	 	    {
	 	      last_pot1 = pot1;
	 	    }
	 	    if (pot2_changed)
	 	    {
	 	      last_pot2 = pot2;
	 	    }

	 	    uint32_t pot1_pct = (last_pot1 * 100U) / ADC_MAX;
	 	    uint32_t pot2_pct = (last_pot2 * 100U) / ADC_MAX;

	 	    /* Row 0: Potentiometer 1 (exact 16 chars) */
	 	    LCR_LCD_GoToXY(0, 0);
	 	    snprintf(lcd_buf, sizeof(lcd_buf), "P1:%4lu (%3lu%%)  ", (unsigned long)last_pot1, (unsigned long)pot1_pct);
	 	    LCR_LCD_WriteString(lcd_buf, 16);

	 	    /* Row 1: Potentiometer 2 (exact 16 chars) */
	 	    LCR_LCD_GoToXY(1, 0);
	 	    snprintf(lcd_buf, sizeof(lcd_buf), "P2:%4lu (%3lu%%)  ", (unsigned long)last_pot2, (unsigned long)pot2_pct);
	 	    LCR_LCD_WriteString(lcd_buf, 16);
	 	  }

      // Check if button on PA4 is pressed (active-low)
            if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_4) == GPIO_PIN_RESET)
            {
                HAL_Delay(20); // Simple debounce delay
                if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_4) == GPIO_PIN_RESET)
                {
                	toggleWavetypes();

                    // Wait until button is released so it triggers once per press
                    while (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_4) == GPIO_PIN_RESET);
                }
            }


      HAL_Delay(100);
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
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
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
  RCC_OscInitStruct.PLL.PLLN = 85;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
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
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_MultiModeTypeDef multimode = {0};
  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.GainCompensation = 0;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc1.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the ADC multi-mode
  */
  multimode.Mode = ADC_MODE_INDEPENDENT;
  if (HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_2CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x40B285C2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief UART4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_UART4_Init(void)
{

  /* USER CODE BEGIN UART4_Init 0 */

  /* USER CODE END UART4_Init 0 */

  /* USER CODE BEGIN UART4_Init 1 */

  /* USER CODE END UART4_Init 1 */
  huart4.Instance = UART4;
  huart4.Init.BaudRate = 115200;
  huart4.Init.WordLength = UART_WORDLENGTH_8B;
  huart4.Init.StopBits = UART_STOPBITS_1;
  huart4.Init.Parity = UART_PARITY_NONE;
  huart4.Init.Mode = UART_MODE_TX_RX;
  huart4.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart4.Init.OverSampling = UART_OVERSAMPLING_16;
  huart4.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart4.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart4.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_MultiProcessor_Init(&huart4, 0, UART_WAKEUPMETHOD_IDLELINE) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart4, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart4, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN UART4_Init 2 */

  /* USER CODE END UART4_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_MultiProcessor_Init(&huart1, 0, UART_WAKEUPMETHOD_IDLELINE) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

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
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin : BTN_1_Pin */
  GPIO_InitStruct.Pin = BTN_1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(BTN_1_GPIO_Port, &GPIO_InitStruct);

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
