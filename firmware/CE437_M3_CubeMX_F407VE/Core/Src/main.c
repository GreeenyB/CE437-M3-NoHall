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
/* Lõi CE437 chạy trên nền bare-metal đã kiểm chứng. */
/* ECU định vị: mẫu 20 Hz là lần cập nhật bộ ước lượng có mốc thời gian cục bộ.
   Không nhận UART trên USART2, không điều khiển motor, không ghi vào GPS. */
#include "bench.h"
#include "hw.h"
#include "bxcan.h"
#include "wheel_rx.h"
#include "dr2d.h"
#include "m3_config.h"
#include "local_origin.h"
#include <limits.h>
#if CE437_TFT_PROFILE_F4VE_V2_J1
#include "tft_f4ve.h"
#include "tft_hud.h"
#endif
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
CAN_HandleTypeDef hcan1;

I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart2;
UART_HandleTypeDef huart3;

SRAM_HandleTypeDef hsram1;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_CAN1_Init(void);
static void MX_FSMC_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_USART3_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
#define PERIOD 50u
#define HEADER "seq,t_ms,enc_count,speed_mm_s,can_stale,imu_ok,gps_valid,mode,x_mm,y_mm,yaw_mrad,unc_cm,gps_used,recovery,flags,gz_mdps"
static Gps gps;
static WheelRx wheel;
static DrState nav;
typedef struct {char s[196];unsigned n;bool fail;} Row;
static void ch(Row *r,char c){if(r->n+1<sizeof r->s)r->s[r->n++]=c;else r->fail=true;}
static void txt(Row *r,const char *s){while(*s)ch(r,*s++);}
static void num(Row *r,uint32_t v){char b[10];unsigned n=0;do{b[n++]=(char)('0'+v%10u);v/=10;}while(v);while(n)ch(r,b[--n]);}
static void signum(Row *r,int32_t v){if(v<0){ch(r,'-');num(r,0u-(uint32_t)v);}else num(r,(uint32_t)v);}
static void u(Row *r,uint32_t v){ch(r,',');num(r,v);}
static void i(Row *r,int32_t v){ch(r,',');signum(r,v);}
static void blank_or(Row *r,bool ok,int32_t v){ch(r,',');if(ok)signum(r,v);}
static void emit(Row *r){if(r->fail){log_line("#ROW_OVERFLOW");return;}r->s[r->n]='\0';log_line(r->s);}
static int32_t scaled(double v,double scale){
 double x=v*scale;if(x>=INT32_MAX)return INT32_MAX;if(x<=INT32_MIN)return INT32_MIN;
 return (int32_t)(x+(x<0?-.5:.5));
}
static bool mask_at(uint32_t now,uint32_t anchor,bool anchored,bool *done){
#if M3_GPS_MASK_MS > 0
 if(!anchored||*done)return false;
 uint32_t e=now-anchor;
 if(e<M3_GPS_MASK_DELAY_MS)return false;
 if(e-M3_GPS_MASK_DELAY_MS<M3_GPS_MASK_MS)return true;
 *done=true; /* không mask lại khi millis tràn */
#else
 (void)now;(void)anchor;(void)anchored;(void)done;
#endif
 return false;
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
/* CE437 tự quản SysTick, IRQ USART3, GPIO, bxCAN và FSMC.
   Chạy ứng dụng đã kiểm chứng trước mọi khởi tạo HAL; vòng lặp không bao giờ trả về.
   Khung HAL phía dưới chỉ giữ để CubeMX hiển thị/chuyển đổi sau này. */
 hw_init();
 DrConfig cfg=dr_config_defaults();cfg.meters_per_count=M3_MM_PER_COUNT/1000.0;
 cfg.bias_dps=M3_GYRO_BIAS_DPS;cfg.heading0_deg=M3_HEADING0_DEG;cfg.calibration_confirmed=M3_CALIBRATED!=0;
 if(!dr_init(&nav,&cfg)){log_line("#BAD_DR_CONFIG");for(;;){}}
 bool can=can_begin(),imu=false,started=false,mask_done=false,anchored=false,discontinuity=false;
 uint32_t can_try=millis(),imu_try=0,woke=0,last=millis(),seq=0,last_header=millis(),last_diag=millis(),anchor=0;
 uint8_t addr=0,c;
 log_line("#M3,F407,HSI16,UART115200; no hardware measurement is preloaded");
 if(M3_LOCAL_ORIGIN)log_line("#ORIGIN,LOCAL_ORIGIN; assumed heading; raw GPS logged but NOT used by DR");
 log_line(HEADER);
#if CE437_TFT_PROFILE_F4VE_V2_J1
 /* Profile này chỉ dùng đúng chân FSMC của kit F4VE V2 J1 đã kiểm chứng.
    Ghi lệnh bằng phần mềm không phải xác nhận bằng mắt là màn đã hiển thị đúng. */
 log_line("#TFT,F4VE_V2_J1,FSMC16,HSI16; verify LCD splash visually");
 tft_init(millis());
 tft_hud_init();
 uint32_t last_tft=millis()-250u;
#endif
 for(;;){
  while(gps_pop(&c)){
    /* Bằng chứng tùy chọn: in dòng NMEA gốc (có checksum) của receiver dưới dạng dòng comment. */
    if((c=='\r'||c=='\n')&&gps.collecting&&gps.n>=5&&gps.line[2]=='R'&&gps.line[3]=='M'&&gps.line[4]=='C'){
      Row r={0};txt(&r,"#NMEA,$");for(unsigned k=0;k<gps.n;k++)ch(&r,gps.line[k]);emit(&r);
    }
    gps_feed(&gps,c,millis());
  }
  uint32_t now=millis();
  if(!can&&now-can_try>=1000u){can_try=now;can=can_begin();}
  if(can){
   if(can_service()){wheel.active=false;discontinuity=true;}
   Wheel w;
   while(can_wheel(&w)){
    RxResult e=wheel_ingest(&wheel,&w,millis());
    if(e==RX_BASELINE||e==RX_INVALID)discontinuity=true;
   }
  }
  if(!imu&&now>=100u&&(!started||now-imu_try>=1000u)){
   imu_try=now;started=true;imu=imu_begin(&addr);woke=millis();
  }
  now=millis();uint32_t due=(now-last)/PERIOD;
  if(!due){
#if CE437_TFT_PROFILE_F4VE_V2_J1
    /* Ưu tiên nav/CAN/GPS trước. Mỗi lượt rảnh chỉ làm 1 thao tác màn nhỏ;
       không bắt đầu nếu còn dưới 5 ms tới tick nav. */
    if(now-last < PERIOD-5u && tft_poll(now)) tft_hud_poll(now);
#endif
    continue;
  }
  last+=due*PERIOD;seq+=due;
  bool stale=wheel_stale(&wheel,now);
  int16_t raw=0;bool imu_ok=imu&&now-woke>=100u&&imu_z(addr,&raw);
  if(imu&&now-woke>=100u&&!imu_ok){imu=false;imu_try=millis();}
  if(nav.positioned&&(stale||discontinuity))nav.chain_ok=false;
  discontinuity=false;
  DrInput in={.seq=seq,.t_ms=now,.enc_count=wheel.total,.imu_ok=imu_ok,.gz_mdps=gyro_mdps(raw),
      .gps_valid=gps.ever&&gps.active,.mask=mask_at(now,anchor,anchored,&mask_done),
      .gps_age_ms=gps.ever?now-gps.last_fix_ms:DR_GPS_AGE_UNKNOWN,.lat_e7=gps.lat_e7,.lon_e7=gps.lon_e7};
  bool raw_fix=gps_fresh(&gps,now);
  if(M3_LOCAL_ORIGIN){
    in.gps_valid=false;in.gps_age_ms=DR_GPS_AGE_UNKNOWN;in.mask=true;
    seed_local_origin(&nav,&in,!stale);
  }
  DrOutput o;
  if(!dr_step(&nav,&in,&o)){log_line("#DR_INPUT_REJECT");continue;}
  if(!anchored&&o.gps_used){anchored=true;anchor=now;}
  Position p={scaled(o.x_m,1000),scaled(o.y_m,1000)};
  unsigned f=(o.positioned?1u:0u)|(o.heading_ok?2u:0u)|(raw_fix?4u:0u)|(o.gps_used?8u:0u)|
    (stale?16u:0u)|(imu_ok?32u:0u)|(o.recovery?64u:0u)|
    ((!o.chain_ok||!cfg.calibration_confirmed||stale)?128u:0u);
  uint32_t age=gps.ever?(now-gps.last_fix_ms)/100u:255u;
  Nav n={(int16_t)scaled(o.yaw_rad,1000),stale?0:wheel.speed,(uint8_t)o.mode,(uint8_t)f,(uint8_t)seq,
         (uint8_t)(age>=255?255:age)};
  if(can)can_nav_pair(&p,&n);
#if CE437_TFT_PROFILE_F4VE_V2_J1
  if(now-last_tft>=250u){
    last_tft=now;
    /* Snapshot bộ ước lượng cục bộ trên F407, không phải payload mạng của ESP32.
       Count là wheel.total đã chuẩn hoá; nhãn nguồn NoHall/PWM là profile
       của project, không phải đo loại tín hiệu qua CAN. */
    const tft_hud_snapshot_t s={
      .t_ms=now,.gps_age_ms=gps.ever?now-gps.last_fix_ms:0u,
      .x_mm=p.x,.y_mm=p.y,.count=wheel.total,.speed_mm_s=n.speed,.yaw_mrad=n.yaw,
      .mode=n.mode,.can_ok=can&&!stale,.wheel_valid=can&&!stale,
      .position_valid=o.positioned,.heading_valid=o.heading_ok,
      .gps_fix=raw_fix,.gps_age_valid=gps.ever,.mode_valid=true
    };
    tft_hud_update(&s);
  }
#endif
  if(now-last_header>=5000u){last_header=now;log_line(HEADER);}
  Row r={0};num(&r,seq);u(&r,now);i(&r,wheel.total);i(&r,n.speed);u(&r,stale);u(&r,imu_ok);
  u(&r,raw_fix);u(&r,n.mode);blank_or(&r,o.positioned,p.x);blank_or(&r,o.positioned,p.y);
  blank_or(&r,o.heading_ok,n.yaw);blank_or(&r,o.uncertainty_known,scaled(o.uncertainty_m,100));
  u(&r,o.gps_used);u(&r,o.recovery);u(&r,(unsigned)o.flags|(stale?(1u<<12):0)|(M3_LOCAL_ORIGIN?(1u<<13):0));
  blank_or(&r,imu_ok,in.gz_mdps);emit(&r);
  if(o.recovery){
    Row e={0};txt(&e,"#REC");u(&e,now);i(&e,scaled(o.pre_x_m,1000));i(&e,scaled(o.pre_y_m,1000));
    i(&e,scaled(o.gps_x_m,1000));i(&e,scaled(o.gps_y_m,1000));u(&e,o.pre_chain_ok);emit(&e);
  }
  if(now-last_diag>=1000u){
    last_diag=now;Row d={0};txt(&d,"#DIAG");u(&d,now);u(&d,cs.rx);u(&d,cs.tx_pair);u(&d,cs.tx_ok);
    u(&d,cs.tx_fail);u(&d,cs.tx_skip);u(&d,cs.fifo_overrun);u(&d,cs.boff_seen);u(&d,wheel.missing);
    u(&d,wheel.rebase);u(&d,wheel.ignored);u(&d,gps.bytes);u(&d,gps.rmc);u(&d,gps.bad);u(&d,gps_faults());emit(&d);
  }
 }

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
  MX_CAN1_Init();
  MX_FSMC_Init();
  MX_I2C1_Init();
  MX_USART2_UART_Init();
  MX_USART3_UART_Init();
  /* USER CODE BEGIN 2 */

/* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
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
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_OFF;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief CAN1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_CAN1_Init(void)
{

  /* USER CODE BEGIN CAN1_Init 0 */

  /* USER CODE END CAN1_Init 0 */

  /* USER CODE BEGIN CAN1_Init 1 */

  /* USER CODE END CAN1_Init 1 */
  hcan1.Instance = CAN1;
  hcan1.Init.Prescaler = 4;
  hcan1.Init.Mode = CAN_MODE_NORMAL;
  hcan1.Init.SyncJumpWidth = CAN_SJW_1TQ;
  hcan1.Init.TimeSeg1 = CAN_BS1_13TQ;
  hcan1.Init.TimeSeg2 = CAN_BS2_2TQ;
  hcan1.Init.TimeTriggeredMode = DISABLE;
  hcan1.Init.AutoBusOff = ENABLE;
  hcan1.Init.AutoWakeUp = DISABLE;
  hcan1.Init.AutoRetransmission = DISABLE;
  hcan1.Init.ReceiveFifoLocked = DISABLE;
  hcan1.Init.TransmitFifoPriority = ENABLE;
  if (HAL_CAN_Init(&hcan1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN CAN1_Init 2 */

  /* USER CODE END CAN1_Init 2 */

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
  hi2c1.Init.ClockSpeed = 100000;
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
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief USART3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 9600;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();


  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* FSMC initialization function */
static void MX_FSMC_Init(void)
{

  /* USER CODE BEGIN FSMC_Init 0 */

  /* USER CODE END FSMC_Init 0 */

  FSMC_NORSRAM_TimingTypeDef Timing = {0};

  /* USER CODE BEGIN FSMC_Init 1 */

  /* USER CODE END FSMC_Init 1 */

  /** Perform the SRAM1 memory initialization sequence
  */
  hsram1.Instance = FSMC_NORSRAM_DEVICE;
  hsram1.Extended = FSMC_NORSRAM_EXTENDED_DEVICE;
  /* hsram1.Init */
  hsram1.Init.NSBank = FSMC_NORSRAM_BANK1;
  hsram1.Init.DataAddressMux = FSMC_DATA_ADDRESS_MUX_DISABLE;
  hsram1.Init.MemoryType = FSMC_MEMORY_TYPE_SRAM;
  hsram1.Init.MemoryDataWidth = FSMC_NORSRAM_MEM_BUS_WIDTH_16;
  hsram1.Init.BurstAccessMode = FSMC_BURST_ACCESS_MODE_DISABLE;
  hsram1.Init.WaitSignalPolarity = FSMC_WAIT_SIGNAL_POLARITY_LOW;
  hsram1.Init.WrapMode = FSMC_WRAP_MODE_DISABLE;
  hsram1.Init.WaitSignalActive = FSMC_WAIT_TIMING_BEFORE_WS;
  hsram1.Init.WriteOperation = FSMC_WRITE_OPERATION_ENABLE;
  hsram1.Init.WaitSignal = FSMC_WAIT_SIGNAL_DISABLE;
  hsram1.Init.ExtendedMode = FSMC_EXTENDED_MODE_DISABLE;
  hsram1.Init.AsynchronousWait = FSMC_ASYNCHRONOUS_WAIT_DISABLE;
  hsram1.Init.WriteBurst = FSMC_WRITE_BURST_DISABLE;
  hsram1.Init.PageSize = FSMC_PAGE_SIZE_NONE;
  /* Timing */
  Timing.AddressSetupTime = 5;
  Timing.AddressHoldTime = 15;
  Timing.DataSetupTime = 9;
  Timing.BusTurnAroundDuration = 0;
  Timing.CLKDivision = 16;
  Timing.DataLatency = 17;
  Timing.AccessMode = FSMC_ACCESS_MODE_A;
  /* ExtTiming */

  if (HAL_SRAM_Init(&hsram1, &Timing, NULL) != HAL_OK)
  {
    Error_Handler( );
  }

  /* USER CODE BEGIN FSMC_Init 2 */

  /* USER CODE END FSMC_Init 2 */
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
