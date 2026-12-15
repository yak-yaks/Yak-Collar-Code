#ifndef __sht45_H
#define __sht45_H
//#include "myiic.h"   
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


 
#define SHT_SDA_IN()  {GPIOB->CRL&=0XFFF0FffF;GPIOB->CRL|=(u32)8<<16;}
#define SHT_SDA_OUT() {GPIOB->CRL&=0XFFF0FffF;GPIOB->CRL|=(u32)3<<16;}

//IO操作函数	 
#define SHT_IIC_SCL    PBout(5) //SCL
#define SHT_IIC_SDA    PBout(4) //SDA	 
#define SHT_READ_SDA   PBin(4)  //输入SDA


void SHT45_IIC_Init(void);
void READ_SHT45(void);  //读取
#endif
















