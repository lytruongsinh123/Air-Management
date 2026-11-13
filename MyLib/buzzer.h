/*
 * buzzer.h
 *
 *  Created on: Sep 23, 2026
 *      Author: HUNG
 */

#ifndef BUZZER_H_
#define BUZZER_H_

#include "main.h"
#define BUZZER_GPIO_Port BUZZER_OUT_GPIO_Port
#define BUZZER_Pin BUZZER_OUT_Pin
#define ECO2_WARNING_THRESHOLD    700U

void Buzzer_On(void);
void Buzzer_Off(void);

#endif /* BUZZER_H_ */
