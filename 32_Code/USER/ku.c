#include "led.h"
#include "delay.h"
#include "sys.h"

u8 can=0;

u8 diaNum=0;  //���ַ��ױ��?

u8 diaNum32=0;  //32���ַ��ױ��?


u8 TEXT_Buffer[100];

u8 datatemp[100];

u16 speed=0;


typedef struct 
{
	unsigned int address;	   //��ַ 
	unsigned int price;      //ֵ
	
	
	
}typFNT_modbus_u16; 
	






typedef struct 
{
	unsigned int address;	   //��ַ 
	float price;      //ֵ
	
	
	
}typFNT_modbus_float; 


typedef struct 
{
	unsigned int address;	   //��ַ 
	unsigned int price;      //ֵ
	
	
	
}typFNT_modbus_u32; 
	

typedef struct 
{
	short int address;	   //��ַ 
	short int price;      //ֵ
	
	
	
}typFNT_modbus_short_int; 


u8 readdate[6];

typFNT_modbus_float uptemperature;
typFNT_modbus_float uphumidity;


typFNT_modbus_u16 check01; 
typFNT_modbus_u16 check02; 

unsigned int read=0;

unsigned int read01=0;
unsigned int read02=0;
unsigned int read03=0;

unsigned int read04=0;
unsigned int read05=0;
unsigned int read06=0;



u16 bmp_t01=0;
u16 bmp_t02=0;
u16 bmp_t03=0;

u16 bmp_P01=0;
u16 bmp_P02=0;
u16 bmp_P03=0;
u16 bmp_P04=0;
u16 bmp_P05=0;
u16 bmp_P06=0;
u16 bmp_P07=0;
u16 bmp_P08=0;
u16 bmp_P09=0;

u32 temp_adc=0;
u32 ms_adc=0;

int BMP_T;

double tem;
double pa;


typFNT_modbus_float co2uptemperature;
typFNT_modbus_float co2uphumidity;


typFNT_modbus_u16 co2_calibration;       //��ȡ�ر�У׼   666 ����У׼  777�ر�У׼
typFNT_modbus_u16 co2_offcalibration;    //�趨У׼ģʽ   222����У׼   333�ر�У׼

uint16_t CO2 = 0; //ppm
typFNT_modbus_u16 co2erro01;

float scd_temperature = 0; //���϶�
float scd_humidity = 0; //ʪ�� �ٷֱ�

uint8_t error = 0;
u16 lusaddtime=0;  //200ms
typFNT_modbus_float luxup;
extern float lux;


u8  modbussenddata[1000];    //���ݺϳ�  

char buf[50];

u8  id[20];            //ID
u16 affess_add=0;

float Dew=0;
float HumiRate=0;
float factor=0;

u16 number_modbus=0;

u8 read_address_4g=0;
u8 modbus_H=0;
u8 modbus_L=0;
u16 read_modbus_4G=0;
u8 read_modbus_EN=0;

u16 up_time=0; 

u16 OVER_up_time=0; 

u8 texr=0;

u8 save=0; 

u8 read_spa06_0003[20];

u8  iccid[20];         //iccid

u8 overtime_link=5;


u16 maxtime=0;   //�������ʱ��?

u32 step_bu=0;

u32 heart=0;

u8 TIME_SET=1;   //�������ʱ��?


