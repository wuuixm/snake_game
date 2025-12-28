/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * File Name          : freertos.c
 * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdbool.h>
#include "usart.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include "event_groups.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
#define MAX_SNAKE_LEN 100 // 蛇的最大长度
#define GRID_SIZE 4       // 网格大小（像素）

// UI状态结构体
typedef struct
{
  uint8_t menu_cursor;      // 菜单光标位置
  bool local_is_paused;     // 本地游戏是否暂停
  bool online_is_ready;     // 在线模式是否准备就绪
  uint8_t last_key_pressed; // 最后按下的按键
} UI_State_t;

// 按键代码枚举
typedef enum
{
  KEY_NONE = 0, // 无按键
  KEY_UP,       // 上键
  KEY_DOWN,     // 下键
  KEY_LEFT,     // 左键
  KEY_RIGHT,    // 右键
  KEY_ENTER     // 确认键
} KeyCode_t;

// 坐标点结构体
typedef struct
{
  uint8_t x; // X坐标（网格单位）
  uint8_t y; // Y坐标（网格单位）
} Point_t;

// 贪吃蛇游戏状态结构体
typedef struct
{
  Point_t body[MAX_SNAKE_LEN]; // 蛇身体各节点坐标
  uint8_t length;              // 当前蛇的长度
  int8_t dx;                   // X方向移动增量（-1/0/1）
  int8_t dy;                   // Y方向移动增量（-1/0/1）
  Point_t food;                // 食物坐标
  bool is_game_over;           // 游戏是否结束
} SnakeGame_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define SNAKE_SPEED 500 // 蛇移动速度（毫秒）

// 系统状态位定义
#define BIT_MENU (1UL << 0)   // 菜单状态位
#define BIT_LOCAL (1UL << 1)  // 本地游戏状态位
#define BIT_ONLINE (1UL << 2) // 在线模式状态位

// UART数据包类型定义
#define PACKET_TYPE_DIRECTION 0x01 // 方向数据包
#define DIR_UP 0x01                // 向上
#define DIR_DOWN 0x02              // 向下
#define DIR_LEFT 0x03              // 向左
#define DIR_RIGHT 0x04             // 向右

#define PACKET_TYPE_CONTROL 0x02 // 控制数据包
#define CTRL_READY 0x01          // 准备就绪
#define CTRL_QUIT 0x02           // 退出

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
UI_State_t g_ui_data = {0};
SnakeGame_t g_snake = {0};

/* USER CODE END Variables */
/* Definitions for InputTask */
osThreadId_t InputTaskHandle;
const osThreadAttr_t InputTask_attributes = {
    .name = "InputTask",
    .stack_size = 512 * 4,
    .priority = (osPriority_t)osPriorityHigh,
};
/* Definitions for GameLogicTask */
osThreadId_t GameLogicTaskHandle;
const osThreadAttr_t GameLogicTask_attributes = {
    .name = "GameLogicTask",
    .stack_size = 1024 * 4,
    .priority = (osPriority_t)osPriorityNormal,
};
/* Definitions for DisplayTask */
osThreadId_t DisplayTaskHandle;
const osThreadAttr_t DisplayTask_attributes = {
    .name = "DisplayTask",
    .stack_size = 1024 * 4,
    .priority = (osPriority_t)osPriorityLow,
};
/* Definitions for KeyQueueHandle */
osMessageQueueId_t KeyQueueHandleHandle;
const osMessageQueueAttr_t KeyQueueHandle_attributes = {
    .name = "KeyQueueHandle"};
/* Definitions for OledMutex */
osMutexId_t OledMutexHandle;
const osMutexAttr_t OledMutex_attributes = {
    .name = "OledMutex"};
/* Definitions for SystemStateGroup */
osEventFlagsId_t SystemStateGroupHandle;
const osEventFlagsAttr_t SystemStateGroup_attributes = {
    .name = "SystemStateGroup"};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
uint8_t scan_keys(void);
bool is_key_still_pressed(uint8_t key_code);
void wait_key_release(uint8_t key_code);

void draw_menu_content(uint8_t cursor);
void draw_snake_game(void);
void draw_online_ui(bool is_ready);

void init_snake_game(void);
void update_snake_logic(void);

void send_packet(uint8_t type, uint8_t data);
/* USER CODE END FunctionPrototypes */

void StartInputTask(void *argument);
void StartGameLogicTask(void *argument);
void StartDisplayTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
 * @brief  FreeRTOS initialization
 * @param  None
 * @retval None
 */
void MX_FREERTOS_Init(void)
{
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */
  /* Create the mutex(es) */
  /* creation of OledMutex */
  OledMutexHandle = osMutexNew(&OledMutex_attributes);

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of KeyQueueHandle */
  KeyQueueHandleHandle = osMessageQueueNew(10, sizeof(uint8_t), &KeyQueueHandle_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of InputTask */
  InputTaskHandle = osThreadNew(StartInputTask, NULL, &InputTask_attributes);

  /* creation of GameLogicTask */
  GameLogicTaskHandle = osThreadNew(StartGameLogicTask, NULL, &GameLogicTask_attributes);

  /* creation of DisplayTask */
  DisplayTaskHandle = osThreadNew(StartDisplayTask, NULL, &DisplayTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* creation of SystemStateGroup */
  SystemStateGroupHandle = osEventFlagsNew(&SystemStateGroup_attributes);

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */
}

/* USER CODE BEGIN Header_StartInputTask */
/**
 * @brief  输入任务：扫描按键并发送到消息队列
 * @param  argument: 未使用
 * @retval None
 */
/* USER CODE END Header_StartInputTask */
void StartInputTask(void *argument)
{
  /* USER CODE BEGIN StartInputTask */
  uint8_t key_code = KEY_NONE;
  /* Infinite loop */
  for (;;)
  {
    // 扫描按键
    key_code = scan_keys();

    if (key_code != KEY_NONE)
    {
      osDelay(10); // 消抖延时

      // 二次确认按键
      if (is_key_still_pressed(key_code))
      {
        // 将按键放入消息队列
        osMessageQueuePut(KeyQueueHandleHandle, &key_code, 0, 0);

        // 等待按键释放，避免重复触发
        wait_key_release(key_code);
      }
    }

    osDelay(10); // 任务延时
  }
  /* USER CODE END StartInputTask */
}

/* USER CODE BEGIN Header_StartGameLogicTask */
/**
 * @brief  游戏逻辑任务：处理按键输入和游戏状态更新
 * @param  argument: 未使用
 * @retval None
 */
/* USER CODE END Header_StartGameLogicTask */
void StartGameLogicTask(void *argument)
{
  /* USER CODE BEGIN StartGameLogicTask */
  uint8_t key;
  static bool local_initialized = false; // 本地游戏是否已初始化

  // 初始状态设为菜单
  xEventGroupSetBits(SystemStateGroupHandle, BIT_MENU);
  /* Infinite loop */
  for (;;)
  {
    osStatus_t status = osMessageQueueGet(KeyQueueHandleHandle, &key, NULL, SNAKE_SPEED);

    EventBits_t uxBits = xEventGroupGetBits(SystemStateGroupHandle);

    if (uxBits & BIT_LOCAL)
    {
      if (!local_initialized)
      {
        init_snake_game();
        local_initialized = true;
      }

      if (status == osOK)
      {
        if (key == KEY_UP && g_snake.dy == 0)
        {
          g_snake.dx = 0;
          g_snake.dy = -1;
        }
        else if (key == KEY_DOWN && g_snake.dy == 0)
        {
          g_snake.dx = 0;
          g_snake.dy = 1;
        }
        else if (key == KEY_LEFT && g_snake.dx == 0)
        {
          g_snake.dx = -1;
          g_snake.dy = 0;
        }
        else if (key == KEY_RIGHT && g_snake.dx == 0)
        {
          g_snake.dx = 1;
          g_snake.dy = 0;
        }
        else if (key == KEY_ENTER)
        {
          local_initialized = false;
          xEventGroupClearBits(SystemStateGroupHandle, BIT_LOCAL);
          xEventGroupSetBits(SystemStateGroupHandle, BIT_MENU);
          continue;
        }
      }

      if (!g_snake.is_game_over)
      {
        update_snake_logic();
      }
      else
      {
        if (status == osOK && key == KEY_ENTER)
        {
          init_snake_game();
        }
      }
    }
    else if (status == osOK)
    {
      if (uxBits & BIT_MENU)
      {
        if (key == KEY_UP || key == KEY_DOWN)
          g_ui_data.menu_cursor = !g_ui_data.menu_cursor;
        else if (key == KEY_ENTER)
        {
          xEventGroupClearBits(SystemStateGroupHandle, BIT_MENU);
          if (g_ui_data.menu_cursor == 0)
            xEventGroupSetBits(SystemStateGroupHandle, BIT_LOCAL);
          else
            xEventGroupSetBits(SystemStateGroupHandle, BIT_ONLINE);
        }
      }
      else if (uxBits & BIT_ONLINE)
      {
        if (key == KEY_ENTER)
        {
          if (!g_ui_data.online_is_ready)
          {
            g_ui_data.online_is_ready = true;
            send_packet(PACKET_TYPE_CONTROL, CTRL_READY);
          }
          else
          {
            g_ui_data.online_is_ready = false;
            send_packet(PACKET_TYPE_CONTROL, CTRL_QUIT);
            xEventGroupClearBits(SystemStateGroupHandle, BIT_ONLINE);
            xEventGroupSetBits(SystemStateGroupHandle, BIT_MENU);
          }
        }
        else if (g_ui_data.online_is_ready)
        {
          switch (key)
          {
          case KEY_UP:
            send_packet(PACKET_TYPE_DIRECTION, DIR_UP);
            break;
          case KEY_DOWN:
            send_packet(PACKET_TYPE_DIRECTION, DIR_DOWN);
            break;
          case KEY_LEFT:
            send_packet(PACKET_TYPE_DIRECTION, DIR_LEFT);
            break;
          case KEY_RIGHT:
            send_packet(PACKET_TYPE_DIRECTION, DIR_RIGHT);
            break;
          default:
            break;
          }
        }
      }
    }
  }
  /* USER CODE END StartGameLogicTask */
}

/* USER CODE BEGIN Header_StartDisplayTask */
/**
 * @brief 显示任务：根据系统状态更新OLED屏幕
 * @param argument: 未使用
 * @retval None
 */
/* USER CODE END Header_StartDisplayTask */
void StartDisplayTask(void *argument)
{
  /* USER CODE BEGIN StartDisplayTask */
  /* Infinite loop */
  for (;;)
  {
    // 等待系统状态位
    EventBits_t uxBits = xEventGroupWaitBits(
        SystemStateGroupHandle,
        BIT_MENU | BIT_LOCAL | BIT_ONLINE,
        pdFALSE,
        pdFALSE,
        osWaitForever);

    if (osMutexAcquire(OledMutexHandle, osWaitForever) == osOK)
    {
      ssd1306_Fill(Black);

      if (uxBits & BIT_MENU)
      {
        draw_menu_content(g_ui_data.menu_cursor);
      }
      else if (uxBits & BIT_LOCAL)
      {
        draw_snake_game();
      }
      else if (uxBits & BIT_ONLINE)
      {
        draw_online_ui(g_ui_data.online_is_ready);
      }

      ssd1306_UpdateScreen();
      osMutexRelease(OledMutexHandle);
    }

    osDelay(30);
  }
  /* USER CODE END StartDisplayTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/**
 * @brief 扫描所有按键状态
 * @return 按下的按键代码，无按键则返回KEY_NONE
 */
uint8_t scan_keys()
{
  if (HAL_GPIO_ReadPin(BTN_UP_GPIO_Port, BTN_UP_Pin) == GPIO_PIN_RESET)
  {
    return KEY_UP;
  }
  else if (HAL_GPIO_ReadPin(BTN_DOWN_GPIO_Port, BTN_DOWN_Pin) == GPIO_PIN_RESET)
  {
    return KEY_DOWN;
  }
  else if (HAL_GPIO_ReadPin(BTN_LEFT_GPIO_Port, BTN_LEFT_Pin) == GPIO_PIN_RESET)
  {
    return KEY_LEFT;
  }
  else if (HAL_GPIO_ReadPin(BTN_RIGHT_GPIO_Port, BTN_RIGHT_Pin) == GPIO_PIN_RESET)
  {
    return KEY_RIGHT;
  }
  else if (HAL_GPIO_ReadPin(BTN_ENTER_GPIO_Port, BTN_ENTER_Pin) == GPIO_PIN_RESET)
  {
    return KEY_ENTER;
  }
  return KEY_NONE;
}

/**
 * @brief 检查指定按键是否仍然被按下
 * @param key_code 按键代码
 * @return true-按键仍按下，false-按键已释放
 */
bool is_key_still_pressed(uint8_t key_code)
{
  switch (key_code)
  {
  case KEY_UP:
    return (HAL_GPIO_ReadPin(BTN_UP_GPIO_Port, BTN_UP_Pin) == GPIO_PIN_RESET);
  case KEY_DOWN:
    return (HAL_GPIO_ReadPin(BTN_DOWN_GPIO_Port, BTN_DOWN_Pin) == GPIO_PIN_RESET);
  case KEY_LEFT:
    return (HAL_GPIO_ReadPin(BTN_LEFT_GPIO_Port, BTN_LEFT_Pin) == GPIO_PIN_RESET);
  case KEY_RIGHT:
    return (HAL_GPIO_ReadPin(BTN_RIGHT_GPIO_Port, BTN_RIGHT_Pin) == GPIO_PIN_RESET);
  case KEY_ENTER:
    return (HAL_GPIO_ReadPin(BTN_ENTER_GPIO_Port, BTN_ENTER_Pin) == GPIO_PIN_RESET);
  default:
    return false;
  }
}

/**
 * @brief 阻塞等待指定按键释放
 * @param key_code 按键代码
 */
void wait_key_release(uint8_t key_code)
{
  GPIO_TypeDef *port = NULL;
  uint16_t pin = 0;

  switch (key_code)
  {
  case KEY_UP:
    port = BTN_UP_GPIO_Port;
    pin = BTN_UP_Pin;
    break;
  case KEY_DOWN:
    port = BTN_DOWN_GPIO_Port;
    pin = BTN_DOWN_Pin;
    break;
  case KEY_LEFT:
    port = BTN_LEFT_GPIO_Port;
    pin = BTN_LEFT_Pin;
    break;
  case KEY_RIGHT:
    port = BTN_RIGHT_GPIO_Port;
    pin = BTN_RIGHT_Pin;
    break;
  case KEY_ENTER:
    port = BTN_ENTER_GPIO_Port;
    pin = BTN_ENTER_Pin;
    break;
  default:
    return;
  }

  if (port != NULL)
  {
    while (HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_RESET)
    {
      osDelay(10);
    }
  }
}

/**
 * @brief 绘制主菜单界面
 * @param cursor 当前光标位置（0-本地游戏，1-在线模式）
 */
void draw_menu_content(uint8_t cursor)
{
  ssd1306_SetCursor(20, 5);
  ssd1306_WriteString("SNAKE GAME", Font_7x10, White);

  ssd1306_SetCursor(30, 30);
  ssd1306_WriteString(cursor == 0 ? "> LOCAL" : "  LOCAL", Font_7x10, White);

  ssd1306_SetCursor(30, 45);
  ssd1306_WriteString(cursor == 1 ? "> ONLINE" : "  ONLINE", Font_7x10, White);
}

/**
 * @brief 绘制在线模式界面
 * @param is_ready 是否已准备就绪
 */
void draw_online_ui(bool is_ready)
{
  ssd1306_SetCursor(10, 10);
  ssd1306_WriteString("ONLINE MODE", Font_7x10, White);

  ssd1306_SetCursor(10, 35);
  if (!is_ready)
  {
    ssd1306_WriteString("Status: Idle", Font_7x10, White);
    ssd1306_SetCursor(10, 50);
    ssd1306_WriteString("Press ENTER to Ready", Font_6x8, White);
  }
  else
  {
    ssd1306_WriteString("Status: PLAYING", Font_7x10, White);
    ssd1306_SetCursor(10, 50);
    ssd1306_WriteString("ENTER to Exit", Font_6x8, White);
  }
}

/**
 * @brief 绘制贪吃蛇游戏画面
 */
void draw_snake_game()
{
  for (int i = 0; i < g_snake.length; i++)
  {
    ssd1306_DrawRectangle(g_snake.body[i].x * GRID_SIZE, g_snake.body[i].y * GRID_SIZE,
                          (g_snake.body[i].x + 1) * GRID_SIZE - 1, (g_snake.body[i].y + 1) * GRID_SIZE - 1, White);
  }

  ssd1306_FillRectangle(g_snake.food.x * GRID_SIZE + 1, g_snake.food.y * GRID_SIZE + 1,
                        (g_snake.food.x + 1) * GRID_SIZE - 2, (g_snake.food.y + 1) * GRID_SIZE - 2, White);

  if (g_snake.is_game_over)
  {
    ssd1306_SetCursor(30, 25);
    ssd1306_WriteString("GAME OVER", Font_7x10, White);
  }
}

/**
 * @brief 通过UART发送数据包
 * @param type 数据包类型
 * @param data 数据内容
 */
void send_packet(uint8_t type, uint8_t data)
{
  static uint8_t tx_buf[3];

  tx_buf[0] = 0xFF;
  tx_buf[1] = type;
  tx_buf[2] = data;

  if (HAL_UART_GetState(&huart1) == HAL_UART_STATE_READY)
  {
    HAL_UART_Transmit_DMA(&huart1, tx_buf, 3);
  }
}

/**
 * @brief 初始化贪吃蛇游戏状态
 */
void init_snake_game()
{
  g_snake.length = 3;
  g_snake.body[0] = (Point_t){10, 8};
  g_snake.body[1] = (Point_t){9, 8};
  g_snake.body[2] = (Point_t){8, 8};
  g_snake.dx = 1;
  g_snake.dy = 0;
  g_snake.food = (Point_t){20, 8};
  g_snake.is_game_over = false;
}

/**
 * @brief 更新贪吃蛇游戏逻辑
 * @note 处理蛇的移动、碰撞检测、吃食物等逻辑
 */
void update_snake_logic()
{
  if (g_snake.is_game_over)
    return;

  // 计算蛇头的下一个位置
  Point_t next_head = {
      g_snake.body[0].x + g_snake.dx,
      g_snake.body[0].y + g_snake.dy};

  // 边界碰撞检测
  if (next_head.x >= 32 || next_head.y >= 16)
  {
    g_snake.is_game_over = true;
    return;
  }

  // 检测是否撞到自己
  for (int i = 0; i < g_snake.length; i++)
  {
    if (next_head.x == g_snake.body[i].x && next_head.y == g_snake.body[i].y)
    {
      g_snake.is_game_over = true;
      return;
    }
  }

  // 检测是否吃到食物
  if (next_head.x == g_snake.food.x && next_head.y == g_snake.food.y)
  {
    // 增长蛇身
    if (g_snake.length < MAX_SNAKE_LEN)
    {
      for (int i = g_snake.length; i > 0; i--)
      {
        g_snake.body[i] = g_snake.body[i - 1];
      }
      g_snake.length++;
    }

    // 生成新食物（简单随机）
    g_snake.food.x = (osKernelGetTickCount() % 30) + 1;
    g_snake.food.y = (osKernelGetTickCount() % 14) + 1;
  }
  else
  {
    // 移动蛇身（不增长）
    for (int i = g_snake.length - 1; i > 0; i--)
    {
      g_snake.body[i] = g_snake.body[i - 1];
    }
  }

  // 更新蛇头位置
  g_snake.body[0] = next_head;
}
/* USER CODE END Application */
