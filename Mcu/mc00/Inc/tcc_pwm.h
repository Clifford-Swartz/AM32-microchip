/*
 * tcc_pwm.h - TCC0 3-phase complementary PWM driver & AM32 macros
 */

#ifndef MCU_MC00_INC_TCC_PWM_H_
#define MCU_MC00_INC_TCC_PWM_H_

#include "main.h"

void initTccPwm(void);
void enableTccPwm(void);
void setTccPrescalerForSound(uint16_t presc);
void setTccAutoReload(uint32_t relval);
void setTccDutyCycleAll(uint32_t newdc);
void setTccDeadTime(uint8_t dt_counts);

void setPWMCompare1(uint16_t compareone);
void setPWMCompare2(uint16_t comparetwo);
void setPWMCompare3(uint16_t comparethree);
void generatePwmTimerEvent(void);

#define SET_PRESCALER_PWM(presc)   setTccPrescalerForSound((uint16_t)(presc))
#define SET_AUTO_RELOAD_PWM(relval) setTccAutoReload((uint32_t)(relval))
#define SET_DUTY_CYCLE_ALL(newdc)  setTccDutyCycleAll((uint32_t)(newdc))
#define SET_DEAD_TIME_MC00(dt)     setTccDeadTime((uint8_t)(dt))

#endif /* MCU_MC00_INC_TCC_PWM_H_ */
