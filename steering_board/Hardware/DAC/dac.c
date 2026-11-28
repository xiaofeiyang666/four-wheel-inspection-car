#include "dac.h"

//定时器2通道2输入捕获配置
//arr：自动重装值
//psc：时钟预分频数
void TIM1_Cap_Init(u16 arr,u16 psc)
{		 
	RCC->APB2ENR|=1<<11;       //使能TIM1时钟
	RCC->APB2ENR|=1<<2;     //使能PORTA时钟
	
	RCC->APB2ENR|=1<<0;     //复用时钟使能     	
	RCC->APB1ENR|=1<<0;
	
	GPIOA->CRH&=0XFFFFFFF0;	//PA8 清除之前设置  
	GPIOA->CRH|=0X00000008;	//PA8 输入   

	  
 	TIM1->ARR=arr;  		//设定计数器自动重装值   
	TIM1->PSC=psc;  		//预分频器 

  TIM1->CCMR1|=1<<0;	//选择输入端 
 	TIM1->CCMR1|=0<<4; 	// 配置输入滤波器 不滤波
 	TIM1->CCMR1|=0<<2; 	//配置输入分频,不分频 
	
//	TIM1->CCMR1|=1<<8;	//选择输入端 
// 	TIM1->CCMR1|=0<<12; 	// 配置输入滤波器 不滤波
// 	TIM1->CCMR1|=0<<10; 	//配置输入分频,不分频 
	
//	TIM1->CCMR2|=1<<0;	//选择输入端 
// 	TIM1->CCMR2|=0<<4; 	// 配置输入滤波器 不滤波
// 	TIM1->CCMR2|=0<<2; 	//配置输入分频,不分频 
//	
//	TIM1->CCMR2|=1<<8;	//选择输入端 
// 	TIM1->CCMR2|=0<<12; 	// 配置输入滤波器 不滤波
// 	TIM1->CCMR2|=0<<10; 	//配置输入分频,不分频 
		
	TIM1->CCER|=0<<1; 	//上升沿捕获
	TIM1->CCER|=1<<0; 	//允许捕获计数器的值到捕获寄存器中
	
//	TIM1->CCER|=0<<5; 	//上升沿捕获
//	TIM1->CCER|=1<<4; 	//允许捕获计数器的值到捕获寄存器中

//	TIM1->CCER|=0<<9; 	//上升沿捕获
//	TIM1->CCER|=1<<8; 	//允许捕获计数器的值到捕获寄存器中

//	TIM1->CCER|=0<<13; 	//上升沿捕获
//	TIM1->CCER|=1<<12; 	//允许捕获计数器的值到捕获寄存器中	

	TIM1->DIER|=1<<1;   //允许捕获中断
//	TIM1->DIER|=1<<2;   //允许捕获中断
//	TIM1->DIER|=1<<3;   //允许捕获中断
//	TIM1->DIER|=1<<4;   //允许捕获中断
	
	TIM1->DIER|=1<<0;   //允许更新中断
	MY_NVIC_Init(0,2,TIM1_CC_IRQn,2);

	TIM1->CR1|=0x01;    //使能定时器   
}
u8 TIM1CH1_CAPTURE_STA = 0;	//通道1输入捕获标志，高两位做捕获标志，低6位做溢出标志		
u16 TIM1CH1_CAPTURE_UPVAL;
u16 TIM1CH1_CAPTURE_DOWNVAL;


u32 TIM1_T1;


int Value_CH1;

/**************************************************************************
函数功能:获取捕获值
**************************************************************************/
int Value_a=1500;
int Get_Value_CH1(void)//将脉宽转换为控制角度 设定脉宽固定为0.5-2.5毫秒  即Value_CH2值为500-2500
{ 
	
    if(Value_CH1>490 && Value_CH1<2510)//给一点余量
			{
			 Start_Flag=1;
 	     if(Value_CH1>490  && Value_CH1<=500 )Value_CH1=500;
 	     if(Value_CH1<2510 && Value_CH1>=2500 )Value_CH1=2500;
       Value_a = Value_CH1;
       Value_CH1=0;
			}	
	
		return Value_a;
}

/**************************************************************************
函数功能：接收中断
**************************************************************************/
void TIM1_CC_IRQHandler(void)
{
   	u16 tsr;
		tsr=TIM1->SR;

	if ((TIM1CH1_CAPTURE_STA & 0X80) == 0) 		//还未成功捕获	
	{ 
			     if(tsr&0x02)//捕获1发生捕获事件		
				{       TIM1->SR&=~(1<<1);//清除中断标志位 	 
								if (TIM1CH1_CAPTURE_STA & 0X40)		//捕获到一个下降沿
								{
										
									TIM1CH1_CAPTURE_DOWNVAL = TIM1->CCR1;//记录下此时的定时器计数值
									if (TIM1CH1_CAPTURE_DOWNVAL < TIM1CH1_CAPTURE_UPVAL)
									{
										TIM1_T1 = 65535;
									}
									else
									TIM1_T1 = 0;
									Value_CH1 = TIM1CH1_CAPTURE_DOWNVAL - TIM1CH1_CAPTURE_UPVAL
									+ TIM1_T1;		//得到总的高电平的时间
									TIM1CH1_CAPTURE_STA = 0;		//捕获标志位清零
									TIM1->CCER&=~(1<<1);			//CC1P=0 设置为上升沿捕获
								}
								else //发生捕获时间但不是下降沿，第一次捕获到上升沿，记录此时的定时器计数值
								{ 
									TIM1CH1_CAPTURE_UPVAL =TIM1->CCR1;		//获取上升沿数据
									TIM1CH1_CAPTURE_STA |= 0X40;		//标记已捕获到上升沿
									TIM1->CCER|=1<<1;			//CC1P=0 设置为下降沿捕获
								}
				}
	}	
TIM1->SR&=~(1<<0);//清除中断标志位	
}










































