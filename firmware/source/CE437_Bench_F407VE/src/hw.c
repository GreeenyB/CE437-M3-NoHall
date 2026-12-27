/* STM32F407VE, reset clock HSI = 16 MHz. No vendor runtime required.
   Peripheral addresses and bitfields: ST RM0090, GPIO/I2C/TIM/USART/RCC. */
#include "hw.h"
#ifndef ENC_AB
#define ENC_AB 0
#endif
#define REG(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define BIT(n) (1u<<(n))
#define RCC 0x40023800u
#define GPIOA 0x40020000u
#define GPIOB 0x40020400u
#define GPIOC 0x40020800u
#define TIM3 0x40000400u
#define UART2 0x40004400u
#define UART3 0x40004800u
#define I2C1 0x40005400u
#define CR1 REG(I2C1+0x00)
#define SR1 REG(I2C1+0x14)
#define SR2 REG(I2C1+0x18)
#define DR REG(I2C1+0x10)
#define ACK BIT(10)
#define POS BIT(11)
#define START BIT(8)
#define STOP BIT(9)
static volatile uint32_t ticks, rx_errors;
static volatile uint8_t ring[256],head,tail;
static inline uint32_t lock(void){uint32_t p;__asm volatile("mrs %0,primask\ncpsid i":"=r"(p)::"memory");return p;}
static inline void unlock(uint32_t p){__asm volatile("msr primask,%0"::"r"(p):"memory");}
void SysTick_Handler(void){++ticks;}
uint32_t millis(void){return ticks;}
static void pin(uint32_t port,unsigned n,unsigned af,bool od,unsigned pull){
    unsigned sh=n*2u,fs=(n%8u)*4u;uint32_t r=port+0x20u+(n/8u)*4u;
    REG(r)=(REG(r)&~(15u<<fs))|(af<<fs);
    if(od)REG(port+4)|=BIT(n);else REG(port+4)&=~BIT(n);
    REG(port+0x0c)=(REG(port+0x0c)&~(3u<<sh))|(pull<<sh);
    REG(port+8)=(REG(port+8)&~(3u<<sh))|(1u<<sh);
    REG(port)=(REG(port)&~(3u<<sh))|(2u<<sh);
}
void USART3_IRQHandler(void){
    uint32_t sr=REG(UART3);
    if(sr&(BIT(5)|15u)){
        uint8_t c=(uint8_t)REG(UART3+4); /* read SR then DR clears ORE/FE/NE/PE */
        if(sr&15u){++rx_errors;return;}
        uint8_t next=(uint8_t)(head+1u);
        if(next==tail){++rx_errors;return;}ring[head]=c;head=next;
    }
}
bool gps_pop(uint8_t *c){if(head==tail)return false;*c=ring[tail];tail=(uint8_t)(tail+1u);return true;}
uint32_t gps_faults(void){return rx_errors;}
static void uart_ch(char c){while(!(REG(UART2)&BIT(7))){} REG(UART2+4)=(uint8_t)c;}
void log_line(const char *s){while(*s)uart_ch(*s++);uart_ch('\r');uart_ch('\n');}
uint16_t wheel_count(void){return (uint16_t)REG(TIM3+0x24);}
static void i2c_reset(void){
    REG(RCC+0x20)|=BIT(21);REG(RCC+0x20)&=~BIT(21);
    REG(I2C1+4)=16;                 /* APB1 in MHz, standard mode */
    REG(I2C1+8)=BIT(14);            /* OAR1 bit14 must be kept at 1 */
    REG(I2C1+0x1c)=80;              /* 16 MHz / (2 * 100 kHz) */
    REG(I2C1+0x20)=17;CR1=ACK|1u;
}
void hw_init(void){
    /* Fresh reset required; switches explicitly to HSI before lowering prescalers. */
    REG(RCC)|=1u;while(!(REG(RCC)&2u)){}
    REG(RCC+8)&=~3u;while(REG(RCC+8)&12u){}
    REG(RCC+8)&=~((15u<<4)|(7u<<10)|(7u<<13));
    REG(0xE000ED08)=0x08000000u;__asm volatile("dsb\nisb":::"memory");
    REG(RCC+0x30)|=7u;(void)REG(RCC+0x30);
    REG(RCC+0x40)|=BIT(1)|BIT(17)|BIT(18)|BIT(21);(void)REG(RCC+0x40);
    pin(GPIOA,2,7,false,0);pin(GPIOB,11,7,false,1);
    pin(GPIOB,6,4,true,0);pin(GPIOB,7,4,true,0);
    pin(GPIOC,6,2,false,1);
#if ENC_AB
    pin(GPIOC,7,2,false,1);
#endif
    REG(TIM3+0x2c)=0xffff;REG(TIM3+0x28)=0;
    /* Input filters ICxF=3 (8 samples at fCK_INT); not mechanical debounce. */
    REG(TIM3+0x18)=0x31u|(ENC_AB?0x3100u:0u);
    REG(TIM3+0x20)=ENC_AB?0x11u:1u;
    REG(TIM3+0x08)=ENC_AB?3u:((5u<<4)|7u); /* x4 quadrature / clock TI1FP1 rising */
    REG(TIM3+0x14)=1;REG(TIM3+0x24)=0;REG(TIM3)=1;
    REG(UART2+8)=139;REG(UART2+0x0c)=BIT(13)|BIT(3); /* USART2 TX 115200 8N1 */
    REG(UART3+8)=1667;REG(UART3+0x0c)=BIT(13)|BIT(5)|BIT(2); /* USART3 RX 9600 */
    REG(0xE000E104)=BIT(39-32);  /* USART3 external IRQ 39 */
    i2c_reset();
    REG(0xE000E014)=15999;REG(0xE000E018)=0;REG(0xE000E010)=7;
}
static bool flag(uint32_t bits){
    uint32_t t=millis();
    do{uint32_t s=SR1;
        if(s&(BIT(8)|BIT(9)|BIT(10)|BIT(11)|BIT(14)))return false;
        if((s&bits)==bits)return true;
    }while(millis()-t<4u);return false;
}
static bool idle(void){uint32_t t=millis();while(SR2&BIT(1))if(millis()-t>=4u)return false;return true;}
static bool address(uint8_t a,bool read){
    CR1|=START;if(!flag(BIT(0)))return false;
    DR=(uint32_t)a*2u+(read?1u:0u);return flag(BIT(1)); /* ADDR not cleared */
}
static void clear_addr(void){(void)SR1;(void)SR2;}
static bool set_pointer(uint8_t a,uint8_t reg){
    if(!idle() || !address(a,false))return false;
    clear_addr();if(!flag(BIT(7)))return false;
    DR=reg;return flag(BIT(2));  /* BTF before repeated START */
}
static bool fail(void){
    /* Never hang bench if accessory is disconnected or holding SDA low. */
    if(SR2&1u)CR1|=STOP;
    i2c_reset();return false;
}
static bool wr(uint8_t a,uint8_t r,uint8_t v){
    if(!set_pointer(a,r))return fail();
    DR=v;if(!flag(BIT(2)))return fail();
    CR1|=STOP;return true;
}
static bool rd(uint8_t a,uint8_t r,uint8_t *b,bool two){
    if(!set_pointer(a,r))return fail();
    CR1=(CR1&~POS)|ACK;
    if(!address(a,true))return fail();
    uint32_t p=lock();
    if(two){CR1&=~ACK;CR1|=POS;clear_addr();unlock(p);
        if(!flag(BIT(2)))return fail();
        p=lock();CR1|=STOP;b[0]=(uint8_t)DR;b[1]=(uint8_t)DR;unlock(p);
    }else{
        CR1&=~ACK;clear_addr();CR1|=STOP;unlock(p);
        if(!flag(BIT(6)))return fail();
        b[0]=(uint8_t)DR;
    }
    /* Before another read, wait until STOP completes; setting ACK/POS while
       STOP is still set risks rewriting a self-clearing CR1 bit. */
    uint32_t t=millis();while(CR1&STOP)if(millis()-t>=4u)return fail();
    CR1=(CR1&~POS)|ACK;return true;
}
bool imu_begin(uint8_t *addr){
    uint8_t id;
    for(uint8_t a=0x68;a<=0x69;a++){
        if(rd(a,0x75,&id,false) && id==0x68 &&
           wr(a,0x6b,1) && wr(a,0x1b,0) && wr(a,0x1a,6) && wr(a,0x19,9)){
            *addr=a;return true;
        }
    }return false;
}
bool imu_z(uint8_t addr,int16_t *raw){
    uint8_t b[2];if(!rd(addr,0x47,b,true))return false;
    int32_t word=(int32_t)b[0]*256+b[1];*raw=(int16_t)(word>=32768?word-65536:word);return true;
}
