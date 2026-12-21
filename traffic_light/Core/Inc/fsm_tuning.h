/*
 * fsm_tuning.h
 *
 * Description: Timing Configuration Mode Finite State Machine (CO3009)
 *              Uses only traffic_light, button, software_timer, and global APIs.
 *              ZERO HAL_* calls allowed in this module.
 */

#ifndef INC_FSM_TUNING_H_
#define INC_FSM_TUNING_H_

void fsm_tuning_run(void);

#endif /* INC_FSM_TUNING_H_ */
