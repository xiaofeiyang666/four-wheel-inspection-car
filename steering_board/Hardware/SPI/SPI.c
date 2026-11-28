#include "SPI.h"
//SPI口初始化
//这里针是对SPI1的初始化
void SPI1_Init(void)
{

	
	RCC->APB2ENR|=1<<2;       //PORTA时钟使能 
	
	RCC->APB2ENR|=1<<12;      //SPI1时钟使能 
		   
	//这里只针对SPI口初始化
	GPIOA->CRL&=0X0000FFFF; 
	GPIOA->CRL|=0XBBB30000;//PA5.6.7复用 	 pa4 推挽输出   
	
	GPIOA->ODR|=0X7<<5;    //PA5.6.7上拉
		
	SPI1->CR1|=0<<10;//全双工模式	
	SPI1->CR1|=1<<9; //软件nss管理
	SPI1->CR1|=1<<8;  

	SPI1->CR1|=1<<2; //SPI主机
	SPI1->CR1|=1<<11;//16bit数据格式	
	SPI1->CR1|=0<<1; //空闲模式下SCK为1 CPOL=1
	SPI1->CR1|=1<<0; //数据采样从第二个时间边沿开始,CPHA=1  
	SPI1->CR1|=7<<3; //Fsck=Fcpu/256
	SPI1->CR1|=0<<7; //MSBfirst   
	SPI1->CR1|=1<<6; //SPI设备使能
	SPIx_ReadWriteByte(0xff);//启动传输(主要作用：维持MOSI为高)		 
}  

uint16_t SPIx_ReadWriteByte(uint16_t byte)
{
	uint16_t retry = 0;
	while( (SPI1->SR&1<<1) == 0 )//发送缓冲区非空
	{
		if( ++retry > 220 )
			return 0;//延迟一段时间后返回
	}
	SPI1->DR = byte;     //发送数据
	
	retry = 0;
	while( (SPI1->SR&1<<0) == 0 ) //接收缓冲区为空
	{
		if( ++retry > 220 )
			return 0;//延迟一段时间后返回
	}
	return SPI1->DR;          //读一下缓冲区，清标志
}
 
/******************************************
*******************************************
*******************************************

MOTOR A

*******************************************
*******************************************
*******************************************/
uint16_t ReadValue1(uint16_t u16RegValue) //3线SPI实际通讯跟4线一样，只是需要修改一下MOSI的方向
{
	uint16_t u16Data;
 
	SPI_CS1=0;
	
	SPIx_ReadWriteByte(u16RegValue);
  SPI_TX_OFF;
	
	//发送 0xFFFF 是无用的，可能是为了有时钟
	u16Data = ( SPIx_ReadWriteByte(0xffff) & 0x7FFF );//0x12/0xff*100k

	SPI_CS1=1;
  SPI_TX_ON;
	
	return(u16Data);
}

//得到角速度
short ReadSpeed1(void)
{
	u16 Data;
	short Data_;
   Data=ReadValue1(READ_SPEED_VALUE);	
  if(Data&0x4000)	Data_=(Data-32768);
	else Data_=Data;
	return Data_;
	
//	short Data;

//   Data=(short)(ReadValue1(READ_SPEED_VALUE)<<1)>>1;	//

//	return Data;	
}
float Conversion_Speed1(void)
{
	float Speed;
	Speed=((float)(ReadSpeed1()*360)/65535)/(2*0.0000213);//单位°/s;
	return (Speed/360.0);//返回每秒的转数  	
}
//得到 0~359 度
float ReadAngle1(void)
{
float angleA; 	
u16 angleB; 		
  angleA =	(ReadValue1(READ_ANGLE_VALUE)<<1)/65536.0f * 360;
	angleB =  (u16)(angleA*100);
  angleA = angleB/100.f;	//处理一下，保留2位小数
	return angleA ;
}

