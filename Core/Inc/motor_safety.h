#ifndef MOTOR_SAFETY_H
#define MOTOR_SAFETY_H

#include "pid.h"

/* Preserve calibration and limits while discarding accumulated control state. */
static inline void Motor_ResetPID(PID_Incremental_TypeDef *pid)
{
    pid->error = 0.0f;
    pid->prev_error = 0.0f;
    pid->prev_prev_error = 0.0f;
    pid->output = 0.0f;
}

/* The full end-to-end range is preserved outside the centre dead zone. */
static inline int Motor_StickAxis(int sample)
{
    int value = sample - 128;
    return (value >= -8 && value <= 8) ? 0 : value;
}

/* A encoder polarity is opposite to the A traction drive polarity. */
static inline int Motor_AEncoderFeedback(int raw_count)
{
    return -raw_count;
}

/* Decelerate immediately, but pass through zero before reversing. */
static inline float Motor_LimitPWM(float target, float *previous)
{
    float value = target;
    if (value > 7199.0f) value = 7199.0f;
    if (value < -7199.0f) value = -7199.0f;

    if ((*previous > 0.0f && value < 0.0f) ||
        (*previous < 0.0f && value > 0.0f))
        value = 0.0f;
    else if (value > *previous && value > 0.0f && value - *previous > 50.0f)
        value = *previous + 50.0f;
    else if (value < *previous && value < 0.0f && *previous - value > 50.0f)
        value = *previous - 50.0f;

    *previous = value;
    return value;
}

static inline void Motor_TrackPID(PID_Incremental_TypeDef *pid, float applied)
{
    pid->output = applied;
}

#endif
