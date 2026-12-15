#include "sys.h"

void Writerom(void)   //
{
	
	u8 romadress=0;
	



//	
//	TEXT_Buffer[0]=Target_position/256/256/256%256;
//	TEXT_Buffer[1]=Target_position/256/256%256;
//	TEXT_Buffer[2]=Target_position/256%256;
//	TEXT_Buffer[3]=Target_position%256;
//	
//	AT24CXX_Write(romadress,(u8*)TEXT_Buffer,4);  romadress=romadress+4;
	
   TEXT_Buffer[0]=id[0];
   TEXT_Buffer[1]=id[1];
	 TEXT_Buffer[2]=id[2];
   TEXT_Buffer[3]=id[3];
	 TEXT_Buffer[4]=id[4];
   TEXT_Buffer[5]=id[5];
	 TEXT_Buffer[6]=id[6];
   TEXT_Buffer[7]=id[7];
	 TEXT_Buffer[8]=id[8];
   TEXT_Buffer[9]=id[9];
	 TEXT_Buffer[10]=id[10];
   TEXT_Buffer[11]=id[11];
   TEXT_Buffer[12]=id[12];
   TEXT_Buffer[13]=id[13];
	 TEXT_Buffer[14]=id[14];
   TEXT_Buffer[15]=id[15];
	 TEXT_Buffer[16]=id[16];
   TEXT_Buffer[17]=id[17];
	 TEXT_Buffer[18]=id[18];
   TEXT_Buffer[19]=id[19];
	
	
	
	TEXT_Buffer[20]=iccid[0]; 
	TEXT_Buffer[21]=iccid[1];  
	TEXT_Buffer[22]=iccid[2]; 
	TEXT_Buffer[23]=iccid[3];  
	TEXT_Buffer[24]=iccid[4];  
	TEXT_Buffer[25]=iccid[5];  
	TEXT_Buffer[26]=iccid[6];  
	TEXT_Buffer[27]=iccid[7];  
	TEXT_Buffer[28]=iccid[8];  
	TEXT_Buffer[29]=iccid[9];  
  TEXT_Buffer[30]=iccid[10];  
	TEXT_Buffer[31]=iccid[11];  
	TEXT_Buffer[32]=iccid[12];  
	TEXT_Buffer[33]=iccid[13];  
	TEXT_Buffer[34]=iccid[14];  
	TEXT_Buffer[35]=iccid[15];  
	TEXT_Buffer[36]=iccid[16];  
	TEXT_Buffer[37]=iccid[17];  
	TEXT_Buffer[38]=iccid[18];  
	TEXT_Buffer[39]=iccid[19];  
	
	
	AT24CXX_Write(romadress,(u8*)TEXT_Buffer,40);  romadress=romadress+40;
	
	__NOP();
	

}





void savevolumerom(void)   //保存实时流量
{
	
	u8 romadress=0;

	//u32 totalinjectionvolume=0;    //总注射量
	
	//u32  overflowNumber=0;    //累计溢出次数
	
	
	
	//AT24CXX_Write(romadress,(u8*)TEXT_Buffer,5);
	

}






void readrom(void)   //
{
	
	u8 romadress=0;
	
	
    AT24CXX_Read(romadress,TEXT_Buffer,40);
	
	   id[0]=TEXT_Buffer[0];
	   id[1]=TEXT_Buffer[1];
	   id[2]=TEXT_Buffer[2];
	   id[3]=TEXT_Buffer[3];
	   id[4]=TEXT_Buffer[4];
	   id[5]=TEXT_Buffer[5];
	   id[6]=TEXT_Buffer[6];
	   id[7]=TEXT_Buffer[7];
	   id[8]=TEXT_Buffer[8];
	   id[9]=TEXT_Buffer[9];
	   id[10]=TEXT_Buffer[10];
	   id[11]=TEXT_Buffer[11];
	   id[12]=TEXT_Buffer[12];
	   id[13]=TEXT_Buffer[13];
	   id[14]=TEXT_Buffer[14];
	   id[15]=TEXT_Buffer[15];
	   id[16]=TEXT_Buffer[16];
	   id[17]=TEXT_Buffer[17];
	   id[18]=TEXT_Buffer[18];
	   id[19]=TEXT_Buffer[19];
	
	   iccid[0]=TEXT_Buffer[20];  
	   iccid[1]=TEXT_Buffer[21];  
		 iccid[2]=TEXT_Buffer[22];  
		 iccid[3]=TEXT_Buffer[23];  
		 iccid[4]=TEXT_Buffer[24];  
	   iccid[5]=TEXT_Buffer[25];  
	   iccid[6]=TEXT_Buffer[26];  
		 iccid[7]=TEXT_Buffer[27];  
		 iccid[8]=TEXT_Buffer[28];  
		 iccid[9]=TEXT_Buffer[29];  
	   iccid[10]=TEXT_Buffer[30];  
	   iccid[11]=TEXT_Buffer[31];  
		 iccid[12]=TEXT_Buffer[32];  
		 iccid[13]=TEXT_Buffer[33];  
		 iccid[14]=TEXT_Buffer[34];  
	   iccid[15]=TEXT_Buffer[35];  
	   iccid[16]=TEXT_Buffer[36];  
		 iccid[17]=TEXT_Buffer[37];  
		 iccid[18]=TEXT_Buffer[38];  
		 iccid[19]=TEXT_Buffer[39];  
	
	
	
//		 Target_position=datatemp[0]*256*256*256+datatemp[1]*256*256+datatemp[2]*256+datatemp[3];
//		 romadress=romadress+4;
	
		 
		 
		 
	__NOP();
		
	

}









