#include "gps.h"
#include "string.h"	
#include <stdlib.h>

//////////////////////////////////////////////////////////////////////////////////	 
//本程序只供学习使用，未经作者许可，不得用于其它任何用途
//ALIENTEK战舰STM32开发板
//LED驱动代码	   
//正点原子@ALIENTEK
//技术论坛:www.openedv.com
//修改日期:2012/9/2
//版本：V1.0
//版权所有，盗版必究。
//Copyright(C) 广州市星翼电子科技有限公司 2009-2019
//All rights reserved									  
////////////////////////////////////////////////////////////////////////////////// 	   
u8 acc[101];

u8 readadd;

char *pst;
 
u8 pp=0;
u8 ff=0;
u8 qq=0;
u8 commanumber=0;

u16   number_$=0;
u8    valid[]={"             "};
float weidunumber=4.56;
float jingdunumber=7.89;

char    weidu[]={"             "};
char jingdu[]={"             "};


//初始化PB5和PE5为输出口.并使能这两个口的时钟		    
//LED IO初始化
void GPS_Init(void)
{
 
	
	
}

		
//	$GNGGA,[utc_time],[ weidu],[ NS],[ jingdu],[ EW],[state],[num],[hdop],[haiba_gao],[gao_danwei],[tuoqiu],[chafen_time],[chafen_id],[jiaoyan],[tagid],[power],[信号强度],[保留1],[保留2],[保留3]

//数据示例：



//$GNGGA,045449.000,3951.764319,N,11615.386554,E,2,19,0.70,57.726,M,-9.89,M,11,0000*69,1872,2d,19,0,0,0



//*字段说明：



//*1.$GNGGA;//包头



//*2.utc_time;//字段1：UTC 时间，hhmmss.sss，时分秒格式



//*3.weidu;//字段2：纬度ddmm.mmmm，度分格式（前导位数不足则补0）



//*4.NS;//字段3：纬度N（北纬）或S（南纬）



//*5.jingdu;//字段4：经度dddmm.mmmm，度分格式（前导位数不足则补0）



//*6.EW;//字段5：经度E（东经）或W（西经）



//*7.state;//字段6：定位质量GPS状态，0.初始化,1.单点定位,2.码差分,3.无效PPS,4.固定解,5.浮点解, 6.正在估算, 7.人工输入固定值,8.模拟模式,9.WAAS差分



//*8.num;//字段7：正在使用的卫星数量（00 - 12）（前导位数不足则补0）



//*9.hdop;//字段8：HDOP水平精度因子（0.5 - 99.9）



//*10.haiba_gao;//字段9：天线距离海平面高度（-9999.9 - 99999.9）



//*11.gao_danwei;//字段10：高度单位M表示米



//*12.tuoqiu;//字段11：地球椭球面相对大地水准面的高度



//*13.chafen_time;//字段12：差分时间（从最近一次接收到差分信号开始的秒数，如果不是差分定位将为空）



//*14.chafen_id;//字段13：差分站ID号0000 - 1023（前导位数不足则补0，如果不是差分定位将为空）



//*15.jiaoyan;//字段14：校验值



//*16.tagid;//字段15,：设备id,低位在前高位在后HEX格式



//*17.power;//字段16；电量，HEX格式，0~100



//*18.卫星信号强度



//*19.保留位1



//*20.保留位2



//*21.保留位3
			
			


 
void GPS_READ(void)
{
     pst=strstr((const char *)acc,"$GNGGA");		//查找对应字符串
		 if(pst) //搜索成功
			{
				
//$GNGGA,045449.000,3951.764319,N,11615.386554,E,2,19,0.70,57.726,M,-9.89,M,11,0000*69,1872,2d,19,0,0,0
//$GNGGA,[utc_time],[ weidu],[ NS],[ jingdu],[ EW],[state],[num],[hdop],[haiba_gao],[gao_danwei],[tuoqiu],[chafen_time],[chafen_id],[jiaoyan],[tagid],[power],[信号强度],[保留1],[保留2],[保留3]

				commanumber=0;  //
				pp=0;ff=0;qq=0;
				  //readadd  接受到的长度数据
				 for(number_$=0;number_$<readadd;number_$++)   //数据前导//数据前导
				{
					
					//解析地址
				 if(acc[number_$]==',')  commanumber++;
				
				if(commanumber==2&&ff<10&&acc[number_$]!=',')   //寻到第二个 纬度
				{weidu[ff]=acc[number_$]; ff++; }
				
				
				if(commanumber==4&&qq<10&&acc[number_$]!=',')   //寻到第四个
				{jingdu[qq]=acc[number_$]; qq++; }
				
		  	}
				
				
				
					 weidunumber=strtof(weidu,NULL);
					 jingdunumber=strtof(jingdu,NULL);
				
				
				
				
			}	
				
	
	
}


