#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/hrtimer.h>
#include <linux/ktime.h>
#include <linux/math64.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pwm.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/workqueue.h>

#include "vigil_pwm_uapi.h"

#define DEVICE_NAME	"vigil_pwm"
#define CLASS_NAME	"vigil_pwm_class"

struct vigil_channel {
	struct pwm_device *pwm;
	struct device *dev;		/* for log messages */

	struct hrtimer timer;		/* end of the current step */
	struct work_struct work;	/* applies the next step (may sleep) */

	/* Written only while the channel is halted (see vigil_channel_halt). */
	struct vigil_pwm_seq seq;
	unsigned int index;		/* step being played */
	ktime_t expires;		/* end of that step */

	bool running;			/* READ_ONCE/WRITE_ONCE: timer and work stop when false */
};

struct vigil_pwm {
	struct vigil_channel ch[VIGIL_PWM_NUM_CHANNELS];
	struct mutex write_lock;	/* one writer at a time */

	/* Device variables */
	dev_t majorminor;
	struct class *class;
	struct device *device;
	struct cdev c_dev;		/* Character device structure */
};

/* ---- PWM output ------------------------------------------------------------------- */

static int vigil_output_low(struct vigil_channel *ch)
{
	struct pwm_state state;

	pwm_init_state(ch->pwm, &state);
	state.duty_cycle = 0;
	state.enabled = false;
	return pwm_apply_might_sleep(ch->pwm, &state);
}

static int vigil_apply_step(struct vigil_channel *ch, const struct vigil_pwm_step *step)
{
	struct pwm_state state;

	if (step->frequency_hz == 0 || step->duty_percent == 0)
		return vigil_output_low(ch);	/* silent step */

	pwm_init_state(ch->pwm, &state);
	state.period = NSEC_PER_SEC / step->frequency_hz;
	state.duty_cycle = div_u64(state.period * step->duty_percent, 100);
	state.enabled = true;
	return pwm_apply_might_sleep(ch->pwm, &state);
}

/* ---- Sequence player ---------------------------------------------------------------- */

/* Interrupt context: never sleeps, only hands the step change to the work item. */
static enum hrtimer_restart vigil_timer_fn(struct hrtimer *timer)
{
	struct vigil_channel *ch = container_of(timer, struct vigil_channel, timer);

	if (READ_ONCE(ch->running))
		queue_work(system_highpri_wq, &ch->work);
	return HRTIMER_NORESTART;
}

/* Process context: applies the next step and arms the timer for its end. */
static void vigil_step_work(struct work_struct *work)
{
	struct vigil_channel *ch = container_of(work, struct vigil_channel, work);
	const struct vigil_pwm_step *step;
	unsigned int next;

	if (!READ_ONCE(ch->running))
		return;

	next = ch->index + 1;
	if (next >= ch->seq.count) {
		if (!ch->seq.repeat) {
			/* Played once: end with the output LOW. */
			WRITE_ONCE(ch->running, false);
			vigil_output_low(ch);
			return;
		}
		next = 0;
	}

	step = &ch->seq.steps[next];
	if (vigil_apply_step(ch, step)) {
		/* No caller to report EIO to: stop the channel LOW and log it. */
		WRITE_ONCE(ch->running, false);
		vigil_output_low(ch);
		dev_err(ch->dev, "cannot apply step %u, channel stopped\n", next);
		return;
	}

	ch->index = next;
	ch->expires = ktime_add_ms(ch->expires, step->duration_ms);
	hrtimer_start(&ch->timer, ch->expires, HRTIMER_MODE_ABS);
}

/*
 * Stops the timer and the work item of one channel, so its state can be changed safely.
 * running = false first, so neither re-arms the other; then work, timer and work again:
 * a work item still running may arm the timer, and a timer callback still running may
 * queue the work. After the last cancel nothing of the old sequence is left.
 */
static void vigil_channel_halt(struct vigil_channel *ch)
{
	WRITE_ONCE(ch->running, false);
	cancel_work_sync(&ch->work);
	hrtimer_cancel(&ch->timer);
	cancel_work_sync(&ch->work);
}

static int vigil_validate(const struct vigil_pwm_seq *seq)
{
	u8 max_duty;
	unsigned int i;

	if (seq->channel >= VIGIL_PWM_NUM_CHANNELS || seq->count > VIGIL_PWM_MAX_STEPS ||
	    seq->repeat > 1)
		return -EINVAL;

	max_duty = seq->channel == VIGIL_PWM_CH_SPEAKER ? VIGIL_PWM_SPEAKER_DUTY_MAX :
							  VIGIL_PWM_DUTY_MAX;

	for (i = 0; i < seq->count; i++) {
		const struct vigil_pwm_step *step = &seq->steps[i];

		if (step->frequency_hz != 0 && (step->frequency_hz < VIGIL_PWM_FREQ_MIN_HZ ||
						step->frequency_hz > VIGIL_PWM_FREQ_MAX_HZ))
			return -EINVAL;
		if (step->duty_percent > max_duty)
			return -EINVAL;
		if (step->duration_ms < VIGIL_PWM_DUR_MIN_MS ||
		    step->duration_ms > VIGIL_PWM_DUR_MAX_MS)
			return -EINVAL;
	}
	return 0;
}

/* ---- File operations ---------------------------------------------------------------- */

static int vigil_pwm_open(struct inode *inode, struct file *f)
{
	f->private_data = container_of(inode->i_cdev, struct vigil_pwm, c_dev);
	return 0;
}

/* Fail-loud: the outputs keep their last state when the file is closed (see top). */
static int vigil_pwm_release(struct inode *inode, struct file *f)
{
	return 0;
}

static ssize_t vigil_pwm_write(struct file *f, const char __user *buf, size_t len,
			       loff_t *off)
{
	struct vigil_pwm *vp = f->private_data;
	struct vigil_pwm_seq seq;
	struct vigil_channel *ch;
	int ret;

	if (len != sizeof(seq))
		return -EINVAL;
	if (copy_from_user(&seq, buf, sizeof(seq)))
		return -EFAULT;

	/* A refused sequence leaves the channel as it was. */
	ret = vigil_validate(&seq);
	if (ret)
		return ret;

	if (mutex_lock_interruptible(&vp->write_lock))
		return -EINTR;

	ch = &vp->ch[seq.channel];
	vigil_channel_halt(ch);

	if (seq.count == 0) {
		ret = vigil_output_low(ch) ? -EIO : 0;
	} else {
		ch->seq = seq;
		ch->index = 0;
		if (vigil_apply_step(ch, &ch->seq.steps[0])) {
			vigil_output_low(ch);
			ret = -EIO;
		} else {
			ch->expires = ktime_add_ms(ktime_get(), ch->seq.steps[0].duration_ms);
			WRITE_ONCE(ch->running, true);
			hrtimer_start(&ch->timer, ch->expires, HRTIMER_MODE_ABS);
		}
	}

	mutex_unlock(&vp->write_lock);
	return ret ? ret : len;
}

static const struct file_operations vigil_pwm_fops = {
	.owner = THIS_MODULE,
	.open = vigil_pwm_open,
	.release = vigil_pwm_release,
	.write = vigil_pwm_write,
};

/* ---- Platform driver ---------------------------------------------------------------- */

static int vigil_channel_init(struct device *dev, struct vigil_channel *ch,
			      const char *pwm_name)
{
	ch->pwm = devm_pwm_get(dev, pwm_name);
	if (IS_ERR(ch->pwm))
		return dev_err_probe(dev, PTR_ERR(ch->pwm), "cannot get the %s PWM channel\n",
				     pwm_name);

	ch->dev = dev;
	ch->running = false;
	INIT_WORK(&ch->work, vigil_step_work);
	/* Kernel 6.12 (Buildroot): from 6.13 on this becomes hrtimer_setup(). */
	hrtimer_init(&ch->timer, CLOCK_MONOTONIC, HRTIMER_MODE_ABS);
	ch->timer.function = vigil_timer_fn;

	/* Start silent: output LOW until the first write(). */
	return vigil_output_low(ch);
}

static int vigil_pwm_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct vigil_pwm *vp;
	int ret;

	vp = devm_kzalloc(dev, sizeof(*vp), GFP_KERNEL);
	if (!vp)
		return -ENOMEM;
	mutex_init(&vp->write_lock);

	ret = vigil_channel_init(dev, &vp->ch[VIGIL_PWM_CH_SPEAKER], "speaker");
	if (ret)
		return ret;
	ret = vigil_channel_init(dev, &vp->ch[VIGIL_PWM_CH_REDLED], "redled");
	if (ret)
		return ret;

	if ((ret = alloc_chrdev_region(&vp->majorminor, 0, 1, DEVICE_NAME)) < 0) {
		pr_err("Error in alloc_chrdev_region(): %d\n", ret);
		goto failure_registerchrdevregion;
	}
	if (IS_ERR(vp->class = class_create(CLASS_NAME))) {
		ret = PTR_ERR(vp->class);
		pr_err("Error in class_create: %d\n", ret);
		goto failure_classcreate;
	}
	if (IS_ERR(vp->device = device_create(vp->class, dev, vp->majorminor, NULL,
					      DEVICE_NAME))) {
		ret = PTR_ERR(vp->device);
		pr_err("Error in device_create: %d\n", ret);
		goto failure_devicecreate;
	}

	cdev_init(&vp->c_dev, &vigil_pwm_fops);
	vp->c_dev.owner = THIS_MODULE;
	if ((ret = cdev_add(&vp->c_dev, vp->majorminor, 1)) < 0) {
		pr_err("Error %d adding device\n", ret);
		goto failure_cdevadd;
	}

	platform_set_drvdata(pdev, vp);
	dev_info(dev, "/dev/%s ready\n", DEVICE_NAME);
	return 0;

failure_cdevadd:
	device_destroy(vp->class, vp->majorminor);
failure_devicecreate:
	class_destroy(vp->class);
failure_classcreate:
	unregister_chrdev_region(vp->majorminor, 1);
failure_registerchrdevregion:
	return ret;
}

static void vigil_pwm_remove(struct platform_device *pdev)
{
	struct vigil_pwm *vp = platform_get_drvdata(pdev);
	unsigned int i;

	cdev_del(&vp->c_dev);
	device_destroy(vp->class, vp->majorminor);
	class_destroy(vp->class);
	unregister_chrdev_region(vp->majorminor, 1);

	/* Output LOW when the driver goes away. */
	for (i = 0; i < VIGIL_PWM_NUM_CHANNELS; i++) {
		vigil_channel_halt(&vp->ch[i]);
		vigil_output_low(&vp->ch[i]);
	}
	dev_info(&pdev->dev, "outputs LOW, driver removed\n");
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