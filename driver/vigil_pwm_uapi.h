#ifndef VIGIL_PWM_UAPI_H
#define VIGIL_PWM_UAPI_H

#include <linux/types.h>

#define VIGIL_PWM_CH_SPEAKER		0	/* PWM0, GPIO18 */
#define VIGIL_PWM_CH_REDLED		1	/* PWM1, GPIO13 */
#define VIGIL_PWM_NUM_CHANNELS		2

#define VIGIL_PWM_MAX_STEPS		8

/* Limits checked by the driver (EINVAL outside them). */
#define VIGIL_PWM_FREQ_MIN_HZ		20	/* frequency 0 = silent step */
#define VIGIL_PWM_FREQ_MAX_HZ		20000
#define VIGIL_PWM_DUTY_MAX		100
#define VIGIL_PWM_SPEAKER_DUTY_MAX	50	/* speaker protection */
#define VIGIL_PWM_DUR_MIN_MS		1
#define VIGIL_PWM_DUR_MAX_MS		60000

struct vigil_pwm_step {
	__u32 frequency_hz;	/* 0 = silent step: output LOW */
	__u32 duration_ms;
	__u8  duty_percent;	/* 0..100; speaker 0..50 */
	__u8  pad[3];
};

struct vigil_pwm_seq {
	__u8 channel;		/* VIGIL_PWM_CH_* */
	__u8 count;		/* 0..8; 0 = stop the channel */
	__u8 repeat;		/* 0 = play once, 1 = loop */
	__u8 pad;
	struct vigil_pwm_step steps[VIGIL_PWM_MAX_STEPS];
};

#endif /* VIGIL_PWM_UAPI_H */