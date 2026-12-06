// SPDX-License-Identifier: GPL-2.0
/*
 * vigil_pwm: platform driver for the VigilSystem speaker and red LED.
 * Phase 2: bind to the device-tree node and play one constant tone.
 */

 //isto aparece a dar erros porque pertence ao kernel da pi
#include <linux/module.h> 
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pwm.h>

#define VIGIL_TEST_PERIOD_NS	500000	/* 2 kHz */
#define VIGIL_TEST_DUTY_NS	250000	/* 50 %, the maximum allowed for the speaker for safety reasons*/

static int vigil_pwm_probe(struct platform_device *pdev)
{
	struct pwm_device *speaker;
	struct pwm_state state;
	int ret;

	speaker = devm_pwm_get(&pdev->dev, "speaker");
	if (IS_ERR(speaker))
		return dev_err_probe(&pdev->dev, PTR_ERR(speaker),
				     "cannot get the speaker PWM channel\n");

	pwm_init_state(speaker, &state);
	state.period = VIGIL_TEST_PERIOD_NS;
	state.duty_cycle = VIGIL_TEST_DUTY_NS;
	state.enabled = true;

	ret = pwm_apply_might_sleep(speaker, &state);
	if (ret)
		return dev_err_probe(&pdev->dev, ret, "cannot start the tone\n");

	platform_set_drvdata(pdev, speaker);
	dev_info(&pdev->dev, "constant tone started\n");
	return 0;
}

static void vigil_pwm_remove(struct platform_device *pdev)
{
	struct pwm_device *speaker = platform_get_drvdata(pdev);

	/* Output LOW when the driver goes away. */
	pwm_disable(speaker);
	dev_info(&pdev->dev, "tone stopped\n");
}

static const struct of_device_id vigil_pwm_of_match[] = {
	{ .compatible = "esrg,vigil-pwm" },
	{ }
};
MODULE_DEVICE_TABLE(of, vigil_pwm_of_match);

static struct platform_driver vigil_pwm_driver = {
	.probe = vigil_pwm_probe,
	.remove = vigil_pwm_remove,
	.driver = {
		.name = "vigil_pwm",
		.of_match_table = vigil_pwm_of_match,
	},
};
module_platform_driver(vigil_pwm_driver);

MODULE_SOFTDEP("pre: pwm_bcm2835");
MODULE_DESCRIPTION("VigilSystem speaker and LED PWM driver");
MODULE_LICENSE("GPL");