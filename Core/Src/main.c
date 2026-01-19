/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  *                 (Tetris + Joystick + SSD1306 library + CMSIS-OS)
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ssd1306.h"
#include "ssd1306_fonts.h"
/* USER CODE END Includes */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
// Hardware Settings
#define JOYSTICK_X_CHANNEL    ADC_CHANNEL_0
#define JOYSTICK_Y_CHANNEL    ADC_CHANNEL_1
#define JOY_BUTTON_PORT       GPIOA
#define JOY_BUTTON_PIN        GPIO_PIN_10

// Input Tuning
#define JOY_CENTER            2048
#define JOY_DEADZONE          1000
#define INPUT_REPEAT_MS       200

// Tile size in pixels
#define TILE_SIZE             8

// Display size in pixels
#define DISP_LONG_SIDE        ((SSD1306_WIDTH > SSD1306_HEIGHT) ? SSD1306_WIDTH : SSD1306_HEIGHT)
#define DISP_SHORT_SIDE       ((SSD1306_WIDTH > SSD1306_HEIGHT) ? SSD1306_HEIGHT : SSD1306_WIDTH)

// Game size in pixels
#define GAME_WIDTH_PX         (DISP_SHORT_SIDE)
#define GAME_HEIGHT_PX        (DISP_LONG_SIDE)

// Board dimensions in tiles
#define BOARD_COLS            (GAME_WIDTH_PX  / TILE_SIZE)
#define BOARD_ROWS            (GAME_HEIGHT_PX / TILE_SIZE)

// Derived pixel sizes
#define BOARD_PX_W            (BOARD_COLS * TILE_SIZE)
#define BOARD_PX_H            (BOARD_ROWS * TILE_SIZE)

// Center the board on screen
#define BOARD_X0              ((SSD1306_WIDTH  - BOARD_PX_W) / 2)
#define BOARD_Y0              ((SSD1306_HEIGHT - BOARD_PX_H) / 2)

// Game Settings
#define NUM_PIECES            7
#define NUM_ROTATIONS         4
#define BLOCKS_PER_PIECE      4
#define SPAWN_ROW             0
#define FALL_INTERVAL_MS      1000
#define ROTATE_REPEAT_MS      400

// Queue input codes (uint16_t)
#define INPUT_NONE            0
#define INPUT_MOVE_COL_PLUS   1
#define INPUT_MOVE_COL_MINUS  2
#define INPUT_ROTATE          3
#define INPUT_HARD_DROP       4

// ADC DMA buffer indexing
#define JOY_X_IDX             0
#define JOY_Y_IDX             1

// Progression tuning
#define FALL_MIN_MS           150
#define FALL_SPEEDUP_PER_LINE 20
/* USER CODE END PD */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef struct
{
    int8_t  row;        // Board row (can be negative during spawn)
    int8_t  col;        // Board column
    uint8_t type;       // Index in tetromino array
    uint8_t rotation;   // 0..3
    uint8_t active;     // 1 if falling, 0 if locked/empty
} Piece;

typedef struct {
    uint8_t board_copy[BOARD_ROWS][BOARD_COLS];
    Piece piece_copy;
} GameSnapshot;

typedef enum {
    STATE_TITLE = 0,
    STATE_PLAY,
    STATE_GAMEOVER
} GameState;
/* USER CODE END PTD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;
I2C_HandleTypeDef hi2c1;
UART_HandleTypeDef huart2;

/* Definitions for Input */
osThreadId_t InputHandle;
const osThreadAttr_t Input_attributes = {
	.name = "Input",
	.stack_size = 256 * 4,
	.priority = (osPriority_t) osPriorityAboveNormal,
};

/* Definitions for GameLogic */
osThreadId_t GameLogicHandle;
const osThreadAttr_t GameLogic_attributes = {
	.name = "GameLogic",
	.stack_size = 512 * 4,
	.priority = (osPriority_t) osPriorityNormal,
};

/* Definitions for Render */
osThreadId_t RenderHandle;
const osThreadAttr_t Render_attributes = {
	.name = "Render",
	.stack_size = 512 * 4,
	.priority = (osPriority_t) osPriorityBelowNormal,
};

/* Definitions for InputQueue */
osMessageQueueId_t InputQueueHandle;
const osMessageQueueAttr_t InputQueue_attributes = {
	.name = "InputQueue"
};

/* Definitions for GameStateMutex */
osMutexId_t GameStateMutexHandle;
const osMutexAttr_t GameStateMutex_attributes = {
	.name = "GameStateMutex"
};

/* USER CODE BEGIN PV */
// Game Board (1 = occupied, 0 = empty)
static uint8_t board[BOARD_ROWS][BOARD_COLS];

static Piece current_piece;

// Soft drop level flag (set by InputTask)
static volatile uint8_t g_soft_drop = 0;

// ADC DMA buffer: [0]=X, [1]=Y
static volatile uint16_t joy_adc[2] = {JOY_CENTER, JOY_CENTER};

// Game meta
static GameState g_state = STATE_TITLE;
static uint32_t  g_score = 0;
static uint16_t  g_lines = 0;
static uint32_t  g_final_score = 0;

// Tetromino definitions: [Type][Rotation][Block][x,y]
static const int8_t tetromino[NUM_PIECES][NUM_ROTATIONS][BLOCKS_PER_PIECE][2] =
{
    // I Piece
    {
        { {0,1}, {1,1}, {2,1}, {3,1} }, // Horizontal
        { {2,0}, {2,1}, {2,2}, {2,3} }, // Vertical
        { {0,2}, {1,2}, {2,2}, {3,2} }, // Horizontal (Lower)
        { {1,0}, {1,1}, {1,2}, {1,3} }, // Vertical
    },
    // O Piece (Square)
    {
        { {0,0}, {1,0}, {0,1}, {1,1} },
        { {0,0}, {1,0}, {0,1}, {1,1} },
        { {0,0}, {1,0}, {0,1}, {1,1} },
        { {0,0}, {1,0}, {0,1}, {1,1} },
    },
    // T Piece
    {
        { {1,0}, {0,1}, {1,1}, {2,1} },
        { {1,0}, {1,1}, {2,1}, {1,2} },
        { {0,1}, {1,1}, {2,1}, {1,2} },
        { {1,0}, {0,1}, {1,1}, {1,2} },
    },
    // S Piece
    {
        { {1,0}, {2,0}, {0,1}, {1,1} },
        { {1,0}, {1,1}, {2,1}, {2,2} },
        { {1,1}, {2,1}, {0,2}, {1,2} },
        { {0,0}, {0,1}, {1,1}, {1,2} },
    },
    // Z Piece
    {
        { {0,0}, {1,0}, {1,1}, {2,1} },
        { {2,0}, {1,1}, {2,1}, {1,2} },
        { {0,1}, {1,1}, {1,2}, {2,2} },
        { {1,0}, {0,1}, {1,1}, {0,2} },
    },
    // J Piece
    {
        { {0,0}, {0,1}, {1,1}, {2,1} },
        { {1,0}, {2,0}, {1,1}, {1,2} },
        { {0,1}, {1,1}, {2,1}, {2,2} },
        { {1,0}, {1,1}, {0,2}, {1,2} },
    },
    // L Piece
    {
        { {2,0}, {0,1}, {1,1}, {2,1} },
        { {1,0}, {1,1}, {1,2}, {2,2} },
        { {0,1}, {1,1}, {2,1}, {0,2} },
        { {0,0}, {1,0}, {1,1}, {1,2} },
    },
};

#define DWT_CTRL (*(volatile uint32_t*)0xE0001000)
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_ADC1_Init(void);
static void MX_I2C1_Init(void);
void InputTask(void *argument);
void GameLogicTask(void *argument);
void RenderTask(void *argument);

/* USER CODE BEGIN PFP */
// Time helpers
static uint32_t ms_to_ticks(uint32_t ms);
static void delay_until_ms(uint32_t *last_tick, uint32_t period_ms);

// Game logic
static void Game_Init(void);
static uint8_t CanMove(int8_t drow, int8_t dcol);
static uint8_t CanRotate(int8_t dRot);
static uint8_t ClearFullLines(void);
static void LockPiece(void);
static uint8_t ComputeSpawnCol(uint8_t type);
static void SpawnPiece(void);

// Tile-level wrapper for SSD1306 library
static void SSD1306_DrawTile(uint8_t trow, uint8_t tcol);

// Rendering
static void RenderGameSnapshot(const GameSnapshot *s);
static void RenderTitleScreen(void);
static void RenderGameOverScreen(uint32_t score);

extern void SEGGER_UART_init(U32 baud);
extern void SEGGER_SYSVIEW_Conf(void);
extern void SEGGER_SYSVIEW_Start(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static uint32_t ms_to_ticks(uint32_t ms)
{
  uint32_t freq = osKernelGetTickFreq();
  if (freq == 0) return ms;
  return (ms * freq + 999) / 1000;
}

// CMSIS-OS2 periodic helper (DelayUntil equivalent)
static void delay_until_ms(uint32_t *last_tick, uint32_t period_ms)
{
    uint32_t period_ticks = ms_to_ticks(period_ms);
    if (*last_tick == 0) {
        *last_tick = osKernelGetTickCount();
    }
    *last_tick += period_ticks;
    osDelayUntil(*last_tick);
}

static void Game_Init(void)
{
    memset(board, 0, sizeof(board));
    current_piece.active = 0;

    g_score = 0;
    g_lines = 0;
    g_final_score = 0;
}

static uint8_t CanMove(int8_t drow, int8_t dcol)
{
    if (!current_piece.active) return 0;
    uint8_t t = current_piece.type;
    uint8_t r = current_piece.rotation & 3;

    for (int i = 0; i < BLOCKS_PER_PIECE; i++)
    {
        int8_t col = current_piece.col + tetromino[t][r][i][0] + dcol;
        int8_t row = current_piece.row + tetromino[t][r][i][1] + drow;

        if (col < 0 || col >= BOARD_COLS) return 0;
        if (row >= BOARD_ROWS) return 0;

        if (row >= 0 && board[row][col] != 0) return 0;
    }
    return 1;
}

static uint8_t CanRotate(int8_t dRot)
{
    if (!current_piece.active) return 0;
    uint8_t t = current_piece.type;
    uint8_t newR = (current_piece.rotation + dRot) & 3;

    for (int i = 0; i < BLOCKS_PER_PIECE; i++)
    {
        int8_t col = current_piece.col + tetromino[t][newR][i][0];
        int8_t row = current_piece.row + tetromino[t][newR][i][1];

        if (col < 0 || col >= BOARD_COLS) return 0;
        if (row >= BOARD_ROWS) return 0;
        if (row >= 0 && board[row][col] != 0) return 0;
    }
    return 1;
}

static uint8_t ClearFullLines(void)
{
    uint8_t cleared = 0;

    for (int row = BOARD_ROWS - 1; row >= 0; row--)
    {
        uint8_t full = 1;
        for (int col = 0; col < BOARD_COLS; col++) {
            if (board[row][col] == 0) { full = 0; break; }
        }

        if (full) {
            cleared++;
            for (int r = row; r > 0; r--) {
                memcpy(board[r], board[r - 1], sizeof(board[r]));
            }
            memset(board[0], 0, sizeof(board[0]));
            row++;
        }
    }

    return cleared;
}

static void LockPiece(void)
{
    if (!current_piece.active) return;

    uint8_t t = current_piece.type;
    uint8_t r = current_piece.rotation & 3;

    for (int i = 0; i < BLOCKS_PER_PIECE; i++)
    {
        int8_t col = current_piece.col + tetromino[t][r][i][0];
        int8_t row = current_piece.row + tetromino[t][r][i][1];

        if (row >= 0 && row < BOARD_ROWS && col >= 0 && col < BOARD_COLS) {
            board[row][col] = 1;
        }
    }

    current_piece.active = 0;

    uint8_t cleared = ClearFullLines();
    if (cleared) {
        g_lines += cleared;
        g_score += (uint32_t)cleared * 100u; // simple, explainable scoring
        HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin); // tiny feedback
    }
}

static uint8_t ComputeSpawnCol(uint8_t type)
{
    const uint8_t r = 0;
    int8_t min_dx = 127, max_dx = -127;

    for (int i = 0; i < BLOCKS_PER_PIECE; ++i) {
        int8_t dx = tetromino[type][r][i][0];
        if (dx < min_dx) min_dx = dx;
        if (dx > max_dx) max_dx = dx;
    }

    uint8_t width = (uint8_t)(max_dx - min_dx + 1);
    int8_t col = (BOARD_COLS - width) / 2 - min_dx;

    if ((BOARD_COLS % 2 == 0) && (width % 2 == 1)) col += 1;

    if (col < 0) col = 0;
    if (col > (BOARD_COLS - width)) col = BOARD_COLS - width;

    return (uint8_t)col;
}

static void SpawnPiece(void)
{
    current_piece.type = rand() % NUM_PIECES;
    current_piece.rotation = 0;
    current_piece.row = SPAWN_ROW;
    current_piece.col = ComputeSpawnCol(current_piece.type);
    current_piece.active = 1;

    // "Ceiling reached" => spawn collision
    if (!CanMove(0, 0))
    {
        g_final_score = g_score;

        // Clear board as per spec
        memset(board, 0, sizeof(board));
        current_piece.active = 0;

        g_state = STATE_GAMEOVER;
    }
}

static void SSD1306_DrawTile(uint8_t trow, uint8_t tcol)
{
    uint8_t gx0 = tcol * TILE_SIZE;   // game-space x
    uint8_t gy0 = trow * TILE_SIZE;   // game-space y

    for (uint8_t dy = 0; dy < TILE_SIZE; dy++) {
        for (uint8_t dx = 0; dx < TILE_SIZE; dx++) {

            uint8_t gx = gx0 + dx;
            uint8_t gy = gy0 + dy;

#if (SSD1306_WIDTH >= SSD1306_HEIGHT)
            uint8_t x = (uint8_t)(SSD1306_WIDTH - 1 - gy);
            uint8_t y = gx;
            ssd1306_DrawPixel(x, y, White);
#else
            ssd1306_DrawPixel(gx, gy, White);
#endif
        }
    }
}

static void RenderGameSnapshot(const GameSnapshot *s)
{
    ssd1306_Fill(Black);

    for (uint8_t row = 0; row < BOARD_ROWS; row++) {
        for (uint8_t col = 0; col < BOARD_COLS; col++) {
            if (s->board_copy[row][col]) SSD1306_DrawTile(row, col);
        }
    }

    if (s->piece_copy.active) {
        uint8_t t = s->piece_copy.type;
        uint8_t r = s->piece_copy.rotation & 3;

        for (int i = 0; i < BLOCKS_PER_PIECE; i++) {
            int8_t col = s->piece_copy.col + tetromino[t][r][i][0];
            int8_t row = s->piece_copy.row + tetromino[t][r][i][1];

            if (row >= 0 && row < BOARD_ROWS && col >= 0 && col < BOARD_COLS) {
                SSD1306_DrawTile((uint8_t)row, (uint8_t)col);
            }
        }
    }

    ssd1306_UpdateScreen();
}

static void RenderTitleScreen(void)
{
    ssd1306_Fill(Black);

#ifdef SSD1306_INCLUDE_FONT_11x18
    ssd1306_SetCursor(20, 8);
    ssd1306_WriteString("TETRIS", Font_11x18, White);
#else
    ssd1306_SetCursor(0, 0);
    ssd1306_WriteString("TETRIS", Font_6x8, White);
#endif

#ifdef SSD1306_INCLUDE_FONT_6x8
    ssd1306_SetCursor(8, 38);
    ssd1306_WriteString("Press joystick", Font_6x8, White);
    ssd1306_SetCursor(8, 48);
    ssd1306_WriteString("button to start", Font_6x8, White);
#endif

    ssd1306_UpdateScreen();
}

static void RenderGameOverScreen(uint32_t score)
{
    char buf[24];

    ssd1306_Fill(Black);

#ifdef SSD1306_INCLUDE_FONT_7x10
    ssd1306_SetCursor(10, 8);
    ssd1306_WriteString("GAME OVER", Font_7x10, White);
#else
    ssd1306_SetCursor(0, 0);
    ssd1306_WriteString("GAME OVER", Font_6x8, White);
#endif

#ifdef SSD1306_INCLUDE_FONT_6x8
    snprintf(buf, sizeof(buf), "Score: %lu", score);
    ssd1306_SetCursor(10, 30);
    ssd1306_WriteString(buf, Font_6x8, White);

    ssd1306_SetCursor(10, 48);
    ssd1306_WriteString("Press button", Font_6x8, White);
#endif

    ssd1306_UpdateScreen();
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
	HAL_Init();
	SystemClock_Config();

	MX_GPIO_Init();
	MX_DMA_Init();
	MX_USART2_UART_Init();
	MX_ADC1_Init();
	MX_I2C1_Init();

	/* USER CODE BEGIN 2 */
	SEGGER_UART_init(500000); // Stream mode: Enable, Capture mode: Disable

	DWT_CTRL |= (1 << 0);
	NVIC_SetPriorityGrouping(3);

	SEGGER_SYSVIEW_Conf();
	// SEGGER_SYSVIEW_Start(); // Capture mode: Enable, Stream mode: Disable

	HAL_StatusTypeDef st = HAL_ADC_Start_DMA(&hadc1, (uint32_t*)joy_adc, 2);
	if (st != HAL_OK)
	{
	  Error_Handler();
	}
	/* USER CODE END 2 */

	/* Initialise scheduler */
	osKernelInitialize();

	/* Create the mutex(es) */
	GameStateMutexHandle = osMutexNew(&GameStateMutex_attributes);

	/* Create the queue(s) */
	InputQueueHandle = osMessageQueueNew (8, sizeof(uint16_t), &InputQueue_attributes);

	/* Create the thread(s) */
	InputHandle     = osThreadNew(InputTask, NULL, &Input_attributes);
	GameLogicHandle = osThreadNew(GameLogicTask, NULL, &GameLogic_attributes);
	RenderHandle    = osThreadNew(RenderTask, NULL, &Render_attributes);

	/* Start scheduler */
	osKernelStart();

	while (1) { }
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
	RCC_OscInitTypeDef RCC_OscInitStruct = {0};
	RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

	__HAL_RCC_PWR_CLK_ENABLE();
	__HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
	RCC_OscInitStruct.HSIState = RCC_HSI_ON;
	RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
	RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
	RCC_OscInitStruct.PLL.PLLM = 16;
	RCC_OscInitStruct.PLL.PLLN = 336;
	RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
	RCC_OscInitStruct.PLL.PLLQ = 7;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
	{
		Error_Handler();
	}

	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
							  |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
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
	ADC_ChannelConfTypeDef sConfig = {0};

	hadc1.Instance = ADC1;
	hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
	hadc1.Init.Resolution = ADC_RESOLUTION_12B;
	hadc1.Init.ScanConvMode = ENABLE;
	hadc1.Init.ContinuousConvMode = ENABLE;
	hadc1.Init.DiscontinuousConvMode = DISABLE;
	hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
	hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
	hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
	hadc1.Init.NbrOfConversion = 2;                  // X + Y
	hadc1.Init.DMAContinuousRequests = ENABLE;
	hadc1.Init.EOCSelection = ADC_EOC_SEQ_CONV;

	if (HAL_ADC_Init(&hadc1) != HAL_OK)
	{
		Error_Handler();
	}

	// Longer sampling time for joystick stability
	sConfig.SamplingTime = ADC_SAMPLETIME_15CYCLES;

	// Rank 1: X
	sConfig.Channel = JOYSTICK_X_CHANNEL;
	sConfig.Rank = 1;
	if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
	{
		Error_Handler();
	}

	// Rank 2: Y
	sConfig.Channel = JOYSTICK_Y_CHANNEL;
	sConfig.Rank = 2;
	if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
	{
		Error_Handler();
	}
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{
	hi2c1.Instance = I2C1;
	hi2c1.Init.ClockSpeed = 400000;
	hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
	hi2c1.Init.OwnAddress1 = 0;
	hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
	hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
	hi2c1.Init.OwnAddress2 = 0;
	hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
	hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
	if (HAL_I2C_Init(&hi2c1) != HAL_OK)
	{
		Error_Handler();
	}
}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{
	huart2.Instance = USART2;
	huart2.Init.BaudRate = 115200;
	huart2.Init.WordLength = UART_WORDLENGTH_8B;
	huart2.Init.StopBits = UART_STOPBITS_1;
	huart2.Init.Parity = UART_PARITY_NONE;
	huart2.Init.Mode = UART_MODE_TX_RX;
	huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	huart2.Init.OverSampling = UART_OVERSAMPLING_16;
	if (HAL_UART_Init(&huart2) != HAL_OK)
	{
		Error_Handler();
	}
}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{
	__HAL_RCC_DMA2_CLK_ENABLE();
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};

	__HAL_RCC_GPIOC_CLK_ENABLE();
	__HAL_RCC_GPIOH_CLK_ENABLE();
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();

	HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

	// User button
	GPIO_InitStruct.Pin = B1_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

	// LED
	GPIO_InitStruct.Pin = LD2_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

	// PA10 baseline config
	GPIO_InitStruct.Pin = GPIO_PIN_10;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	// Joystick Button (override)
	GPIO_InitStruct.Pin = JOY_BUTTON_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	HAL_GPIO_Init(JOY_BUTTON_PORT, &GPIO_InitStruct);
}

/* USER CODE BEGIN Header_InputTask */
/**
  * @brief  Function implementing the Input thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_InputTask */
void InputTask(void *argument)
{
	uint32_t last_move_tick = osKernelGetTickCount();
	uint32_t last_rotate_tick = osKernelGetTickCount();
	uint8_t last_button_state = GPIO_PIN_SET;

	for(;;)
	{
		// ---- DMA-backed reads ----
		uint16_t raw_x = joy_adc[JOY_X_IDX];
		uint16_t raw_y = joy_adc[JOY_Y_IDX];

		int16_t dx = (int16_t)raw_x - JOY_CENTER;
		int16_t dy = (int16_t)raw_y - JOY_CENTER;

		uint8_t button_state = HAL_GPIO_ReadPin(JOY_BUTTON_PORT, JOY_BUTTON_PIN);

		// Hard Drop edge detect (also Start/Restart outside PLAY)
		if ((button_state == GPIO_PIN_RESET) && (last_button_state == GPIO_PIN_SET))
		{
			uint16_t msg = INPUT_HARD_DROP;
			(void)osMessageQueuePut(InputQueueHandle, &msg, 0, 0);
		}
		last_button_state = button_state;

		// Soft drop level flag
		g_soft_drop = (dy > JOY_DEADZONE) ? 1u : 0u;

		uint32_t now = osKernelGetTickCount();

		if ((now - last_move_tick) >= ms_to_ticks(INPUT_REPEAT_MS))
		{
			uint16_t msg = INPUT_NONE;

			// Left/right swap fix
			if (dx > JOY_DEADZONE)
			{
				msg = INPUT_MOVE_COL_MINUS;
			}
			else if (dx < -JOY_DEADZONE)
			{
				msg = INPUT_MOVE_COL_PLUS;
			}

			if (msg != INPUT_NONE)
			{
				if (osMessageQueuePut(InputQueueHandle, &msg, 0, 0) == osOK)
				{
					last_move_tick = now;
				}
			}
		}

		if (dy < -JOY_DEADZONE)
		{
			if ((now - last_rotate_tick) >= ms_to_ticks(ROTATE_REPEAT_MS))
			{
				uint16_t msg = INPUT_ROTATE;
				if (osMessageQueuePut(InputQueueHandle, &msg, 0, 0) == osOK)
				{
					last_rotate_tick = now;
				}
			}
		}

		osDelay(ms_to_ticks(20));
	}
}

/* USER CODE BEGIN Header_GameLogicTask */
/**
* @brief Function implementing the GameLogic thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_GameLogicTask */
void GameLogicTask(void *argument)
{
	// Initialise into TITLE state
	osMutexAcquire(GameStateMutexHandle, osWaitForever);
	Game_Init();
	g_state = STATE_TITLE;
	osMutexRelease(GameStateMutexHandle);

	uint32_t last_fall_tick = osKernelGetTickCount();
	uint32_t last_logic = 0;

	for(;;)
	{
		// 10ms logic pacing
		delay_until_ms(&last_logic, 10);

		osMutexAcquire(GameStateMutexHandle, osWaitForever);

		// Drain queued input
		uint16_t msg;
		uint8_t got_button = 0;

		while (osMessageQueueGet(InputQueueHandle, &msg, NULL, 0) == osOK)
		{
			if (msg == INPUT_HARD_DROP) {
				got_button = 1;
			}

			if (g_state == STATE_PLAY)
			{
				switch (msg)
				{
					case INPUT_MOVE_COL_PLUS:
						if (CanMove(0, +1)) current_piece.col++;
						break;

					case INPUT_MOVE_COL_MINUS:
						if (CanMove(0, -1)) current_piece.col--;
						break;

					case INPUT_ROTATE:
						if (CanRotate(+1)) current_piece.rotation = (current_piece.rotation + 1) & 3;
						break;

					case INPUT_HARD_DROP:
						while (CanMove(1, 0)) current_piece.row++;
						LockPiece();
						last_fall_tick = osKernelGetTickCount();
						break;

					default:
						break;
				}
			}
		}

		// State transitions by button
		if (g_state == STATE_TITLE)
		{
		    if (got_button) {

		        // Seed randomness based on human timing (+ optional ADC noise)
		        uint32_t seed = osKernelGetTickCount();
		        seed ^= ((uint32_t)joy_adc[JOY_X_IDX] << 16);
		        seed ^=  (uint32_t)joy_adc[JOY_Y_IDX];
		        srand(seed);

		        Game_Init();
		        g_state = STATE_PLAY;
		        last_fall_tick = osKernelGetTickCount();
		    }
		    osMutexRelease(GameStateMutexHandle);
		    continue;
		}

		if (g_state == STATE_GAMEOVER)
		{
			if (got_button) {
				g_state = STATE_TITLE;
			}
			osMutexRelease(GameStateMutexHandle);
			continue;
		}

		// --- PLAY state ---
		if (!current_piece.active)
		{
			SpawnPiece();

			// Spawn could switch to GAMEOVER
			if (g_state != STATE_PLAY) {
				osMutexRelease(GameStateMutexHandle);
				continue;
			}
		}

		// Progression: speed up based on lines cleared
		uint32_t base = FALL_INTERVAL_MS;
		uint32_t speedup = (uint32_t)g_lines * FALL_SPEEDUP_PER_LINE;
		uint32_t fall_interval = (base > speedup) ? (base - speedup) : FALL_MIN_MS;
		if (fall_interval < FALL_MIN_MS) fall_interval = FALL_MIN_MS;

		// Soft drop
		if (g_soft_drop) fall_interval /= 10u;

		uint32_t now = osKernelGetTickCount();
		if ((now - last_fall_tick) >= ms_to_ticks(fall_interval))
		{
			last_fall_tick = now;

			if (CanMove(1, 0)) current_piece.row++;
			else LockPiece();
		}

		osMutexRelease(GameStateMutexHandle);
	}
}

/* USER CODE BEGIN Header_RenderTask */
/**
* @brief Function implementing the Render thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_RenderTask */
void RenderTask(void *argument)
{
    ssd1306_Init();
    ssd1306_Fill(Black);
    ssd1306_UpdateScreen();

    uint32_t last_frame = 0;

    GameSnapshot snap;
    GameState state_local;
    uint32_t final_score_local;

    for (;;)
    {
        delay_until_ms(&last_frame, 33); // ~30 FPS

        // Snapshot under short lock
        osMutexAcquire(GameStateMutexHandle, osWaitForever);

        state_local = g_state;
        final_score_local = g_final_score;

        if (state_local == STATE_PLAY) {
            memcpy(snap.board_copy, board, sizeof(board));
            snap.piece_copy = current_piece;
        }

        osMutexRelease(GameStateMutexHandle);

        // Render based on state (no state mutex held)
        if (state_local == STATE_TITLE) {
            RenderTitleScreen();
        }
        else if (state_local == STATE_GAMEOVER) {
            RenderGameOverScreen(final_score_local);
        }
        else {
            RenderGameSnapshot(&snap);
        }
    }
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
	__disable_irq();
	while (1) { }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
}
#endif /* USE_FULL_ASSERT */
