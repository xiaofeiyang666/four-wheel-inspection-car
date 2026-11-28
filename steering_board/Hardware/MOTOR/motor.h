#ifndef __MOTOR_H
#define __MOTOR_H
#include <sys.h>	 
#define PWMA   TIM3->CCR3
#define PWMB   TIM3->CCR4 
#define EN     PBout(14)  

void Motor_PWM_Init(u16 arr,u16 psc);
void Steering_engine_PWM_Init(u16 arr,u16 psc);
void Motor_Init(void);
#endif
