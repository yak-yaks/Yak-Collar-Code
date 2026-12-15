#include "sht45.h" 
#include "delay.h"
//////////////////////////////////////////////////////////////////////////////////	 
//本程序只供学习使用，未经作者许可，不得用于其它任何用途
//ALIENTEK战舰STM32开发板
//24CXX驱动 代码(适合24C01~24C16,24C32~256未经过测试!有待验证!)		   
//正点原子@ALIENTEK
//技术论坛:www.openedv.com
//修改日期:2012/9/9
//版本：V1.0
//版权所有，盗版必究。
//Copyright(C) 广州市星翼电子科技有限公司 2009-2019
//All rights reserved									  
//////////////////////////////////////////////////////////////////////////////////


//初始化IIC
void SHT45_IIC_Init(void)
{					     
	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(	RCC_APB2Periph_GPIOB|RCC_APB2Periph_AFIO, ENABLE );	//使能GPIOB时钟
	GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable,ENABLE);//要先开时钟，再重映射
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4|GPIO_Pin_5;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD ;   //推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	GPIO_SetBits(GPIOB,GPIO_Pin_4|GPIO_Pin_5); 	//PB6,PB7 输出高
}


//初始化IIC接口
void SHT45_Init(void)
{
	SHT45_IIC_Init();
}


//产生IIC起始信号
void SHT45_IIC_Start(void)
{
	SHT_SDA_OUT();     //sda线输出
	SHT_IIC_SDA=1;	  	  
	SHT_IIC_SCL=1;
	delay_us(4);
 	SHT_IIC_SDA=0;//START:when CLK is high,DATA change form high to low 
	delay_us(4);
	SHT_IIC_SCL=0;//钳住I2C总线，准备发送或接收数据 
}	  
//产生IIC停止信号
void SHT45_IIC_Stop(void)
{
	SHT_SDA_OUT();//sda线输出
	SHT_IIC_SCL=0;
	SHT_IIC_SDA=0;//STOP:when CLK is high DATA change form low to high
 	delay_us(4);
	SHT_IIC_SCL=1; 
	delay_us(4);/////////////////////////
	SHT_IIC_SDA=1;//发送I2C总线结束信号
	delay_us(4);							   	
}
//等待应答信号到来
//返回值：1，接收应答失败
//        0，接收应答成功
u8 SHT45_IIC_Wait_Ack(void)
{
	u8 ucErrTime=0;
	SHT_SDA_IN();      //SDA设置为输入  
	SHT_IIC_SDA=1;delay_us(1);	   
	SHT_IIC_SCL=1;delay_us(1);	 
	while(SHT_READ_SDA)
	{	delay_us(1);
		ucErrTime++;
		if(ucErrTime>250)
		{
			SHT45_IIC_Stop();
			return 1;
		}
	}
	SHT_IIC_SCL=0;//时钟输出0 	   
	return 0;  
} 
//产生ACK应答
void SHT45_IIC_Ack(void)
{
	SHT_IIC_SCL=0;
	SHT_SDA_OUT();
	SHT_IIC_SDA=0;
	delay_us(2);
	SHT_IIC_SCL=1;
	delay_us(2);
	SHT_IIC_SCL=0;
}
//不产生ACK应答		    
void SHT45_IIC_NAck(void)
{
	SHT_IIC_SCL=0;
	SHT_SDA_OUT();
	SHT_IIC_SDA=1;
	delay_us(2);
	SHT_IIC_SCL=1;
	delay_us(2);
	SHT_IIC_SCL=0;
}					 				     
//IIC发送一个字节
//返回从机有无应答
//1，有应答
//0，无应答			  
void SHT45_IIC_Send_Byte(u8 txd)
{                        
    u8 t;   
	  SHT_SDA_OUT(); 	    
    SHT_IIC_SCL=0;//拉低时钟开始数据传输
    for(t=0;t<8;t++)
    {              
        //SHT_IIC_SDA=(txd&0x80)>>7;
		if((txd&0x80)>>7)
			SHT_IIC_SDA=1;
		else
			SHT_IIC_SDA=0;
		txd<<=1; 	  
		delay_us(2);   //对TEA5767这三个延时都是必须的
		SHT_IIC_SCL=1;
		delay_us(2); 
		SHT_IIC_SCL=0;	
		delay_us(2);
    }	 
} 	    
//读1个字节，ack=1时，发送ACK，ack=0，发送nACK   
u8 SHT45_IIC_Read_Byte(unsigned char ack)
{
	unsigned char i,receive=0;
	SHT_SDA_IN();//SDA设置为输入
    for(i=0;i<8;i++ )
	{
        SHT_IIC_SCL=0; 
        delay_us(2);
		    SHT_IIC_SCL=1;
        receive<<=1;
        if(SHT_READ_SDA)receive++;   
		delay_us(1); 
    }					 
    if (!ack)
        SHT45_IIC_NAck();//发送nACK
    else
        SHT45_IIC_Ack(); //发送ACK   
    return receive;
}
extern u8 readdate[6];





  uint8_t crc8(uint8_t *data, int len) 
	
{
  /*
   *
   * CRC-8 formula from page 14 of SHT spec pdf
   *
   * Test data 0xBE, 0xEF should yield 0x92
   *
   * Initialization data 0xFF
   * Polynomial 0x31 (x8 + x5 +x4 +1)
   * Final XOR 0x00
   */

//  uint8_t POLYNOMIAL(0x31);
//  uint8_t crc(0xFF);
 uint8_t POLYNOMIAL=0x31;
  uint8_t crc=0xFF;
	
int i=0,j=0;

  for ( j = len; j; --j) {
    crc ^= *data++;

    for ( i = 8; i; --i) {
      crc = (crc & 0x80) ? (crc << 1) ^ POLYNOMIAL : (crc << 1);
    }
  }
  return crc;
}

float  t_ticks;
float rh_ticks;
float temperature;
float humidity;


typedef struct 
{
	unsigned int address;	   //地址 
	float price;      //值
	
	
	
}typFNT_modbus_float; 




typedef struct 
{
	unsigned int address;	   //地址 
	unsigned int price;      //值
	
	
	
}typFNT_modbus_u16; 
	



extern typFNT_modbus_float uptemperature;
extern typFNT_modbus_float uphumidity;




extern typFNT_modbus_u16 check01; 
extern typFNT_modbus_u16 check02; 








void READ_SHT45(void)  //读取
{
u8 readack=0;
u8 ss=0;	
	
	
SHT45_IIC_Start();
SHT45_IIC_Send_Byte(0x44<<1);
	
readack=SHT45_IIC_Wait_Ack(); //读取从机应答
	
SHT45_IIC_Send_Byte(0xfd);
readack=SHT45_IIC_Wait_Ack(); //读取从机应答
SHT45_IIC_Stop();	
	
delay_ms(100);   //等待测量


SHT45_IIC_Start();	
SHT45_IIC_Send_Byte(((0x44<<1)+1));	  //读取
readack=SHT45_IIC_Wait_Ack(); //读取从机应答
	
readdate[0]=SHT45_IIC_Read_Byte(1);
readdate[1]=SHT45_IIC_Read_Byte(1);	
readdate[2]=SHT45_IIC_Read_Byte(1);	

readdate[3]=SHT45_IIC_Read_Byte(1);	
readdate[4]=SHT45_IIC_Read_Byte(1);

readdate[5]=SHT45_IIC_Read_Byte(0);


ss=crc8(readdate,2);


if(ss!=readdate[2]) check01.price=1;  else   check01.price=0;






   t_ticks = (uint16_t)readdate[0] * 256 + (uint16_t)readdate[1];
   rh_ticks = (uint16_t)readdate[3] * 256 + (uint16_t)readdate[4];
   temperature = -45 + 175 * t_ticks / 65535;
    humidity = -6 + 125 * rh_ticks / 65535;
uptemperature.price=temperature;
uphumidity.price=humidity;



readdate[0]=readdate[3];
readdate[1]=readdate[4];
ss=crc8(readdate,2);

if(ss!=readdate[5]) check02.price=1;  else   check02.price=0;




SHT45_IIC_Stop();	
__NOP();
}









