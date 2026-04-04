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
#include "adc.h"
#include "dma.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "sui101a.h"
#include "Uart_Printf.h"
#include "delay.h"
#include "dht11.h"
#include "mq2.h"
#include "esp8266.h"
#include "buzzer.h"
#include "fan.h"
#include "mqtt.h"
#include "schedule.h"
#include "serial_cmd.h"
#include "cJSON.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* WiFi配置 —— 根据实际情况修改 */
#define WIFI_SSID       "icekold"
#define WIFI_PASSWORD   "18636074500"
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
static uint8_t wifi_connected = 0;
static uint8_t mqtt_init_done = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/*---------------------------------------------------------------------------
 * MQTT控制消息回调 —— 重写mqtt.c中的弱定义函数
 * 解析控制指令JSON并执行对应操作
 *---------------------------------------------------------------------------*/
void MQTT_OnControlMessage(const char *payload, uint16_t len)
{
    cJSON *root, *cmd, *val;
    char buf[256];

    /* 拷贝到临时缓冲区并添加结束符 */
    if(len >= sizeof(buf)) len = sizeof(buf) - 1;
    memcpy(buf, payload, len);
    buf[len] = '\0';

    root = cJSON_Parse(buf);
    if(root != NULL)
    {
        cmd = cJSON_GetObjectItem(root, "cmd");
        val = cJSON_GetObjectItem(root, "val");

        if(cmd != NULL && val != NULL && cJSON_IsString(cmd) && cJSON_IsNumber(val))
        {
            if(strcmp(cmd->valuestring, "fan") == 0)
            {
                if(val->valueint) Fan_On();
                else Fan_Off();
            }
            else if(strcmp(cmd->valuestring, "buzzer") == 0)
            {
                if(val->valueint) Buzzer_On();
                else Buzzer_Off();
            }
        }
        cJSON_Delete(root);
    }
}

/*---------------------------------------------------------------------------
 * 打包传感器数据为JSON并通过MQTT发布
 * 使用sprintf直接拼接JSON，避免cJSON动态内存分配（堆太小会导致malloc失败）
 *---------------------------------------------------------------------------*/
static void PublishSensorData(void)
{
    static char json_buf[256];

    snprintf(json_buf, sizeof(json_buf),
        "{\"temp\":%d,\"humi\":%d,\"smoke\":%.1f,"
        "\"vrms\":%.1f,\"irms\":%.3f,\"power\":%.1f,"
        "\"pf\":%.2f,\"freq\":%.1f,\"kwh\":%.2f,"
        "\"fan\":%d,\"buzzer\":%d}",
        DHT11_Data.temp_int, DHT11_Data.humi_int, MQ2_Quality,
        Vrms, Irms, PActive,
        PowerFactor, Frequency, W_KWH,
        Fan_GetState(), Buzzer_GetState());

    MQTT_Publish(MQTT_TOPIC_SENSOR, json_buf);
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
  MX_DMA_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  MX_ADC1_Init();
  MX_USART3_UART_Init();
  /* USER CODE BEGIN 2 */

  DWT_Init();  /* 开启DWT实现微秒级延时 */
  HAL_UART_Receive_IT(&huart1, &sui101a_rx_data, 1); /* 开启串口1接收中断 */
  SerialCmd_Init();   /* 初始化串口2命令接收（与QT通信） */
  Schedule_Init();    /* 初始化课表铃声 */

  printf("系统启动中...\r\n");

  /* 初始化ESP8266并连接WiFi */
  if(ESP8266_Init() == 0)
  {
      printf("ESP8266初始化成功\r\n");
      if(ESP8266_ConnectWiFi(WIFI_SSID, WIFI_PASSWORD) == 0)
      {
          printf("WiFi连接成功\r\n");
          wifi_connected = 1;

          /* 获取NTP时间 */
          if(ESP8266_NTP_GetTime() == 0)
          {
              printf("NTP时间同步成功: %02d:%02d:%02d\r\n", ntp_hour, ntp_minute, ntp_second);
          }

          /* 连接MQTT服务器 */
          if(ESP8266_ConnectTCP(MQTT_SERVER, MQTT_PORT) == 0)
          {
              printf("TCP连接MQTT服务器成功\r\n");
              if(MQTT_Connect(MQTT_CLIENT_ID) == 0)
              {
                  printf("MQTT连接成功\r\n");
                  MQTT_Subscribe(MQTT_TOPIC_CONTROL);
                  mqtt_init_done = 1;
              }
          }
      }
  }
  if(!wifi_connected)
  {
      printf("ESP8266初始化失败，仅本地模式运行\r\n");
  }

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  uint32_t last_tick = HAL_GetTick();
  uint32_t last_ping_tick = HAL_GetTick();
  uint32_t last_ntp_tick = HAL_GetTick();
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    /* ========== 处理串口/MQTT接收到的控制指令 ========== */
    SerialCmd_Process();
    if(mqtt_init_done)
    {
        MQTT_ProcessReceived();
    }

    /* ========== 每1秒执行一次的定时任务 ========== */
    if(HAL_GetTick() - last_tick >= 1000)
    {
        last_tick = HAL_GetTick();

        /* NTP时钟维持 */
        NTP_TimeTick();

        /* 检查课表铃声 */
        Schedule_Check();

        /* 读取传感器数据 */
        SUI_101A_Get(1);
        DHT11_ReadData(&DHT11_Data);
        MQ2_Get_Value();

        /* 通过串口2发送JSON给QT客户端 */
        SerialCmd_SendSensorData();

        /* 通过MQTT发布传感器数据给APP */
        if(mqtt_init_done)
        {
            PublishSensorData();
        }
    }

    /* ========== 每30秒MQTT心跳 ========== */
    if(mqtt_init_done && (HAL_GetTick() - last_ping_tick >= 30000))
    {
        last_ping_tick = HAL_GetTick();
        MQTT_PingReq();
    }

    /* ========== 每小时重新同步NTP时间 ========== */
    if(wifi_connected && (HAL_GetTick() - last_ntp_tick >= 3600000))
    {
        last_ntp_tick = HAL_GetTick();
        ESP8266_NTP_GetTime();
    }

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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if(huart->Instance == USART1)
    {
        SUI101A_UART_RxCpltCallback();
    }
    else if(huart->Instance == USART2)
    {
        SerialCmd_UART_RxCpltCallback();
    }
    else if(huart->Instance == USART3)
    {
        ESP8266_UART_RxCpltCallback(huart);
    }
}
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

#ifdef  USE_FULL_ASSERT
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
