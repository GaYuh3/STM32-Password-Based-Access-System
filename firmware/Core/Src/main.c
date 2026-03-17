#include "main.h"
#include <string.h>
#include <stdio.h>

/* Password variables */
static const unsigned char defaultPassword[5] = {1, 2, 3, 4, 5};
static unsigned char passVariable[5];
static unsigned char passKey = 0;
static int attempts_left = 3;

/* Keypad configuration */
const uint16_t row_pins[4] = {GPIO_PIN_4, GPIO_PIN_5, GPIO_PIN_6, GPIO_PIN_7};
/* Swapped COL pins: COL1=PB0, COL2=PB2, COL3=PB1 */
const uint16_t col_pins[3] = {GPIO_PIN_0, GPIO_PIN_2, GPIO_PIN_1};

const unsigned char key_map[4][3] = {
    {1, 3, 2},
    {4, 6, 5},
    {7, 9, 8},
    {'*', '#', 0}
};

/* Function prototypes */
void SystemClock_Config(void);
void MX_GPIO_Init(void);
void LCD_Init(void);
void LCD_Command(unsigned char cmd);
void LCD_Data(unsigned char data);
void LCD_String(char *str);
void LCD_SetCursor(unsigned char row, unsigned char col);
void LCD_Clear(void);
void Buzzer_Beep(uint16_t duration);
void Motor_Control(uint8_t state);
int scan_keypad(void);

int main(void) {
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    LCD_Init();

    LCD_Clear();
    LCD_String("Password System");
    LCD_SetCursor(1, 0);
    LCD_String("Initializing...");
    HAL_Delay(2000);

    while (attempts_left > 0) {
        LCD_Clear();
        LCD_String("Enter Password:");
        LCD_SetCursor(1, 0);
        passKey = 0;

        while (passKey < 5) {
            int key = scan_keypad();
            if (key != -1) {
                if ((key >= 0 && key <= 9)) {
                    passVariable[passKey++] = key;
                    Buzzer_Beep(100);
                    LCD_Data('*');
                }
            }
        }

        uint8_t correct = 1;
        for (int i = 0; i < 5; i++) {
            if (passVariable[i] != defaultPassword[i]) {
                correct = 0;
                break;
            }
        }

        LCD_Clear();
        if (correct) {
            LCD_String("Access Granted!");
            LCD_SetCursor(1, 0);
            LCD_String("Motor ON");
            Motor_Control(1);
            HAL_Delay(3000);
            Motor_Control(0);
            break;
        } else {
            attempts_left--;
            LCD_String("Wrong Password!");
            LCD_SetCursor(1, 0);
            char msg[20];
            sprintf(msg, "Tries Left: %d", attempts_left);
            LCD_String(msg);
            Buzzer_Beep(1000);
            HAL_Delay(2000);
        }
    }

    if (attempts_left == 0) {
        LCD_Clear();
        LCD_String("Access Blocked!");
        LCD_SetCursor(1, 0);
        LCD_String("Try Later.");
        while (1); // Lock system
    }
}

/* Keypad scanning function */
int scan_keypad(void) {
    static uint32_t last_key_time = 0;
    if (HAL_GetTick() - last_key_time < 150) return -1;

    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2, GPIO_PIN_SET);

    for (int col = 0; col < 3; col++) {
        HAL_GPIO_WritePin(GPIOB, col_pins[col], GPIO_PIN_RESET);
        HAL_Delay(1);

        for (int row = 0; row < 4; row++) {
            if (HAL_GPIO_ReadPin(GPIOB, row_pins[row]) == GPIO_PIN_RESET) {
                while (HAL_GPIO_ReadPin(GPIOB, row_pins[row]) == GPIO_PIN_RESET);
                last_key_time = HAL_GetTick();
                HAL_GPIO_WritePin(GPIOB, col_pins[col], GPIO_PIN_SET);
                return key_map[row][col];
            }
        }
        HAL_GPIO_WritePin(GPIOB, col_pins[col], GPIO_PIN_SET);
    }
    return -1;
}

/* Motor control */
void Motor_Control(uint8_t state) {
    if (state) {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_SET);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET);
    } else {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET);
    }
}

/* Buzzer */
void Buzzer_Beep(uint16_t duration) {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_SET);
    HAL_Delay(duration);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_RESET);
}

/* LCD Init + functions */
void LCD_Init(void) {
    HAL_Delay(50);
    LCD_Command(0x38);
    LCD_Command(0x0C);
    LCD_Command(0x06);
    LCD_Command(0x01);
    HAL_Delay(2);
}

void LCD_Command(unsigned char cmd) {
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
    GPIOA->ODR = (GPIOA->ODR & 0x00FF) | (cmd << 8);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_SET); HAL_Delay(1);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_RESET); HAL_Delay(1);
}

void LCD_Data(unsigned char data) {
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
    GPIOA->ODR = (GPIOA->ODR & 0x00FF) | (data << 8);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_SET); HAL_Delay(1);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_RESET); HAL_Delay(1);
}

void LCD_String(char *str) {
    while (*str) LCD_Data(*str++);
}

void LCD_SetCursor(unsigned char row, unsigned char col) {
    unsigned char address = (row == 0) ? (0x80 + col) : (0xC0 + col);
    LCD_Command(address);
}

void LCD_Clear(void) {
    LCD_Command(0x01);
    HAL_Delay(2);
}

/* GPIO config */
void MX_GPIO_Init(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitStruct.Pin = GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7 | 0xFF00;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_9 | GPIO_PIN_10;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_14;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2, GPIO_PIN_SET);
}

/* System clock */
void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
    HAL_RCC_OscConfig(&RCC_OscInitStruct);

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK|
                                  RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2);
}
