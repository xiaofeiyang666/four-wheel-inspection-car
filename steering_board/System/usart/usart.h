#ifndef __USART_H
#define __USART_H
#include "sys.h"
void usart1_send(u8 data);
void usart1_init(u32 pclk2,u32 bound);
void USART_Sent_Receive_data(float angle);

#endif	   
