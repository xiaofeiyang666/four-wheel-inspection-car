#include "usart.h"	  
//加入以下代码,支持printf函数,而不需要选择use MicroLIB	  
#if 1
#pragma import(__use_no_semihosting)             
//标准库需要的支持函数                 
struct __FILE 
{ 
	int handle; 
	/* Whatever you require here. If the only file you are using is */ 
	/* standard output using printf() for debugging, no file handling */ 
	/* is required. */ 
}; 
/* FILE is typedef’ d in stdio.h. */ 
FILE __stdout;       
//定义_sys_exit()以避免使用半主机模式    
int _sys_exit(int x) 
{ 
	x = x; 
	return 0;
} 
//重定义fputc函数 
int fputc(int ch, FILE *f)
{      

	while((USART1->SR&0X40)==0);
	USART1->DR = (u8) ch;      
  return ch;
}
#endif 

//******************************串口1******************************************//
/////////////////////////////////////////////////////////////////////////////////
//****************usart1发送一个字节************************************//
void usart1_send(u8 data)
{
	USART1->DR = data;
	while((USART1->SR&0x40)==0);	
}
//****************串口1初始化************************************//
void usart1_init(u32 pclk2,u32 bound)
{  	 
	float temp;
	u16 mantissa;
	u16 fraction;	   
	temp=(float)(pclk2*1000000)/(bound*16);//得到USARTDIV
	mantissa=temp;				 //得到整数部分
	fraction=(temp-mantissa)*16; //得到小数部分	 
    mantissa<<=4;
	mantissa+=fraction; 
	RCC->APB2ENR|=1<<2;   //使能PORTA口时钟  
	RCC->APB2ENR|=1<<14;  //使能串口时钟 
	GPIOA->CRH&=0XFFFFF00F;//IO状态设置
	GPIOA->CRH|=0X000008B0;//IO状态设置
	GPIOA->ODR|=1<<9;	  
	RCC->APB2RSTR|=1<<14;   //复位串口1
	RCC->APB2RSTR&=~(1<<14);//停止复位	   	   
	//波特率设置
 	USART1->BRR=mantissa; // 波特率设置	 
	USART1->CR1|=0X200C;  //1位停止,无校验位.
	USART1->CR1|=1<<8;    //PE中断使能
	USART1->CR1|=1<<5;    //接收缓冲区非空中断使能	    	
	MY_NVIC_Init(0,2,USART1_IRQn,2);//抢占优先级0,响应优先级2,组2
}
/*
串口通讯协议，基本与can通讯协议一样 ，发送与接收协议一样
	      send_buf[0]=0XAA;//帧头
				send_buf[1]=0;  //数据位 使能位 0/1 停止/启动
        send_buf[2]=0;	//数据位 当前角度低8位 （角度设置为short型分步发送）
				send_buf[3]=0;	//数据位 当前角度高8位 
			  send_buf[4]=0;  //数据位 预留
				send_buf[5]=0;	//数据位 预留 	
	  		send_buf[6]=0;  //校验位 send_buf[1]到send_buf[5]之和=send_buf[6]
				send_buf[7]=0xAF;//帧尾
*/
//****************************函数功能：串口1接收中断***************************************//
u8 data1_top[10];
u8 send_buf[10];
u8 Num=0;									
u8 Sum=0;	
int USART1_IRQHandler(void)
{	
	if(USART1->SR&(1<<5))//接收到数据
	{	      	
   					data1_top[Num] = USART1->DR;//读取数据
	switch(Num)
			{
				case 0:
					if(data1_top[0]==0XAA)//读到帧头数据
					{Num++;}//下一个字节数据
					   break;			
			  case 1:case 2:case 3:
				case 4:case 5:case 6:
				{Num++;}//下一个字节数据
					   break;
				case 7:
          if(data1_top[7]==0XAF) 
					{FLAG_USART=1;}							
					break;				
				default:
					break;				
			}	     
  }
return 0;	
}











