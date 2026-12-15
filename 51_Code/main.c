#include <STC8H.H>
#include <intrins.h>
// --- 引脚定义 ---
sbit PWR_EN    = P1^0;    // 控制STM32电源供电
sbit LN_PWR    = P1^1;    // LN60A 电源控制开关 (P11)
sbit LED_WORK  = P3^2;    // 工作指示灯
sbit LED_SLEEP = P3^3;    // 低功耗指示灯

// LN60A 数据读取引脚 (根据原理图定义)
sbit LN_D1 = P1^2; // 低压端指示 (P12)
sbit LN_D2 = P1^6; // P16
sbit LN_D3 = P1^7; // P17
sbit LN_D4 = P5^4; // 高压端指示 (根据原理图对应 P5.4)

// --- 全局变量 ---
unsigned char TIME_SET = 1;    // 默认休眠1分钟
const unsigned int MAXTIME_FIXED = 120; // 固定工作30秒
unsigned int countdown = 2;   // 通用秒计数器
unsigned char system_state = 0; // 0:初始等待, 1:工作, 2:休眠
unsigned int ms_tick = 0;
unsigned int tm = 1;
// ======?????? n ? 10ms(?? Timer0 ? ms_tick)======
void Wait_10ms(unsigned char n)
{
    while(n--)
    {
        unsigned int t = ms_tick;
        while(ms_tick == t); // ?? ms_tick ???? = 10ms
    }
}

// 串口解析状态机变量
unsigned char parse_state = 0;
unsigned char time_ten = 0;

// --- 初始化函数 ---
void Init_System() {
    P_SW2 |= 0x80;               // 开启扩展寄存器访问 (XFR)
    
    // P1.0(STM32电源) 和 P1.1(LN60A电源) 设为推挽输出
    P1M0 |= 0x03; P1M1 &= ~0x03; 
    
    // P1.2/1.6/1.7 设为准双向口用于读取 LN60A 状态
    P1M0 &= ~0xC4; P1M1 &= ~0xC4; 

    // P3.2/3.3 推挽输出控制LED
    P3M0 |= 0x0C; P3M1 &= ~0x0C; 

    // 串口 3 IO口配置 (P0.0 RXD3, P0.1 TXD3)
    P0M0 &= ~0x03; P0M1 &= ~0x03; 

    // UART3: 9600bps @ 24MHz
    S3CON = 0x10;                
    T2L = 0x8F; T2H = 0xFD;      
    AUXR |= 0x14;                
    IE2 |= 0x08;                 

    // Timer0: 10ms中断一次 @ 24MHz
    AUXR &= 0x7F; TMOD &= 0xF0;
    TL0 = 0xE0; TH0 = 0xB1;      
    TF0 = 0; TR0 = 1; ET0 = 1;   
        // ======?????? LN60A ? D1~D4 ?????(???????1)======
    P1 |= (1<<2) | (1<<6) | (1<<7);   // P1.2 / P1.6 / P1.7 ????? + ???

    // ======????P5.4(D4) ??????,???,???? ======
    P5M0 &= ~(1<<4);
    P5M1 &= ~(1<<4);
    P5  |= (1<<4);                   // ?? P5.4 ??? + ???

    EA = 1;
    LED_WORK = 0;
    LED_SLEEP = 0;
    LN_PWR = 0;                  // 初始关闭 LN60A 电源以节能
}

// --- 电量监测与发送 ---
void Send_Battery_To_32() {
    unsigned char level;
    
    LN_PWR = 1;                  // 开启 LN60A 电源
   
  	Wait_10ms(2);   // ? 20ms,? LN60A ????

    // 根据 D1-D4 输出低电平(0)的情况判断挡位 [cite: 73]
    if (LN_D4 == 0)      level = '4'; // 最高挡
    else if (LN_D3 == 0) level = '3'; 
    else if (LN_D2 == 0) level = '2'; 
    else if (LN_D1 == 0) level = '1'; 
    else                 level = '0'; // 最低挡

    // 发送格式："bat:X"
//    S3BUF = 'b'; while(!(S3CON & 0x02)); S3CON &= ~0x02;
//    S3BUF = 'a'; while(!(S3CON & 0x02)); S3CON &= ~0x02;
//    S3BUF = 't'; while(!(S3CON & 0x02)); S3CON &= ~0x02;
//    S3BUF = ':'; while(!(S3CON & 0x02)); S3CON &= ~0x02;
    S3BUF = level; while(!(S3CON & 0x02)); S3CON &= ~0x02;
    
    // 如果不需要常亮指示灯，可以在此处关闭 LN_PWR = 0;
	LN_PWR = 0;
}

// --- 定时器中断：处理倒计时与LED ---
void Timer0_ISR() interrupt 1 {
    static unsigned int led_tick = 0;
    ms_tick++;
    led_tick++;

    if (ms_tick >= 100) { 
        ms_tick = 0;
        if (countdown > 0) countdown--;
    }

    if (system_state == 1) { // 工作状态
        LED_SLEEP = 0;
        if (led_tick % 25 == 0) LED_WORK = !LED_WORK; 
    } else if (system_state == 2) { // 休眠状态
        LED_WORK = 0;
        if (led_tick >= 1000) { 
            LED_SLEEP = 1; 
            if (led_tick >= 1010) { LED_SLEEP = 0; led_tick = 0; } 
        }
    }
}

// --- 串口中断：解析 STM32 的 "OK" + TIME_SET ---
void UART3_ISR() interrupt 18 {
    if (S3CON & 0x01) {
        unsigned char dat = S3BUF;
        S3CON &= ~0x01;
        if (parse_state == 0 && dat == 'O') parse_state = 1;
        else if (parse_state == 1 && dat == 'K') parse_state = 2;
        else if (parse_state == 2 && (dat >= '0' && dat <= '9')) {
            time_ten = (dat - '0') * 10;
            parse_state = 3;
        }
        else if (parse_state == 3 && (dat >= '0' && dat <= '9')) {
            TIME_SET = time_ten + (dat - '0');
            parse_state = 0;
        } else parse_state = 0;
    }
}

// --- 主循环 ---
void main() {
    Init_System();
    PWR_EN = 0; 
    
    while (1) {
        switch (system_state) {
            case 0: 
                if (countdown == 0) { system_state = 1; countdown = MAXTIME_FIXED; }
                break;

            case 1: 
                PWR_EN = 1; 
                // 开启 STM32 的同时也开启 LN60A 进行监测
                LN_PWR = 1;
                if (countdown % 5 == 0 && ms_tick == 0) Send_Battery_To_32(); 
                
                if (countdown == 0) { 
                    PWR_EN = 0; 
                    LN_PWR = 0; // 关机时同步关闭 LN60A 电源
                    system_state = 2;
                    countdown = (unsigned int)tm * 60; 
                }
                break;

            case 2: 
                PWR_EN = 0;
                LN_PWR = 0;
                if (countdown == 0) { system_state = 1; countdown = MAXTIME_FIXED; }
                break;
        }
    }
}