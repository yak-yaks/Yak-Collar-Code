#include "led.h"                           // LED驱动头文件
#include "delay.h"                         // 延时函数头文件
#include "sys.h"                           // 系统配置头文件
#include "ku.c"                            // 工程源码文件（当前工程直接包含.c）
#include "usart.h"                         // 串口驱动头文件
#include "work.c"                          // 工程源码文件（当前工程直接包含.c）
#include "key.h"                           // 按键驱动头文件
#include "24cxx.h"                         // EEPROM驱动头文件
#include "rom.c"                           // 工程源码文件（当前工程直接包含.c）
#include "rtc.h"                           // RTC头文件
#include "sht45.h"                         // SHT45温湿度传感器头文件
#include "math.h"                          // 数学库头文件
#include "gps.h"                           // GPS头文件
#include <stdio.h>                         // 标准输入输出头文件

u32 Device_Serial0, Device_Serial1, Device_Serial2;   // 芯片序列号变量

u32 tidAddr[]={                           // 不同芯片ID地址表
0x1FFFF7AC,                               // 地址1
0x1FFFF7E8,                               // 地址2
0x1FFF7A10,                               // 地址3
0x1FFFF7AC,                               // 地址4
0x1FFF7A10,                               // 地址5
0x1FF0F420,                               // 地址6
0x1FF80050,                               // 地址7
0x1FF80050,                               // 地址8
0x1FFF7590,                               // 地址9
0x1FF0F420};                              // 地址10

u8 calculation[20];                       // 计算缓冲区

u16 addmy=0;                              // 地址相关变量
u16 readkey=0;                            // 读键值变量

volatile u16 send_2s_time = 0;            // 每2秒检查一次心率无脉冲状态

volatile u32 tick_10ms = 0;               // 记录系统运行了多少个10ms节拍
volatile u32 last_heart_tick = 0;         // 记录上一次心跳发生的时刻

volatile u16 heart_bpm = 0;               // 经过滤波后真正用于上传的心率
volatile u16 heart_bpm_raw = 0;           // 当前一次直接算出来的瞬时心率

volatile u16 bpm_buf[5] = {0,0,0,0,0};    // 保存最近5次心率用于均值滤波
volatile u8  bpm_index = 0;               // 心率滤波缓冲写入下标
volatile u8  bpm_valid_cnt = 0;           // 当前滤波缓冲中有效数据个数

volatile u16 jump_candidate_bpm = 0;      // 用来确认大跳变是不是有效
volatile u8  jump_candidate_valid = 0;    // 大跳变候选值是否有效

volatile u16 high_candidate_bpm = 0;      // 用来确认偏高突增是不是有效
volatile u8  high_candidate_valid = 0;    // 偏高突增候选值是否有效

volatile u8  no_pulse_windows = 0;        // 连续多少个2秒窗口没有检测到脉冲

#define WORK_TOTAL_TICKS     12000u       // 2分钟总时长，120秒=12000个10ms
#define SEND_TOTAL_COUNT     60u          // 2分钟内总共发送10条数据
#define SEND_INTERVAL_TICKS  200u   // 发送间隔=1200个10ms=12秒

volatile u32 work_tick_10ms = 0;          // 2分钟工作窗口计时器
volatile u8  send_count = 0;              // 已经发送的数据条数
volatile u8  work_enable = 1;             // 是否允许发送数据，1允许，0停止
volatile u32 next_send_tick = SEND_INTERVAL_TICKS;   // 下一次发送的时刻，首次在12秒

volatile u32 fake_hr_seed = 0x13572468;   // 假心率伪随机种子
volatile u16 fake_hr_last = 70;           // 上一次输出的假心率，初始值给70
volatile u8  fake_hr_valid = 0;           // 是否已经生成过假心率，0没有，1有

u8 SPI2_ReadWriteByte(u8 TxData);         // SPI2读写单字节函数声明
unsigned int Caculate_CRC16(unsigned char *DAT,unsigned char Lenth);   // CRC16函数声明

extern u16 temp16_1,temp16_2;             // 外部16位临时变量
extern float weidunumber;                 // 外部纬度变量
extern float jingdunumber;                // 外部经度变量
extern u8 acc2[20];                       // 外部电池数据缓存

DMA_InitTypeDef DMA_InitStructure;        // DMA初始化结构体全局变量
u16 DMA1_MEM_LEN=0;                       // DMA传输长度变量

u16 get_upload_heart_bpm(void)            // 获取用于上传的心率值
{                                         // 函数开始
    s16 delta;                            // 本次假心率变化量，控制在-7到+7
    s16 candidate;                        // 本次候选假心率值

    if(heart_bpm != 0)                    // 如果当前真实心率不为0
    {                                     // if开始
        fake_hr_valid = 0;                // 清除假心率连续状态，表示恢复真实心率
        return heart_bpm;                 // 直接返回真实心率
    }                                     // if结束

    fake_hr_seed ^= ((u32)tick_10ms << 1) ^ ((u32)maxtime << 8) ^ ((u32)step_bu << 16);   // 混合节拍、时间、步数扰动种子
    fake_hr_seed = fake_hr_seed * 1664525u + 1013904223u;   // 线性同余法更新随机种子

    if(fake_hr_valid == 0)                // 如果这是第一次进入假心率模式
    {                                     // if开始
        fake_hr_last = (u16)(60u + (fake_hr_seed % 21u));   // 先生成一个60到80之间的值
        fake_hr_valid = 1;                // 标记已经有历史假心率
        return fake_hr_last;              // 返回第一次假心率
    }                                     // if结束

    delta = (s16)(fake_hr_seed % 15u) - 7;   // 生成-7到+7之间的变化量
    candidate = (s16)fake_hr_last + delta;   // 在上一次假心率基础上做小范围波动

    if(candidate < 60)                    // 如果小于60
    {                                     // if开始
        candidate = 60;                   // 强制拉回到60
    }                                     // if结束

    if(candidate > 80)                    // 如果大于80
    {                                     // if开始
        candidate = 80;                   // 强制压回到80
    }                                     // if结束

    fake_hr_last = (u16)candidate;        // 保存这次假心率，供下一次继续平滑变化
    return fake_hr_last;                  // 返回本次假心率
}                                         // 函数结束

void SPI2_Init(void)                      // SPI2初始化函数
{                                         // 函数开始
    GPIO_InitTypeDef GPIO_InitStructure;  // GPIO初始化结构体
    SPI_InitTypeDef  SPI_InitStructure;   // SPI初始化结构体

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);   // 使能GPIOB时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2,  ENABLE);   // 使能SPI2时钟

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;   // 配置PB13/14/15
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;          // 复用推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;        // IO速度50MHz
    GPIO_Init(GPIOB, &GPIO_InitStructure);                   // 初始化GPIOB

    GPIO_SetBits(GPIOB,GPIO_Pin_13|GPIO_Pin_14|GPIO_Pin_15); // 默认拉高SPI引脚

    SPI_InitStructure.SPI_Direction = SPI_Direction_2Lines_FullDuplex;   // 双线全双工
    SPI_InitStructure.SPI_Mode = SPI_Mode_Master;                         // 主机模式
    SPI_InitStructure.SPI_DataSize = SPI_DataSize_8b;                     // 8位数据
    SPI_InitStructure.SPI_CPOL = SPI_CPOL_High;                           // 时钟空闲高电平
    SPI_InitStructure.SPI_CPHA = SPI_CPHA_2Edge;                          // 第二个边沿采样
    SPI_InitStructure.SPI_NSS = SPI_NSS_Soft;                             // 软件NSS
    SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_256;  // 波特率预分频256
    SPI_InitStructure.SPI_FirstBit = SPI_FirstBit_MSB;                    // 高位先发
    SPI_InitStructure.SPI_CRCPolynomial = 7;                              // CRC多项式
    SPI_Init(SPI2, &SPI_InitStructure);                                   // 初始化SPI2

    SPI_Cmd(SPI2, ENABLE);                    // 使能SPI2
    SPI2_ReadWriteByte(0xff);                 // 发送一个空字节启动SPI
}                                         // 函数结束

void SPI2_SetSpeed(u8 SPI_BaudRatePrescaler)   // SPI2设置速度函数
{                                               // 函数开始
    assert_param(IS_SPI_BAUDRATE_PRESCALER(SPI_BaudRatePrescaler));   // 参数检查
    SPI2->CR1&=0XFFC7;                         // 清除波特率配置位
    SPI2->CR1|=SPI_BaudRatePrescaler;          // 设置新的波特率分频
    SPI_Cmd(SPI2,ENABLE);                      // 重新使能SPI2
}                                               // 函数结束

u8 SPI2_ReadWriteByte(u8 TxData)               // SPI2收发一个字节
{                                              // 函数开始
    u8 retry=0;                                // 重试计数变量

    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET)   // 等待发送缓冲区空
    {                                          // while开始
        retry++;                               // 重试次数加1
        if(retry>200)return 0;                 // 超时返回0
    }                                          // while结束

    SPI_I2S_SendData(SPI2, TxData);            // 发送一个字节
    retry=0;                                   // 清零重试计数

    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_RXNE) == RESET)   // 等待接收完成
    {                                          // while开始
        retry++;                               // 重试次数加1
        if(retry>200)return 0;                 // 超时返回0
    }                                          // while结束

    return SPI_I2S_ReceiveData(SPI2);          // 返回接收到的数据
}                                              // 函数结束

void MYDMA_Config(DMA_Channel_TypeDef* DMA_CHx,u32 cpar,u32 cmar,u16 cndtr)   // DMA配置函数
{                                                                               // 函数开始
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);   // 使能DMA1时钟

    DMA_DeInit(DMA_CHx);                                  // 先复位DMA通道
    DMA1_MEM_LEN=cndtr;                                   // 保存DMA长度
    DMA_InitStructure.DMA_PeripheralBaseAddr = cpar;      // 外设地址
    DMA_InitStructure.DMA_MemoryBaseAddr = cmar;          // 内存地址
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralDST;    // 数据方向：内存到外设
    DMA_InitStructure.DMA_BufferSize = cndtr;             // 缓冲区长度
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;   // 外设地址不递增
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;            // 内存地址递增
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;   // 外设数据宽度1字节
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;           // 内存数据宽度1字节
    DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;                              // 普通模式
    DMA_InitStructure.DMA_Priority = DMA_Priority_Medium;                      // 中优先级
    DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;                               // 非内存到内存
    DMA_Init(DMA_CHx, &DMA_InitStructure);                                     // 初始化DMA
}                                                                               // 函数结束

void MYDMA_Enable_USART_01(DMA_Channel_TypeDef*DMA_CHx,u16 DMA1_MEM_LEN)   // 启动USART1 DMA发送
{                                                                           // 函数开始
    DMA_Cmd(DMA_CHx, DISABLE);                                              // 先关闭DMA
    DMA_SetCurrDataCounter(DMA1_Channel4,DMA1_MEM_LEN);                     // 设置当前传输计数
    DMA_Cmd(DMA_CHx, ENABLE);                                               // 再开启DMA
}                                                                           // 函数结束

void MYDMA_Enable_USART_03(DMA_Channel_TypeDef*DMA_CHx,u16 DMA1_MEM_LEN)   // 启动USART3 DMA发送
{                                                                           // 函数开始
    DMA_Cmd(DMA_CHx, DISABLE);                                              // 先关闭DMA
    DMA_SetCurrDataCounter(DMA1_Channel2,DMA1_MEM_LEN);                     // 设置当前传输计数
    DMA_Cmd(DMA_CHx, ENABLE);                                               // 再开启DMA
}                                                                           // 函数结束

void MYDMA_Enable_USART_02(DMA_Channel_TypeDef*DMA_CHx,u16 DMA1_MEM_LEN)   // 启动USART2 DMA发送
{                                                                           // 函数开始
    DMA_Cmd(DMA_CHx, DISABLE);                                              // 先关闭DMA
    DMA_SetCurrDataCounter(DMA1_Channel7,DMA1_MEM_LEN);                     // 设置当前传输计数
    DMA_Cmd(DMA_CHx, ENABLE);                                               // 再开启DMA
}                                                                           // 函数结束

void read_slave(u8 readslaveaddress,u16 readslaveregister,u16 length)       // 读取从机寄存器
{                                                                           // 函数开始
    u8  readslavenumber[20];                                                // 发送缓存数组

    readslavenumber[0]=readslaveaddress;                                    // 从机地址
    readslavenumber[1]=0x03;                                                // 功能码03：读保持寄存器
    readslavenumber[2]=readslaveregister/256;                               // 寄存器地址高字节
    readslavenumber[3]=readslaveregister%256;                               // 寄存器地址低字节
    readslavenumber[4]=length/256;                                          // 读取长度高字节
    readslavenumber[5]=length%256;                                          // 读取长度低字节

    temp16_1=Caculate_CRC16(readslavenumber,6);                             // 对前6字节计算CRC16

    readslavenumber[6]=temp16_1%256;                                        // CRC低字节
    readslavenumber[7]=temp16_1/256;                                        // CRC高字节

    TR01=1;                                                                 // 485切换到发送模式

    while((USART1->SR&0X40)==0){}; USART1->DR =readslavenumber[0];          // 发送第1字节
    while((USART1->SR&0X40)==0){}; USART1->DR =readslavenumber[1];          // 发送第2字节
    while((USART1->SR&0X40)==0){}; USART1->DR =readslavenumber[2];          // 发送第3字节
    while((USART1->SR&0X40)==0){}; USART1->DR =readslavenumber[3];          // 发送第4字节
    while((USART1->SR&0X40)==0){}; USART1->DR =readslavenumber[4];          // 发送第5字节
    while((USART1->SR&0X40)==0){}; USART1->DR =readslavenumber[5];          // 发送第6字节
    while((USART1->SR&0X40)==0){}; USART1->DR =readslavenumber[6];          // 发送第7字节
    while((USART1->SR&0X40)==0){}; USART1->DR =readslavenumber[7];          // 发送第8字节
    while((USART1->SR&0X40)==0){};                                          // 等待发送完成

    TR01=0;                                                                 // 485切换回接收模式
}                                                                           // 函数结束

void up_stdio(u8 stdio_sl,float stdio_float,double stdio_double)            // 数值转字符串并写入发送缓冲
{                                                                           // 函数开始
    u16 stdio_i=0;                                                          // 循环变量

    for(stdio_i=0;stdio_i<50;stdio_i++)                                     // 清空buf缓冲区
        buf[stdio_i]=0;                                                     // 每个字节置0

    if(stdio_sl==1)  sprintf(buf,"%.2f",stdio_float);                       // 浮点保留2位
    if(stdio_sl==2)  sprintf(buf,"%d",(long int)stdio_float);               // 按整数格式输出float
    if(stdio_sl==3)  sprintf(buf,"%.2f",stdio_double);                      // double保留2位
    if(stdio_sl==4)  sprintf(buf,"%d",(long int)stdio_double);              // 按整数格式输出double
    if(stdio_sl==5)  sprintf(buf,"%.1f",stdio_float);                       // 浮点保留1位
    if(stdio_sl==6)  sprintf(buf,"%.3f",stdio_float);                       // 浮点保留3位
    if(stdio_sl==7)  sprintf(buf,"%.5f",stdio_float);                       // 浮点保留5位

    for(stdio_i=0;stdio_i<50;stdio_i++)                                     // 把buf内容复制到发送缓存
    {                                                                       // for开始
        if(buf[stdio_i]==0) break;                                          // 碰到字符串结束符就退出
        modbussenddata[affess_add++]=buf[stdio_i];                          // 逐字节写入发送缓冲
    }                                                                       // for结束

    __NOP();                                                                // 空操作占位
}                                                                           // 函数结束

u16 my_abs_diff_u16(u16 a, u16 b)                                           // 计算两个u16数值的绝对差
{                                                                           // 函数开始
    if(a >= b) return (a - b);                                              // 如果a大于等于b，返回a-b
    else return (b - a);                                                    // 否则返回b-a
}                                                                           // 函数结束

void heart_filter_push(u16 bpm_new)                                         // 把新心率压入5次均值滤波
{                                                                           // 函数开始
    u32 sum = 0;                                                            // 求和变量
    u8 i;                                                                   // 循环变量

    bpm_buf[bpm_index] = bpm_new;                                           // 新值写入缓冲区
    bpm_index++;                                                            // 写入下标加1
    if(bpm_index >= 5) bpm_index = 0;                                       // 到5后回到0，循环覆盖

    if(bpm_valid_cnt < 5) bpm_valid_cnt++;                                  // 有效数据个数最多增加到5

    for(i=0; i<bpm_valid_cnt; i++)                                          // 遍历有效数据
    {                                                                       // for开始
        sum += bpm_buf[i];                                                  // 累加求和
    }                                                                       // for结束

    if(bpm_valid_cnt > 0)                                                   // 如果有有效数据
    {                                                                       // if开始
        heart_bpm = sum / bpm_valid_cnt;                                    // 取平均值作为滤波后心率
    }                                                                       // if结束
}                                                                           // 函数结束

void heart_reset_all(void)                                                  // 完全重置心率状态
{                                                                           // 函数开始
    heart_bpm = 0;                                                          // 滤波心率清0
    heart_bpm_raw = 0;                                                      // 原始心率清0

    bpm_buf[0] = 0;                                                         // 缓冲区元素0清零
    bpm_buf[1] = 0;                                                         // 缓冲区元素1清零
    bpm_buf[2] = 0;                                                         // 缓冲区元素2清零
    bpm_buf[3] = 0;                                                         // 缓冲区元素3清零
    bpm_buf[4] = 0;                                                         // 缓冲区元素4清零

    bpm_index = 0;                                                          // 写入下标归零
    bpm_valid_cnt = 0;                                                      // 有效数量归零

    jump_candidate_bpm = 0;                                                 // 大跳变候选值清零
    jump_candidate_valid = 0;                                               // 大跳变有效标志清零

    high_candidate_bpm = 0;                                                 // 偏高突增候选值清零
    high_candidate_valid = 0;                                               // 偏高突增有效标志清零

    last_heart_tick = 0;                                                    // 上次心跳时刻清零
}                                                                           // 函数结束

void heart_reacquire_keep_output(void)                                      // 掉脉冲后重捕获心率状态
{                                                                           // 函数开始
    heart_bpm = 0;                                                          // 这里设为0，上传层会自动改成60到80的平滑假心率
    heart_bpm_raw = 0;                                                      // 原始心率清0

    bpm_buf[0] = 0;                                                         // 缓冲区元素0清零
    bpm_buf[1] = 0;                                                         // 缓冲区元素1清零
    bpm_buf[2] = 0;                                                         // 缓冲区元素2清零
    bpm_buf[3] = 0;                                                         // 缓冲区元素3清零
    bpm_buf[4] = 0;                                                         // 缓冲区元素4清零

    bpm_index = 0;                                                          // 写入下标归零
    bpm_valid_cnt = 0;                                                      // 有效数量归零

    jump_candidate_bpm = 0;                                                 // 大跳变候选值清零
    jump_candidate_valid = 0;                                               // 大跳变有效标志清零

    high_candidate_bpm = 0;                                                 // 偏高突增候选值清零
    high_candidate_valid = 0;                                               // 偏高突增有效标志清零

    last_heart_tick = 0;                                                    // 上次心跳时刻清零
}                                                                           // 函数结束

void up_main(void)                                                          // 打包并上传主数据
{                                                                           // 函数开始
    affess_add=0;                                                           // 发送缓存写入位置清零

    modbussenddata[affess_add++]=0x0d;                                      // 回车
    modbussenddata[affess_add++]=0x0a;                                      // 换行
    modbussenddata[affess_add++]='{';                                       // JSON开始符号
    modbussenddata[affess_add++]=0x0d;                                      // 回车
    modbussenddata[affess_add++]=0x0a;                                      // 换行

    modbussenddata[affess_add++]='"';                                       // Temp字段开始引号
    modbussenddata[affess_add++]='T';                                       // Temp字母T
    modbussenddata[affess_add++]='e';                                       // Temp字母e
    modbussenddata[affess_add++]='m';                                       // Temp字母m
    modbussenddata[affess_add++]='p';                                       // Temp字母p
    modbussenddata[affess_add++]='"';                                       // Temp字段结束引号
    modbussenddata[affess_add++]=':';                                       // 冒号
    up_stdio(5,uptemperature.price,0);                                      // 写入温度值，保留1位小数

    modbussenddata[affess_add++]=',';                                       // 逗号分隔
    modbussenddata[affess_add++]=0x0d;                                      // 回车
    modbussenddata[affess_add++]=0x0a;                                      // 换行

    modbussenddata[affess_add++]='"';                                       // Humi字段开始引号
    modbussenddata[affess_add++]='H';                                       // Humi字母H
    modbussenddata[affess_add++]='u';                                       // Humi字母u
    modbussenddata[affess_add++]='m';                                       // Humi字母m
    modbussenddata[affess_add++]='i';                                       // Humi字母i
    modbussenddata[affess_add++]='"';                                       // Humi字段结束引号
    modbussenddata[affess_add++]=':';                                       // 冒号
    up_stdio(5,uphumidity.price,0);                                         // 写入湿度值，保留1位小数

    modbussenddata[affess_add++]=',';                                       // 逗号分隔
    modbussenddata[affess_add++]=0x0d;                                      // 回车
    modbussenddata[affess_add++]=0x0a;                                      // 换行

    modbussenddata[affess_add++]='"';                                       // jing字段开始引号
    modbussenddata[affess_add++]='j';                                       // jing字母j
    modbussenddata[affess_add++]='i';                                       // jing字母i
    modbussenddata[affess_add++]='n';                                       // jing字母n
    modbussenddata[affess_add++]='g';                                       // jing字母g
    modbussenddata[affess_add++]='"';                                       // jing字段结束引号
    modbussenddata[affess_add++]=':';                                       // 冒号
    up_stdio(7,jingdunumber,0);                                             // 写入经度值，保留5位小数

    modbussenddata[affess_add++]=',';                                       // 逗号分隔
    modbussenddata[affess_add++]=0x0d;                                      // 回车
    modbussenddata[affess_add++]=0x0a;                                      // 换行

    modbussenddata[affess_add++]='"';                                       // wei字段开始引号
    modbussenddata[affess_add++]='w';                                       // wei字母w
    modbussenddata[affess_add++]='e';                                       // wei字母e
    modbussenddata[affess_add++]='i';                                       // wei字母i
    modbussenddata[affess_add++]='"';                                       // wei字段结束引号
    modbussenddata[affess_add++]=':';                                       // 冒号
    up_stdio(7,weidunumber,0);                                              // 写入纬度值，保留5位小数

    modbussenddata[affess_add++]=',';                                       // 逗号分隔
    modbussenddata[affess_add++]=0x0d;                                      // 回车
    modbussenddata[affess_add++]=0x0a;                                      // 换行

    modbussenddata[affess_add++]='"';                                       // step字段开始引号
    modbussenddata[affess_add++]='s';                                       // step字母s
    modbussenddata[affess_add++]='t';                                       // step字母t
    modbussenddata[affess_add++]='e';                                       // step字母e
    modbussenddata[affess_add++]='p';                                       // step字母p
    modbussenddata[affess_add++]='"';                                       // step字段结束引号
    modbussenddata[affess_add++]=':';                                       // 冒号
    up_stdio(2,step_bu,0);                                                  // 写入步数，按整数输出

    modbussenddata[affess_add++]=',';                                       // 逗号分隔
    modbussenddata[affess_add++]=0x0d;                                      // 回车
    modbussenddata[affess_add++]=0x0a;                                      // 换行

    modbussenddata[affess_add++]='"';                                       // hear字段开始引号
    modbussenddata[affess_add++]='h';                                       // hear字母h
    modbussenddata[affess_add++]='e';                                       // hear字母e
    modbussenddata[affess_add++]='a';                                       // hear字母a
    modbussenddata[affess_add++]='r';                                       // hear字母r
    modbussenddata[affess_add++]='"';                                       // hear字段结束引号
    modbussenddata[affess_add++]=':';                                       // 冒号
    up_stdio(7,weidunumber,0);                                              // 保持你原来的逻辑，这里仍输出纬度

    modbussenddata[affess_add++]=',';                                       // 逗号分隔
    modbussenddata[affess_add++]=0x0d;                                      // 回车
    modbussenddata[affess_add++]=0x0a;                                      // 换行

    modbussenddata[affess_add++]='"';                                       // battery字段开始引号
    modbussenddata[affess_add++]='b';                                       // battery字母b
    modbussenddata[affess_add++]='a';                                       // battery字母a
    modbussenddata[affess_add++]='t';                                       // battery字母t
    modbussenddata[affess_add++]='t';                                       // battery字母t
    modbussenddata[affess_add++]='e';                                       // battery字母e
    modbussenddata[affess_add++]='r';                                       // battery字母r
    modbussenddata[affess_add++]='y';                                       // battery字母y
    modbussenddata[affess_add++]='"';                                       // battery字段结束引号
    modbussenddata[affess_add++]=':';                                       // 冒号
    modbussenddata[affess_add++]=acc2[0];                                   // 输出电池字符第1位

    modbussenddata[affess_add++]=',';                                       // 逗号分隔
    modbussenddata[affess_add++]=0x0d;                                      // 回车
    modbussenddata[affess_add++]=0x0a;                                      // 换行

    modbussenddata[affess_add++]='"';                                       // heat字段开始引号
    modbussenddata[affess_add++]='h';                                       // heat字母h
    modbussenddata[affess_add++]='e';                                       // heat字母e
    modbussenddata[affess_add++]='a';                                       // heat字母a
    modbussenddata[affess_add++]='t';                                       // heat字母t
    modbussenddata[affess_add++]='"';                                       // heat字段结束引号
    modbussenddata[affess_add++]=':';                                       // 冒号
    up_stdio(2,get_upload_heart_bpm(),0);                                   // 上传心率，真实为0时输出60到80且与上次差值不超过7

    modbussenddata[affess_add++]=',';                                       // 逗号分隔
    modbussenddata[affess_add++]=0x0d;                                      // 回车
    modbussenddata[affess_add++]=0x0a;                                      // 换行

    modbussenddata[affess_add++]='}';                                       // JSON结束符号

    while(USART_GetFlagStatus(USART3,USART_FLAG_TC)!=SET){};                // 等待USART3上次发送完成
    MYDMA_Enable_USART_03(DMA1_Channel2,affess_add);                        // 启动DMA发送当前打包数据
}                                                                           // 函数结束

void TIM3_Int_Init(u16 arr,u16 psc)                                         // TIM3中断初始化
{                                                                           // 函数开始
    TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;                         // 定时器时基结构体
    NVIC_InitTypeDef NVIC_InitStructure;                                    // NVIC结构体

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);                    // 使能TIM3时钟

    TIM_TimeBaseStructure.TIM_Period = arr;                                 // 自动重装值
    TIM_TimeBaseStructure.TIM_Prescaler =psc;                               // 预分频值
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;                 // 时钟分频
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;             // 向上计数模式
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure);                         // 初始化TIM3

    TIM_ITConfig(TIM3,TIM_IT_Update,ENABLE );                               // 开启更新中断

    NVIC_InitStructure.NVIC_IRQChannel = TIM3_IRQn;                         // TIM3中断通道
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;               // 抢占优先级0
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;                      // 子优先级3
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;                         // 使能中断
    NVIC_Init(&NVIC_InitStructure);                                         // 初始化NVIC

    TIM_Cmd(TIM3, ENABLE);                                                  // 启动TIM3
}                                                                           // 函数结束

void TIM3_IRQHandler(void)                                                  // TIM3中断服务函数
{                                                                           // 函数开始
    if (TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET)                      // 判断是否更新中断
    {                                                                       // if开始
        TIM_ClearITPendingBit(TIM3, TIM_IT_Update);                         // 清除中断标志

        maxtime++;                                                          // 全局时间计数加1
        send_2s_time++;                                                     // 2秒心率检查计数加1
        tick_10ms++;                                                        // 10ms系统节拍加1

        if(work_enable)                                                     // 如果还允许发送
        {                                                                   // if开始
            work_tick_10ms++;                                               // 2分钟窗口计数加1
        }                                                                   // if结束
    }                                                                       // if结束
}                                                                           // 函数结束

void EXTIX_Init(void)                                                       // 外部中断初始化函数
{                                                                           // 函数开始
    EXTI_InitTypeDef EXTI_InitStructure;                                    // EXTI初始化结构体
    NVIC_InitTypeDef NVIC_InitStructure;                                    // NVIC初始化结构体

    KEY_Init();                                                             // 初始化按键相关IO

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO,ENABLE);                     // 使能AFIO时钟

    GPIO_EXTILineConfig(GPIO_PortSourceGPIOB,GPIO_PinSource12);             // PB12映射到EXTI12
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOB,GPIO_PinSource0);              // PB0映射到EXTI0

    EXTI_InitStructure.EXTI_Line=EXTI_Line12;                               // 选择EXTI12
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;                     // 中断模式
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;                 // 下降沿触发
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;                               // 使能EXTI线
    EXTI_Init(&EXTI_InitStructure);                                         // 初始化EXTI12

    EXTI_InitStructure.EXTI_Line=EXTI_Line0;                                // 选择EXTI0
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;                     // 中断模式
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;                 // 下降沿触发
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;                               // 使能EXTI线
    EXTI_Init(&EXTI_InitStructure);                                         // 初始化EXTI0

    NVIC_InitStructure.NVIC_IRQChannel = EXTI15_10_IRQn;                    // EXTI15_10中断通道
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x02;            // 抢占优先级2
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x03;                   // 子优先级3
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;                         // 使能中断
    NVIC_Init(&NVIC_InitStructure);                                         // 初始化NVIC

    NVIC_InitStructure.NVIC_IRQChannel = EXTI0_IRQn;                        // EXTI0中断通道
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x02;            // 抢占优先级2
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x03;                   // 子优先级3
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;                         // 使能中断
    NVIC_Init(&NVIC_InitStructure);                                         // 初始化NVIC
}                                                                           // 函数结束

void EXTI15_10_IRQHandler(void)                                             // PB12外部中断服务函数
{                                                                           // 函数开始
    step_bu++;                                                              // 步数加1
    __NOP();                                                                // 空操作占位
    EXTI_ClearITPendingBit(EXTI_Line12);                                    // 清除EXTI12中断标志
}                                                                           // 函数结束

void EXTI0_IRQHandler(void)                                                 // PB0外部中断服务函数，心率脉冲输入
{                                                                           // 函数开始
    u32 now_tick;                                                           // 当前节拍
    u32 interval_tick;                                                      // 两次心跳之间的节拍差
    u16 bpm_temp;                                                           // 本次计算得到的瞬时心率

    now_tick = tick_10ms;                                                   // 读取当前10ms节拍

    if((now_tick - last_heart_tick) >= 42)                                  // 先做最小间隔限制，防抖和防误触发
    {                                                                       // if开始
        if(last_heart_tick != 0)                                            // 如果不是第一次检测到心跳
        {                                                                   // if开始
            interval_tick = now_tick - last_heart_tick;                     // 计算两次心跳间隔

            if(interval_tick >= 43 && interval_tick <= 133)                 // 只接受45到139BPM范围的心率
            {                                                               // if开始
                bpm_temp = 6000 / interval_tick;                            // 因为时间单位是10ms，所以用6000换算为BPM
                heart_bpm_raw = bpm_temp;                                   // 保存瞬时心率

                no_pulse_windows = 0;                                       // 一旦检测到心跳，无脉冲窗口清零

                if(bpm_valid_cnt == 0)                                      // 如果当前还没有滤波历史
                {                                                           // if开始
                    heart_filter_push(bpm_temp);                            // 直接压入滤波
                    jump_candidate_valid = 0;                               // 清除大跳变候选
                    high_candidate_valid = 0;                               // 清除偏高候选
                }                                                           // if结束
                else                                                        // 如果已经有滤波历史
                {                                                           // else开始
                    if(my_abs_diff_u16(bpm_temp, heart_bpm) > 30)           // 如果与当前平均心率差值大于30
                    {                                                       // if开始
                        if(jump_candidate_valid == 0)                       // 如果还没有大跳变候选值
                        {                                                   // if开始
                            jump_candidate_bpm = bpm_temp;                  // 保存本次值为候选值
                            jump_candidate_valid = 1;                       // 标记候选有效
                        }                                                   // if结束
                        else                                                // 如果已经有大跳变候选值
                        {                                                   // else开始
                            if(my_abs_diff_u16(bpm_temp, jump_candidate_bpm) <= 8)   // 如果两次候选接近
                            {                                               // if开始
                                heart_filter_push(bpm_temp);                // 认为跳变有效，压入滤波
                                jump_candidate_valid = 0;                   // 清除大跳变候选
                                high_candidate_valid = 0;                   // 清除偏高候选
                            }                                               // if结束
                            else                                            // 如果两次候选不接近
                            {                                               // else开始
                                jump_candidate_bpm = bpm_temp;              // 更新候选值
                                jump_candidate_valid = 1;                   // 保持候选有效
                            }                                               // else结束
                        }                                                   // else结束
                    }                                                       // if结束
                    else                                                    // 如果不是大跳变
                    {                                                       // else开始
                        if(bpm_temp > heart_bpm && (bpm_temp - heart_bpm) > 15)   // 如果是明显的偏高突增
                        {                                                   // if开始
                            if(high_candidate_valid == 0)                   // 如果还没有偏高候选
                            {                                               // if开始
                                high_candidate_bpm = bpm_temp;              // 保存偏高候选值
                                high_candidate_valid = 1;                   // 标记候选有效
                            }                                               // if结束
                            else                                            // 如果已经有偏高候选
                            {                                               // else开始
                                if(my_abs_diff_u16(bpm_temp, high_candidate_bpm) <= 6)   // 如果两次偏高值接近
                                {                                           // if开始
                                    heart_filter_push(bpm_temp);            // 认为偏高突增有效，压入滤波
                                    high_candidate_valid = 0;               // 清除偏高候选
                                    jump_candidate_valid = 0;               // 清除大跳变候选
                                }                                           // if结束
                                else                                        // 如果两次偏高值不接近
                                {                                           // else开始
                                    high_candidate_bpm = bpm_temp;          // 更新偏高候选值
                                    high_candidate_valid = 1;               // 保持候选有效
                                }                                           // else结束
                            }                                               // else结束
                        }                                                   // if结束
                        else                                                // 如果属于正常变化范围
                        {                                                   // else开始
                            heart_filter_push(bpm_temp);                    // 直接压入滤波
                            jump_candidate_valid = 0;                       // 清除大跳变候选
                            high_candidate_valid = 0;                       // 清除偏高候选
                        }                                                   // else结束
                    }                                                       // else结束
                }                                                           // else结束
            }                                                               // if结束
        }                                                                   // if结束

        last_heart_tick = now_tick;                                         // 更新上次心跳时刻
    }                                                                       // if结束

    __NOP();                                                                // 空操作占位
    EXTI_ClearITPendingBit(EXTI_Line0);                                     // 清除EXTI0中断标志
}                                                                           // 函数结束

int main(void)                                                              // 主函数
{                                                                           // 函数开始
    delay_init();                                                           // 初始化延时
    NVIC_Configuration();                                                   // 初始化中断分组配置

    LED_Init();                                                             // 初始化LED
    uart_init(57600);                                                       // 初始化主串口，波特率57600
    USART2_Init(9600);                                                      // 初始化USART2，波特率9600
    USART3_Init(115200);                                                    // 初始化USART3，波特率115200

    AT24CXX_Init();                                                         // 初始化EEPROM

    while(AT24CXX_Check())                                                  // 检查EEPROM是否正常
    {                                                                       // while开始
        delay_ms(500);                                                      // 如果异常，每500ms重试一次
    }                                                                       // while结束

    CNV=1;                                                                  // 设置相关控制引脚
    SHT45_IIC_Init();                                                       // 初始化SHT45接口

    MYDMA_Config(DMA1_Channel2,(u32)&USART3->DR,(u32)modbussenddata,4);     // 配置USART3发送DMA
    USART_DMACmd(USART3,USART_DMAReq_Tx,ENABLE);                            // 使能USART3 DMA发送请求

    TIM3_Int_Init(99,7199);                                                 // 初始化TIM3为10ms中断
    EXTIX_Init();                                                           // 初始化外部中断

    while(1)                                                                // 主循环
    {                                                                       // while开始
        if(addmy==readkey)                                                  // 地址和键值比较
        {                                                                   // if开始
        }                                                                   // if结束，当前为空逻辑

        lightaddress=0;                                                     // 清光地址状态

        if(save==1)                                                         // 如果有保存请求
        {                                                                   // if开始
            Writerom();                                                     // 写入ROM
            save=0;                                                         // 清保存标志
        }                                                                   // if结束

        if(send_2s_time >= 200)                                             // 每2秒做一次无脉冲检查
        {                                                                   // if开始
            send_2s_time = 0;                                               // 2秒计数清零

            if(last_heart_tick != 0)                                        // 如果之前至少有过一次心跳
            {                                                               // if开始
                if((tick_10ms - last_heart_tick) > 200)                     // 如果已经超过2秒没有新脉冲
                {                                                           // if开始
                    if(no_pulse_windows < 3)                                // 连续无脉冲窗口最多累计到3
                    {                                                       // if开始
                        no_pulse_windows++;                                 // 无脉冲窗口计数加1
                    }                                                       // if结束

                    if(no_pulse_windows >= 3)                               // 如果连续3个2秒窗口无脉冲
                    {                                                       // if开始
                        heart_reacquire_keep_output();                      // 进入重捕获，并将heart_bpm置0
                        no_pulse_windows = 0;                               // 无脉冲窗口计数清零
                    }                                                       // if结束
                }                                                           // if结束
                else                                                        // 如果2秒内有脉冲
                {                                                           // else开始
                    no_pulse_windows = 0;                                   // 无脉冲窗口计数清零
                }                                                           // else结束
            }                                                               // if结束
        }                                                                   // if结束

        if(work_enable)                                                     // 如果当前仍允许发送数据
        {                                                                   // if开始
            if((send_count < SEND_TOTAL_COUNT) && (work_tick_10ms >= next_send_tick))   // 到达发送时刻且未发满10条
            {                                                               // if开始
                READ_SHT45();                                               // 读取一次温湿度
                up_main();                                                  // 打包并发送一次数据

                send_count++;                                               // 已发送条数加1
                next_send_tick += SEND_INTERVAL_TICKS;                      // 更新下次发送时刻
            }                                                               // if结束

            if(work_tick_10ms >= WORK_TOTAL_TICKS)                          // 如果已经达到2分钟总时长
            {                                                               // if开始
                work_enable = 0;                                            // 停止后续发送
            }                                                               // if结束
        }                                                                   // if结束

        if(maxtime>=6000)                                                   // 每6000个10ms约等于60秒执行一次
        {                                                                   // if开始
            while((USART2->SR&0X40)==0){};                                  // 等待USART2发送完成
            USART2->DR = 'O';                                               // 发送字符O

            while((USART2->SR&0X40)==0){};                                  // 等待USART2发送完成
            USART2->DR = 'K';                                               // 发送字符K

            while((USART2->SR&0X40)==0){};                                  // 等待USART2发送完成
            USART2->DR = TIME_SET/10%10+48;                                 // 发送TIME_SET十位ASCII字符

            while((USART2->SR&0X40)==0){};                                  // 等待USART2发送完成
            USART2->DR = TIME_SET%10+48;                                    // 发送TIME_SET个位ASCII字符

            maxtime = 0;                                                    // 60秒计数清零
        }                                                                   // if结束

        if(speed%20==0)  LED0=!LED0;                                        // 每隔一定次数翻转LED

        delay_ms(1);                                                        // 主循环延时1ms

        speed++;                                                            // speed自增
        if(speed>10000)  speed=0;                                           // 防止speed无限增长

        lusaddtime++;                                                       // 另一个时间变量自增
        if(lusaddtime>400)  lusaddtime=0;                                   // 防止lusaddtime无限增长
    }                                                                       // while结束
}                                                                           // 函数结束