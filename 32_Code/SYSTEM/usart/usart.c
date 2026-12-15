#include "sys.h"
#include "usart.h"	
#include "string.h"	

////////////////////////////////////////////////////////////////////////////////// 	 
//如果使用ucos,则包括下面的头文件即可.
#if SYSTEM_SUPPORT_UCOS
#include "includes.h"					//ucos 使用	  
#endif
//////////////////////////////////////////////////////////////////////////////////	 
//本程序只供学习使用，未经作者许可，不得用于其它任何用途
//ALIENTEK STM32开发板
//串口1初始化		   
//正点原子@ALIENTEK
//技术论坛:www.openedv.com
//修改日期:2012/8/18
//版本：V1.5
//版权所有，盗版必究。
//Copyright(C) 广州市星翼电子科技有限公司 2009-2019
//All rights reserved
//********************************************************************************
//V1.3修改说明 
//支持适应不同频率下的串口波特率设置.
//加入了对printf的支持
//增加了串口接收命令功能.
//修正了printf第一个字符丢失的bug
//V1.4修改说明
//1,修改串口初始化IO的bug
//2,修改了USART_RX_STA,使得串口最大接收字节数为2的14次方
//3,增加了USART_REC_LEN,用于定义串口最大允许接收的字节数(不大于2的14次方)
//4,修改了EN_USART1_RX的使能方式
//V1.5修改说明
//1,增加了对UCOSII的支持
////////////////////////////////////////////////////////////////////////////////// 	  
 

//////////////////////////////////////////////////////////////////
//加入以下代码,支持printf函数,而不需要选择use MicroLIB	  
#if 1
#pragma import(__use_no_semihosting)             
//标准库需要的支持函数                 
struct __FILE 
{ 
	int handle; 

}; 

FILE __stdout;       
//定义_sys_exit()以避免使用半主机模式    
_sys_exit(int x) 
{ 
	x = x; 
} 
//重定义fputc函数 
int fputc(int ch, FILE *f)
{      
	while((USART1->SR&0X40)==0);//循环发送,直到发送完毕   
    USART1->DR = (u8) ch;      
	return ch;
}
#endif 

/*使用microLib的方法*/
 /* 
int fputc(int ch, FILE *f)
{
	USART_SendData(USART1, (uint8_t) ch);

	while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET) {}	
   
    return ch;
}
int GetKey (void)  { 

    while (!(USART1->SR & USART_FLAG_RXNE));

    return ((int)(USART1->DR & 0x1FF));
}
*/
 
#if EN_USART1_RX   //如果使能了接收
//串口1中断服务程序
//注意,读取USARTx->SR能避免莫名其妙的错误   	
u8 USART_RX_BUF[USART_REC_LEN];     //接收缓冲,最大USART_REC_LEN个字节.
//接收状态
//bit15，	接收完成标志
//bit14，	接收到0x0d
//bit13~0，	接收到的有效字节数目
u16 USART_RX_STA=0;       //接收状态标记	  






unsigned int Caculate_CRC16(unsigned char *DAT,unsigned char Lenth)
{
   unsigned int CRC1=0xffff,k,j;
  for( k=0;k<Lenth;k++)
  {
    CRC1^=DAT[k];
    
    for( j=0;j<8;j++)
    {
      if(CRC1&1) 
      {
        CRC1>>=1;
        CRC1^=0xA001;
      }
      else
      {
        CRC1>>=1;
      }
    }
    
    
    
  }
  return(CRC1);
    
}



u8 acc2[20];

u8 acc8[40];
u8 acc5[40];
u8 acc4[40];
u8 acc7[40];

u8 acc3[40];


u8 acc20[80];

u16 temp16_1=0,temp16_2=0;

int modsend=0;
int moddat=0;
unsigned  char sendacc[20];


float src = 0;

char szFloat[4];




//初始化IO 串口1 
//bound:波特率
void uart_init(u32 bound){
    //GPIO端口设置
    GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	 
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1|RCC_APB2Periph_GPIOB| RCC_APB2Periph_AFIO, ENABLE);	//使能USART1，GPIOA时钟
	GPIO_PinRemapConfig(GPIO_Remap_USART1,ENABLE);

 	USART_DeInit(USART1);  //复位串口1
	
	 //USART1_TX   PA.9
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6; //PA.9
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;	//复用推挽输出
    GPIO_Init(GPIOB, &GPIO_InitStructure); //初始化PA9
   
    //USART1_RX	  PA.10
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;//浮空输入
    GPIO_Init(GPIOB, &GPIO_InitStructure);  //初始化PA10

   //Usart1 NVIC 配置

    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=3 ;//抢占优先级3
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;		//子优先级3
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器
  
   //USART 初始化设置

	USART_InitStructure.USART_BaudRate = bound;//一般设置为9600;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;//字长为8位数据格式
	USART_InitStructure.USART_StopBits = USART_StopBits_1;//一个停止位
	USART_InitStructure.USART_Parity = USART_Parity_No;//无奇偶校验位
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//无硬件数据流控制
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;	//收发模式

    USART_Init(USART1, &USART_InitStructure); //初始化串口
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);//开启中断
		USART_ITConfig(USART1, USART_IT_IDLE, ENABLE);//开启中断
		
    USART_Cmd(USART1, ENABLE);                    //使能串口 

}
extern u8 modbus_H;
extern u8 modbus_L;
extern u16 number_modbus;

extern u8 read_address_4g;  //从站
extern u16 read_modbus_4G;  //寄存器
extern u8 read_modbus_EN;
extern u16 up_time; 

extern u8 acc[101];
extern u8 readadd;

void GPS_READ(void);
void USART1_IRQHandler(void)                	//串口1中断服务程序
	{
	u8 Res;
#ifdef OS_TICKS_PER_SEC	 	//如果时钟节拍数定义了,说明要使用ucosII了.
	OSIntEnter();    
#endif
	if(USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)  //接收中断(接收到的数据必须是0x0d 0x0a结尾)
		{
		Res =USART_ReceiveData(USART1);//(USART1->DR);	//读取接收到的数据
		
			if(readadd<100)  //数据保存
			acc[readadd]=Res;
			readadd++;
			
			
			
     } 
		
		 if(USART_GetITStatus(USART1, USART_IT_IDLE) != RESET)  //接收中断(接收到的数据必须是0x0d 0x0a结尾)
		{
			
			
		Res =USART_ReceiveData(USART1);//(USART1->DR);	//读取接收到的数据
		
		GPS_READ();
				
			readadd=0;
			__NOP();
	
     } 
		 
		 
		 
		 
		 
		 
		 
		 
#ifdef OS_TICKS_PER_SEC	 	//如果时钟节拍数定义了,说明要使用ucosII了.
	OSIntExit();  											 
#endif
}





void USART2_Init(u32 My_BaudRate)
{
	GPIO_InitTypeDef GPIO_InitStrue;
	USART_InitTypeDef USART_InitStrue;
	NVIC_InitTypeDef NVIC_InitStrue;
	
	// 外设使能时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2,ENABLE);
	USART_DeInit(USART2);  //复位串口2 -> 可以没有
	
	// 初始化 串口对应IO口  TX-PA2  RX-PA3
	GPIO_InitStrue.GPIO_Mode=GPIO_Mode_AF_PP;
	GPIO_InitStrue.GPIO_Pin=GPIO_Pin_2;
	GPIO_InitStrue.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStrue);
	
	GPIO_InitStrue.GPIO_Mode=GPIO_Mode_IN_FLOATING;
	GPIO_InitStrue.GPIO_Pin=GPIO_Pin_3;
  GPIO_Init(GPIOA,&GPIO_InitStrue);
	
	// 初始化 串口模式状态
	USART_InitStrue.USART_BaudRate=My_BaudRate; // 波特率
	USART_InitStrue.USART_HardwareFlowControl=USART_HardwareFlowControl_None; // 硬件流控制
	USART_InitStrue.USART_Mode=USART_Mode_Tx|USART_Mode_Rx; // 发送 接收 模式都使用
	USART_InitStrue.USART_Parity=USART_Parity_No; // 没有奇偶校验
	USART_InitStrue.USART_StopBits=USART_StopBits_1; // 一位停止位
	USART_InitStrue.USART_WordLength=USART_WordLength_8b; // 每次发送数据宽度为8位
	USART_Init(USART2,&USART_InitStrue);
	
	USART_Cmd(USART2,ENABLE);//使能串口
	USART_ITConfig(USART2,USART_IT_RXNE,ENABLE);//开启接收中断
	
	// 初始化 中断优先级
	NVIC_InitStrue.NVIC_IRQChannel=USART2_IRQn;
	NVIC_InitStrue.NVIC_IRQChannelCmd=ENABLE;
	NVIC_InitStrue.NVIC_IRQChannelPreemptionPriority=1;
	NVIC_InitStrue.NVIC_IRQChannelSubPriority=1;
	NVIC_Init(&NVIC_InitStrue);
}






 
void USART2_IRQHandler(void) // 串口2中断服务函数
{
	u8 res;
	if(USART_GetITStatus(USART2,USART_IT_RXNE)) // 中断标志
 {
     res= USART_ReceiveData(USART2);  // 串口2 接收
	 
	 
	  acc2[11]=acc2[10];
		acc2[10]=acc2[9];
		acc2[9]=acc2[8];
		acc2[8]=acc2[7];	
    acc2[7]=acc2[6];
		acc2[6]=acc2[5];
		acc2[5]=acc2[4];
		acc2[4]=acc2[3];
		acc2[3]=acc2[2];
		acc2[2]=acc2[1];
		acc2[1]=acc2[0];
		acc2[0]=res;
			
			//aa 00 bb
			
	
			
			
		acc8[22]=acc8[21];
		acc8[21]=acc8[20];
  	acc8[20]=acc8[19];
		acc8[19]=acc8[18];
		acc8[18]=acc8[17];
  	acc8[17]=acc8[16];
		acc8[16]=acc8[15];
		acc8[15]=acc8[14];
  	acc8[14]=acc8[13];
		acc8[13]=acc8[12];
		acc8[12]=acc8[11];
  	acc8[11]=acc8[10];
		acc8[10]=acc8[9];
		acc8[9]=acc8[8];
		acc8[8]=acc8[7];	
    acc8[7]=acc8[6];
		acc8[6]=acc8[5];
		acc8[5]=acc8[4];
		acc8[4]=acc8[3];
		acc8[3]=acc8[2];
		acc8[2]=acc8[1];
		acc8[1]=acc8[0];
		acc8[0]=res;
		
	
			
	
	
	 
	 
	 
     
  }
}

















void USART3_Init(u32 My_BaudRate)
{
	GPIO_InitTypeDef GPIO_InitStrue;
	USART_InitTypeDef USART_InitStrue;
	NVIC_InitTypeDef NVIC_InitStrue;
	
	// 外设使能时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3,ENABLE);
	USART_DeInit(USART3);  //复位串口2 -> 可以没有
	
	// 初始化 串口对应IO口  TX-PA2  RX-PA3
	GPIO_InitStrue.GPIO_Mode=GPIO_Mode_AF_PP;
	GPIO_InitStrue.GPIO_Pin=GPIO_Pin_10;
	GPIO_InitStrue.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOB,&GPIO_InitStrue);
	
	GPIO_InitStrue.GPIO_Mode=GPIO_Mode_IN_FLOATING;
	GPIO_InitStrue.GPIO_Pin=GPIO_Pin_11;
  GPIO_Init(GPIOB,&GPIO_InitStrue);
	
	// 初始化 串口模式状态
	USART_InitStrue.USART_BaudRate=My_BaudRate; // 波特率
	USART_InitStrue.USART_HardwareFlowControl=USART_HardwareFlowControl_None; // 硬件流控制
	USART_InitStrue.USART_Mode=USART_Mode_Tx|USART_Mode_Rx; // 发送 接收 模式都使用
	USART_InitStrue.USART_Parity=USART_Parity_No; // 没有奇偶校验
	USART_InitStrue.USART_StopBits=USART_StopBits_1; // 一位停止位
	USART_InitStrue.USART_WordLength=USART_WordLength_8b; // 每次发送数据宽度为8位
	USART_Init(USART3,&USART_InitStrue);
	
	USART_Cmd(USART3,ENABLE);//使能串口
	
		USART_ITConfig(USART3,USART_IT_RXNE,ENABLE);//开启接收中断
	  USART_ITConfig(USART3,USART_IT_IDLE,ENABLE);//开启空闲中断
	
	
	// 初始化 中断优先级
	NVIC_InitStrue.NVIC_IRQChannel=USART3_IRQn;
	NVIC_InitStrue.NVIC_IRQChannelCmd=ENABLE;
	NVIC_InitStrue.NVIC_IRQChannelPreemptionPriority=1;
	NVIC_InitStrue.NVIC_IRQChannelSubPriority=1;
	NVIC_Init(&NVIC_InitStrue);
}

u16  SALAVE_MODBUS_readnumber=0;    //数据合成  

extern u8 TIME_SET;   //传输最大时间

extern u8 save; 
extern u8  id[20];            //ID
extern u8  iccid[20]; 
void USART3_IRQHandler(void)                	//串口1中断服务程序
	{
	u8 Res;
#ifdef OS_TICKS_PER_SEC	 	//如果时钟节拍数定义了,说明要使用ucosII了.
	OSIntEnter();    
#endif
	if(USART_GetITStatus(USART3, USART_IT_RXNE) != RESET)  //接收中断(接收到的数据必须是0x0d 0x0a结尾)
		{
		Res =USART_ReceiveData(USART3);//(USART1->DR);	//读取接收到的数据
		
			
			
			
		acc8[3]=acc8[2];
		acc8[2]=acc8[1];
		acc8[1]=acc8[0];
		acc8[0]=Res;
			
		if(acc8[1]=='O'&&acc8[0]=='K')	  //上位机回复
		{
		
		
									 while((USART2->SR&0X40)==0){};//循环发送,直到发送完毕   
                   USART2->DR = 'O'; 
										 
										while((USART2->SR&0X40)==0){};//循环发送,直到发送完毕   
                   USART2->DR = 'K'; 
		
											
										while((USART2->SR&0X40)==0){};//循环发送,直到发送完毕   
                   USART2->DR = TIME_SET/10%10+48; 
										 
										while((USART2->SR&0X40)==0){};//循环发送,直到发送完毕   
                   USART2->DR = TIME_SET%10+48; 	
											
		
		}
			
			
			
			
			
			
			
//S01A00001B
	 
			//S01A00025B1000T
  if(SALAVE_MODBUS_readnumber<=60)  acc20[SALAVE_MODBUS_readnumber]=Res; //数据接收保存
	SALAVE_MODBUS_readnumber++;       if(SALAVE_MODBUS_readnumber>=60)   SALAVE_MODBUS_readnumber=0;   //		
			
			
			
     } 
		
		 	 	if(USART_GetITStatus(USART3,USART_IT_IDLE)) // 中断标志
 {
		 	 Res=USART3->DR;
	     Res=USART3->SR;
		  __NOP();
	 
	 
	    SALAVE_MODBUS_readnumber=0;
	 
	 
	 
	 if(acc20[0]==0x41&&acc20[41]==0x42)
	 {
	 
		 id[0]=acc20[1];
		 id[1]=acc20[2];
		 id[2]=acc20[3];
		 id[3]=acc20[4];
		 id[4]=acc20[5];
		 id[5]=acc20[6];
		 id[6]=acc20[7];
		 id[7]=acc20[8];
		 id[8]=acc20[9];
		 id[9]=acc20[10];
		 id[10]=acc20[11];
		 id[11]=acc20[12];
		 id[12]=acc20[13];
		 id[13]=acc20[14];
		 id[14]=acc20[15];
		 id[15]=acc20[16];
		 id[16]=acc20[17];
		 id[17]=acc20[18];
		 id[18]=acc20[19];
		 id[19]=acc20[20];
		 
		 iccid[0]=acc20[21];
		 iccid[1]=acc20[22];
		 iccid[2]=acc20[23];
		 iccid[3]=acc20[24];
		 iccid[4]=acc20[25];
		 iccid[5]=acc20[26];
		 iccid[6]=acc20[27];
		 iccid[7]=acc20[28];
		 iccid[8]=acc20[29];
		 iccid[9]=acc20[30];
		 iccid[10]=acc20[31];
		 iccid[11]=acc20[32];
		 iccid[12]=acc20[33];
		 iccid[13]=acc20[34];
		 iccid[14]=acc20[35];
		 iccid[15]=acc20[36];
		 iccid[16]=acc20[37];
		 iccid[17]=acc20[38];
		 iccid[18]=acc20[39];
		 iccid[19]=acc20[40];
		 
		 
		 save=1;
		 
	 
	 __NOP();
	 }
	 
	 
	 
	 
		 
 }
		 
		 
#ifdef OS_TICKS_PER_SEC	 	//如果时钟节拍数定义了,说明要使用ucosII了.
	OSIntExit();  											 
#endif
} 











#endif	

