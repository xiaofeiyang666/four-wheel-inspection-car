#include "sys.h"
/*********************************************
作者：星洛智能
淘宝店铺：http://shop180997663.taobao.com/
*********************************************/
void Key(void);
int TIM1_UP_IRQHandler(void);
void Set_Pwm(int motor_a);
float Position_Control(float encoder,float target);

u16 go_to=10000;
u8 Write_flag=0;
u8 MID_flag;
u8 delay_flag;
u8 delay_cycle;
u8 Start_Flag;
u8 Start_Flag_re=1;u8 Start_Flag_po=1;

u16 Count_A,Count_B;
u8 FLAG_USART;
u16 Break_USART;
u8 FLAG_CAN;
u8 FLAG_mode=0;

int Voltage;
int count_sum,count_size;
u8 Angle_critical;
float Angle;
float Angle_start;
float Angle_root;
float Angle_Over;
float Angle_return;
float Angle_MID;
short Angle_save;
float Angle_range;
float Angle_target;
float last_Angle_target;
float last_Angle;
float error_Angle; //编码器读数
float ZERO_Angle; //
float Control_angle;
int Motor_A; //电机的PWM参数
int Last_Motor_A;

float adc_2,adc_3;
float Position_KP ,Position_KI ,Position_KD;
float last_t,error_t;
				 
u16 CAN_ID=0X121;
u16 ID_and;
u8 Check_24c;
u8 read_24c;
u8 time_count;
void TIM2_Init(u16 arr,u16 psc)  //
{  
	RCC->APB1ENR|=1<<0;     //TIM2时钟使能  
 	TIM2->ARR=arr;      //设定计数器自动重装值   
	TIM2->PSC=psc;      //预分频器分频
	TIM2->DIER|=1<<0;   //允许更新中断				
	TIM2->DIER|=1<<6;   //允许触发中断	   
	TIM2->CR1|=0x01;    //使能定时器
	MY_NVIC_Init(1,1,TIM2_IRQn,2);
}     
int main(void)
{ 
Stm32_Clock_Init(9);               //系统时钟设置
	delay_init(72);                    //延时初始化
	JTAG_Set(JTAG_SWD_DISABLE);        //关闭JTAG接口
	JTAG_Set(SWD_ENABLE);              //打开SWD接口 可以利用主板的SWD接口调试

	Adc_Init();                        //adc初始化	
	
  while(go_to){delay_us(1);Voltage = Get_battery_voltage();if(Voltage>1100)go_to--;}//电压采样累计	
	
	delay_ms(50);                      //延时		
	KEY_Init();                        //拨码输入检测引脚初始化
	LED_Init();                        //初始化与 LED 连接的硬件接口
	usart1_init(72,115200);            //串口1初始化 波特率115200
	delay_ms(50);                      //延时	
	
  Dma_Init(1,DMA1_Channel4,(u32)&USART1->DR,(u32)send_buf,8);//初始化DMA1：(通道4，数据源send_buf[]，传输目标：外设地址 &USART1->DR	，传输数据量),非循环模式	 
	USART1->CR3|=1<<7;                 //串口1DMA中断使能
 	Dma_Enable(DMA1_Channel4,8);       //DMA搬运使能，(通道4 ,传输数据量)
	delay_ms(50);                      //延时
	
  Motor_PWM_Init(7199,0);	           //PWM初始化
	delay_ms(50);                      //延时
		
 
  SPI1_Init();                       //SPI初始化
	delay_ms(50);                      //延时		
  AT24CXX_Init();                    //24C初始化	
	delay_ms(500);                     //延时	
	
	for(u8 i=0;i<100;i++){
			Angle_root = ReadAngle1();//接收原始角度 
      last_Angle = Angle_root;
		
				 adc_3 = Get_Adc(3)/10.f;
				 last_t = adc_3;
		 delay_ms(1);                     //延时
		}	
		
	Check_24c = AT24CXX_Check();
	
	Angle_MID = (float)((short)(AT24CXX_ReadOneByte(1)<<8) + AT24CXX_ReadOneByte(2))/100.F/0.5F;
		
	Control_angle = Angle_root - Angle_MID ;
		
	/*设置PID参数*/
  Position_KP=1800 ;                 
	Position_KI=0.5f ;
	Position_KD=1100 ;
		
	ID_and = 8*ID4 + 4*ID3 +2*ID2 + 1*ID1; //4个拨钮一共2*2*2*2=16种组合， 简化一下
	CAN_ID = 0X130 - ID_and;
		
	CAN1_Mode_Init(1,2,3,6,0);         //CAN初始化	
	delay_ms(50);                      //延时
		
	

	delay_ms(50);                      //延时		
	TIM2_Init(49,7199);                //定时器1 ，5毫秒中断
		
	delay_ms(50);                      //延时
	while(1)
		{	                 
			
			if(Break_USART>300){//没有使用串口协议进行通讯时允许使用串口打印
		     printf("Angle_root=%.2F\n",Angle_root);		//串口1 打印原始角度						
		     printf("Angle=%.2F\n",Angle);		//串口1 打印最终角度		
			   printf("Angle_target=%.2F\n",Angle_target);		//串口1 打印目标角度
			   printf("Angle_MID=%.2F\n",Angle_MID);		//串口1 打印零点角度
			   printf("Angle_save=%d\n",Angle_save);		//串口1 打印需要保存的零点角度
			   printf("Angle_return=%.2F\n",Angle_return);		//串口1 打印通过can返回的角度					
		     printf("CAN_ID=%d\n",CAN_ID);		//串口1 打印当前设备ID
		     printf("read_24c=%d\n",read_24c);		//串口1 AT24C设备是否检测正常，0正常					
		     printf("Voltage=%.1FV\n",(float)Voltage/100);		//串口1 打印当前电压				
				}		
			  delay_flag=1;	     //内循环标志1，进入内循环
				while(delay_flag); //进入内循环等待中断函数中将标志 delay_flag赋值为0，然后即可退出内循环			
		} 
}
/*********************************************
作者：星洛智能
淘宝店铺：http://shop180997663.taobao.com/
*********************************************/
int TIM2_IRQHandler(void)  
{     
	if(TIM2->SR&0X0001)
	{     
		TIM2->SR&=~(1<<0);      //清除定时器2中断标志位
	
		Angle_root = ReadAngle1();//接收原始角度 
    error_Angle = Angle_root - last_Angle;//与上一个角度的差值
		last_Angle = Angle_root;//保存当前角度作为上一个角度
	
		if(error_Angle>+200)Angle_Over -=360; //输出轴极限转速低于90转/分钟 每5毫秒最大转角低于2.7° =90/60/200 *360 
		if(error_Angle<-200)Angle_Over +=360; //则理论上若出现前后差值绝对值大于2.7，小于359-2.7=356.3的，都可以视为是经过临界点，但是为了更加严谨，将差值判断取值到200，可以使误判率降到接近0
		Angle = Angle_Over + Angle_root;//得出最终角度 //若断电，则之前累积的超过360°或低于0°的角度会清除，上电后角度会初始化为当前检测的角度
    Angle_return = 	Angle - Angle_MID;		
	
	
		/*处理接收到的指令，根据先后顺序，优先级最高的放在最后，即 CAN通讯 > 串口通讯 > 脉宽控制*/
    if(MID_flag==0){ 

      CAN1_Receive_data();//can 处理接收的数据			
		  CAN1_SEND_data(Angle_return);//can 发送数据

			if(Control_angle>+32400)Control_angle=+32400;	//重置圈数
			if(Control_angle<-32400)Control_angle=-32400;	//重置圈数								
				Angle_target = Control_angle + Angle_MID;				
      last_Angle_target =	Angle_target;	
      if(Break_USART<600)Break_USART++;				
		}
		 


		if(Start_Flag==1)Motor_A = Position_Control(Angle,Angle_target);
		else Position_Control(0,0); 
		
		     if((Motor_A - Last_Motor_A) >+500) Motor_A=Last_Motor_A+500;//单次PWM改变量限制
		else if((Motor_A - Last_Motor_A) <-500) Motor_A=Last_Motor_A-500;//单次PWM改变量限制
		   Last_Motor_A = Motor_A;
		
		if(Motor_A>+7100)Motor_A=+7100;//PWM限幅
	  if(Motor_A<-7100)Motor_A=-7100;//PWM限幅

   /*电压低于某些异常值时，停止电机，只在3S和6S电池情况下有效*/
         if(Voltage<900&&Voltage>0)Count_B++;
    else if(Voltage<1900&&Voltage>1360)Count_B++;	 
	  else Count_B=0;
	  if(Count_B>800)Start_Flag=0;	
	static u16 time_po=0;	
		if(abs(Motor_A)>=+7000 && fabs(error_Angle)<0.02)time_po++;//
		else time_po=0;
		if(time_po>150)Start_Flag_po=0;//	
		
	  if(Start_Flag==1&&Start_Flag_re==1&&Start_Flag_po==1)EN=1,Set_Pwm(-Motor_A);
    else EN=0,Set_Pwm(0),Motor_A=0; 
	


		//单击一次按键进行中值修改 ，此时外部不能控制角度
    if(MID_flag==1)
	      {
				 Led_Flash(1);
				//↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓旋钮调整零点↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓
//				 Start_Flag=1;
//				 adc_3 = Get_Adc(3)/10.f;
//				 error_t += adc_3 - last_t;
//				 last_t = adc_3;
//		     Angle_target  = error_t + last_Angle_target ;//可调变阻器，作中值修改 Angle_MID 范围0-360
				//↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑旋钮调整零点↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑	

				//↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓手动调整零点↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓↓
				 Start_Flag_re=0;
//				 Angle_target = 180;//每个舵机设置初始零点为180°					
				//↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑手动调整零点↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑↑						
        }	
		//修改完成后再单击一次按键即可保存		
    if(MID_flag==2){Start_Flag=0;Start_Flag_re=1;
			            //Angle_save = 18000;//每个舵机设置初始零点为180°			
			              Angle_save = (short)(Angle_root*0.5F*100.F);
			              AT24CXX_WriteOneByte(1, Angle_save>>8);//当前原始角度为中值
			              AT24CXX_WriteOneByte(2, Angle_save>>0);//当前原始角度为中值			
			              Angle_MID = (float)((short)(AT24CXX_ReadOneByte(1)<<8) + AT24CXX_ReadOneByte(2))/100.F;
		                MID_flag=0;}	
		

										
//************************************其它**************************************************//			
    count_sum+=Get_battery_voltage();//电压采样累计
	  count_size++;
		if(count_size==1) Voltage=count_sum/count_size,count_sum=0,count_size=0;//求平均电压 
										
    if(Check_24c==0&&MID_flag==0){
	      if( Voltage<2250)Led_Flash(20);//电量低时快速闪烁
	      else Led_Flash(100);//led闪烁
	  }

    Key();			
		if(delay_flag==1)
		  {
			 if(++delay_cycle==200)delay_cycle=0,delay_flag=0;  //给主函数提供延时
		  }	 	 
 }
	 return 0;	 
}

/*发送数据帧*/
/*
	      txbuf[0]=0XAA;//帧头
				txbuf[1]=0; //数据位 使能位 0/1 停止/启动
        txbuf[2]=0;	//数据位 当前角度低8位 （设置为short型分步发送）
				txbuf[3]=0;	//数据位 当前角度高8位 
			  txbuf[4]=0; //数据位 
				txbuf[5]=0;	//数据位 0 	
	  		txbuf[6]=0; //校验位 txbuf[1]到txbuf[5]之和=txbuf[6]
				txbuf[7]=0xAF;//帧尾

*/
void CAN1_SEND_data(float angle) 
{
	u8 sum=0;
	short data;
	data = (short)(angle*100)%100;
	if(FLAG_CAN==1){
		    FLAG_CAN=0;	
				txbuf[0]=0XAA;//帧头
				txbuf[1]=EN; 
				txbuf[2]=(short)angle>>0;	
				txbuf[3]=(short)angle>>8;		
			  txbuf[4]=(short)data>>0;	  
				txbuf[5]=(short)data>>8;	
        for(u8 i=1;i<6;i++)sum+=txbuf[i];	
	  		txbuf[6]=sum; //校验位 txbuf[1]到txbuf[5]之和=txbuf[6]
				txbuf[7]=0xAF;//帧尾						
				
	      CAN1_SEND(CAN_ID,txbuf);//CAN发送 id CAN_ID  发送数据长度 8 个字节
        sum=0;
		}	
}

/*处理接收到的数据帧*/ 
/*
	      Rxbuf[0]=0XAA;//帧头
				Rxbuf[1]=0; //数据位 使能位 0/1 停止/启动
				Rxbuf[2]=0;	//数据位 目标角度低8位 （角度设置为short型分步发送）
				Rxbuf[3]=0;	//数据位 目标角度高8位 
			  Rxbuf[4]=0; //数据位 
				Rxbuf[5]=0;	//数据位 0 	
	  		Rxbuf[6]=0; //校验位 txbuf[1]到txbuf[5]之和=txbuf[6]
				Rxbuf[7]=0xAF;//帧尾

*/	
void CAN1_Receive_data(void) //具体数据接收在can中断服务函数里，这里做数据处理
{

				if(Rxbuf[0]==0XAA&&Rxbuf[7]==0XAF){//确认帧头和帧尾					
					u8 sum=0;
					for(u8 i=1;i<6;i++)sum+=Rxbuf[i];
					if(Rxbuf[6]==sum)	//和校验确认
					{           
					 FLAG_CAN=1;
					 Start_Flag = Rxbuf[1];//启动停止
           Control_angle =  (short)(Rxbuf[2]|(Rxbuf[3]<<8)) + (float)((short)(Rxbuf[4]|(Rxbuf[5]<<8)))/100.f ;//动作指令
							
					 FLAG_mode=1;
					}
			
					sum=0;				
				}	
			     memset(Rxbuf, 0, sizeof(u8)*16);//清零数组
		 
}
/*
串口通讯协议，基本与can通讯协议一样 ，发送与接收协议一样
	      send_buf[0]=0XAA;//帧头
				send_buf[1]=0;  //数据位 使能位 0/1 停止/启动
        send_buf[2]=0;	//数据位 当前角度低8位 （角度设置为short型分步发送）
				send_buf[3]=0;	//数据位 当前角度高8位 
			  send_buf[4]=0;  //数据位 
				send_buf[5]=0;	//数据位  	
	  		send_buf[6]=0;  //校验位 send_buf[1]到send_buf[5]之和=send_buf[6]
				send_buf[7]=0xAF;//帧尾
*/
void USART_Sent_Receive_data(float angle) //具体数据接收在USART中断服务函数里，发送由DMA完成，这里做数据处理
{
	short data;
	data = (short)(angle*100)%100;
     if(FLAG_USART==1)//如果串口1标志位置1，表示已接收到一组数据
	       { 				 	
						 
	        for(u8 j=1;j<6;j++)Sum+=data1_top[j];    //计算校验和	
          if(Sum==data1_top[6])
									{					
					         Start_Flag = data1_top[1];//启动停止
                   Control_angle = (short)(data1_top[2]|(data1_top[3]<<8))  + (float)data1_top[4]/100.f;//动作指令				
					         FLAG_mode=2;								
									}	

					Num=0;									
					Sum=0;	
          Break_USART	=0;								
					FLAG_USART=0;//串口标志位置0								
			
				}
			if(FLAG_mode==2){	 
			  //收到一次指令后一直返回数据
			     if(DMA1->ISR&(1<<13))//通道4传输完成标志(（通道号-1）*4+1)
			       {				 
			        Dma_Disenable(DMA1_Channel4);//DMA搬运除能，通道2 	

	            u8 sum=0;
				      send_buf[0]=0XAA;//帧头
				      send_buf[1]=EN; 
				      send_buf[2]=(short)angle>>0;	
				      send_buf[3]=(short)angle>>8;		
			        send_buf[4]=(short)data>>0;
				      send_buf[5]=(short)data>>8;
              for(u8 i=1;i<6;i++)sum+=send_buf[i];	
	  		      send_buf[6]=sum; //校验位 send_buf[1]到send_buf[5]之和=send_buf[6]
				      send_buf[7]=0xAF;//帧尾	

								//发送数据				
			        DMA1->IFCR|=1<<13;//清空通道4传输完成标志
			        Dma_Enable(DMA1_Channel4,8);//DMA搬运使能，通道1                    
			       }
			}					 
}
/**************************************************************************
按键指令
**************************************************************************/
void Key(void)
{	
static u8 flag=0;
flag=click_N_Double(70,KEY);	
     if(flag==1&&MID_flag==0)MID_flag=1,flag=0; //单击一次保存中点数据
else if(flag==1&&MID_flag==1)MID_flag=2,flag=0; //单击一次保存中点数据
}
/**************************************************************************
函数功能：赋值给PWM寄存器
*************************************************************************/
void Set_Pwm(int motor_a)
{
	  if(motor_a<0)			  PWMA=-(motor_a),PWMB=0;//PWM赋值，TB6612FNG驱动芯片
  	else	              PWMB=+(motor_a),PWMA=0;//PWM赋值，TB6612FNG驱动芯片
}
	
/**************************************************************************
函数功能：PID位置控制
*************************************************************************/
float Position_Control(float encoder,float target)
{	
    static float  error ,Last_Bias;
    float  PWM ,Bias,Differential;
  	 Bias = encoder -target;     //获取偏差
          if(Bias>+300)Bias=+300;
     else if(Bias<-300)Bias=-300;	
     error += Bias;             //累加 
          if(error>+1000)error=+1000;
     else if(error<-1000)error=-1000;	
	   Differential=Bias - Last_Bias;    //求出偏差的微分 
	   PWM=Position_KP*Bias/10.F + Position_KI*error + Position_KD*Differential;  //获取最终数值	 
	   Last_Bias=Bias; //保存为上次偏差		 
	   if(Start_Flag==0)Last_Bias = 0,error = 0;//参数清零	

	   return PWM;
}

