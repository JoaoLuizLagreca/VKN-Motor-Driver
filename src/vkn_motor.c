// SPDX-License-Identifier:  GPL-2.0-or-later
/*
 * TODO: Sensor de passo
 * TODO: Adaptar PWMs dinamicamente pelo motor de passo
 * TODO: Expor velocidade real (motor_X/sensor)
*/

#include <linux/err.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/gpio/machine.h>
#include <linux/platform_device.h>
#include <linux/gpio/consumer.h>
#include <linux/sysfs.h>
#include <linux/device.h>
#include <linux/kdev_t.h>
#include <linux/types.h>
#include "drivermacros.h"
#include <linux/hrtimer.h>

#define PWM_FREQ 5000
#define PWM_MAX_DUTY 255
#define PWM_MIN_DUTY 95
#define PWM_NS_IMPULSE 1000000000ULL / 50;

#define MOTORA_GRP_NAME     "motor_a"
#define MOTORA_ENA_CHIP     "GPIOB"
#define MOTORA_ENA_LINE     13
#define MOTORA_IN1_CHIP     "GPIOC"
#define MOTORA_IN1_LINE     0
#define MOTORA_IN2_CHIP     "GPIOC"
#define MOTORA_IN2_LINE     1
#define MOTORA_LEVEL        GPIO_ACTIVE_HIGH

#define MOTORB_GRP_NAME     "motor_b"
#define MOTORB_ENA_CHIP     "GPIOB"
#define MOTORB_ENA_LINE     10
#define MOTORB_IN1_CHIP     "GPIOC"
#define MOTORB_IN1_LINE     4
#define MOTORB_IN2_CHIP     "GPIOC"
#define MOTORB_IN2_LINE     24
#define MOTORB_LEVEL        GPIO_ACTIVE_HIGH


static struct gpiod_lookup_table motors_table = {
    .dev_id = KBUILD_MODNAME,
    .table = {
        GPIO_LOOKUP_IDX(
            MOTORA_ENA_CHIP,
            MOTORA_ENA_LINE,
            MOTORA_GRP_NAME,
            0,
            MOTORA_LEVEL
        ),
        GPIO_LOOKUP_IDX(
            MOTORA_IN1_CHIP,
            MOTORA_IN1_LINE,
            MOTORA_GRP_NAME,
            1,
            MOTORA_LEVEL
        ),
        GPIO_LOOKUP_IDX(
            MOTORA_IN2_CHIP,
            MOTORA_IN2_LINE,
            MOTORA_GRP_NAME,
            2,
            MOTORA_LEVEL
        ),
        GPIO_LOOKUP_IDX(
            MOTORB_ENA_CHIP,
            MOTORB_ENA_LINE,
            MOTORB_GRP_NAME,
            0,
            MOTORB_LEVEL
        ),
        GPIO_LOOKUP_IDX(
            MOTORB_IN1_CHIP,
            MOTORB_IN1_LINE,
            MOTORB_GRP_NAME,
            1,
            MOTORB_LEVEL
        ),
        GPIO_LOOKUP_IDX(
            MOTORB_IN2_CHIP,
            MOTORB_IN2_LINE,
            MOTORB_GRP_NAME,
            2,
            MOTORB_LEVEL
        ),
        {}
    },
};

static const char *motor_names[2] = {MOTORA_GRP_NAME, MOTORB_GRP_NAME};

#define PWM_NS_TOTAL  (1000000000ULL / PWM_FREQ)
#define PWM_REL_MAX   (0xFF - PWM_MAX_DUTY)
#define PWM_REL_DUTY  (PWM_MAX_DUTY - PWM_MIN_DUTY)
#define PWM_NS_INCREM (PWM_NS_TOTAL * (PWM_MIN_DUTY + PWM_REL_MAX)) / 0xFF

#define SYSFS_SHOW_FUNC(_name) \
    ssize_t _name##_show(struct device *dev, struct device_attribute *attr, char *buf)
#define SYSFS_STORE_FUNC(_name) \
    ssize_t _name##_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)

static SYSFS_SHOW_FUNC(speed);
static SYSFS_STORE_FUNC(speed);
static DEVICE_ATTR_RW(speed);
static SYSFS_SHOW_FUNC(mode);
static SYSFS_STORE_FUNC(mode);
static DEVICE_ATTR_RW(mode);

static struct attribute *vkn_motors_attrs[] = {
    &dev_attr_speed.attr,
    &dev_attr_mode.attr,
    NULL,
};
ATTRIBUTE_GROUPS(vkn_motors);

static struct class  *vkn_motors_class;
static struct device *vkn_motors_dev[2];

struct motor_gpios {
    struct gpio_desc *input_a, *input_b, *enable;
};

struct motor_pwm {
    struct hrtimer timer;
    u8 level, boost;
    u32 duty, off;
    spinlock_t slock;
};

static struct motor_data {
    struct motor_gpios gpios;
    struct motor_pwm pwm;
    u8 mode;
    u8 speed;
    struct mutex lock;
    spinlock_t slock_m, slock_s;
} motors_data[2];

static void update_motors(struct device *dev);
static void update_motor(struct device *dev, struct motor_data *m_data);
static void update_timer(struct motor_data *m_data);
static enum hrtimer_restart pwm_timer(struct hrtimer *timer);
static void start_pwm_timers(void);
static void stop_pwm_timers(void);

static int show_gpio_request_error(struct platform_device *pdev, struct gpio_desc *gpio, const char *gpio_name) {
    int error = PTR_ERR_OR_ZERO(gpio);
    if (error) {
        dev_err(&pdev->dev,
                "failed to request GPIO %s: %d\n",
                gpio_name, error);
    }

    return error;
}

static void free_gpio(struct gpio_desc *gpio, int default_value) {
    int error = PTR_ERR_OR_ZERO(gpio);
    if(!error) {
        if(gpiod_get_direction(gpio) == 0) {
            gpiod_set_value(gpio, default_value);
        }
        gpiod_put(gpio);
    }
}

static void free_all_gpios(void) {
    int i;

    stop_pwm_timers();

    for(i=0;i<2; i++) {
        free_gpio(motors_data[i].gpios.enable, 0);
        free_gpio(motors_data[i].gpios.input_a, 0);
        free_gpio(motors_data[i].gpios.input_b, 0);
    }

    gpiod_remove_lookup_table(&motors_table);

    for (int i = 0; i < 2; i++) {
        if (vkn_motors_dev[i] != NULL && !IS_ERR(vkn_motors_dev[i])) {
            device_destroy(vkn_motors_class, MKDEV(0, i));
            mutex_destroy(&motors_data[i].lock);
        }
    }

    class_destroy(vkn_motors_class);
}

static int check_gpios_request(struct platform_device *pdev) {
    int error, firsterror=0;
    struct gpio_test {
        struct gpio_desc *desc;
        const char *name;
    } gpios_to_check[] = {
        {motors_data[MOTOR_A].gpios.enable,  "MOTORA_ENABLE"},
        {motors_data[MOTOR_A].gpios.input_a, "MOTORA_INPUT1"},
        {motors_data[MOTOR_A].gpios.input_b, "MOTORA_INPUT2"},
        {motors_data[MOTOR_B].gpios.enable,  "MOTORB_ENABLE"},
        {motors_data[MOTOR_B].gpios.input_a, "MOTORB_INPUT1"},
        {motors_data[MOTOR_B].gpios.input_b, "MOTORB_INPUT2"}
    };

    for (int i=0; i<ARRAY_SIZE(gpios_to_check); i++){
        error = show_gpio_request_error(pdev, gpios_to_check[i].desc,  gpios_to_check[i].name);
        if((error && !firsterror) || error == -EPROBE_DEFER) {
            firsterror = error;
        }
    }

    return firsterror;
}

static int vkn_motor_probe(struct platform_device *pdev) {
    int error, i;

    vkn_motors_class = class_create(THIS_MODULE, KBUILD_MODNAME);
    if(IS_ERR(vkn_motors_class)) {
        error = PTR_ERR(vkn_motors_class);
        dev_err(&pdev->dev,
                "failed to create device class: %d\n",
                error);
        return error;
    }

    gpiod_add_lookup_table(&motors_table);

    motors_data[MOTOR_A].gpios.enable  = gpiod_get_index(&pdev->dev, MOTORA_GRP_NAME, 0, GPIOD_OUT_LOW);
    motors_data[MOTOR_A].gpios.input_a = gpiod_get_index(&pdev->dev, MOTORA_GRP_NAME, 1, GPIOD_OUT_LOW);
    motors_data[MOTOR_A].gpios.input_b = gpiod_get_index(&pdev->dev, MOTORA_GRP_NAME, 2, GPIOD_OUT_LOW);
    motors_data[MOTOR_B].gpios.enable  = gpiod_get_index(&pdev->dev, MOTORB_GRP_NAME, 0, GPIOD_OUT_LOW);
    motors_data[MOTOR_B].gpios.input_a = gpiod_get_index(&pdev->dev, MOTORB_GRP_NAME, 1, GPIOD_OUT_LOW);
    motors_data[MOTOR_B].gpios.input_b = gpiod_get_index(&pdev->dev, MOTORB_GRP_NAME, 2, GPIOD_OUT_LOW);
    error = check_gpios_request(pdev);
    if(error) {
        free_all_gpios();
        return error;
    }

    for (i=0; i<ARRAY_SIZE(motors_data); i++) {
        mutex_init(&motors_data[i].lock);
        motors_data[i].speed = 0xFF;
        motors_data[i].mode  = WHEEL_MODE_IDLE;
        hrtimer_init(&motors_data[i].pwm.timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
        motors_data[i].pwm.timer.function = pwm_timer;
    }

    error = 0;
    for (i = 0; i < 2; i++) {
        vkn_motors_dev[i] = device_create_with_groups(
            vkn_motors_class, NULL, MKDEV(0, i),
            &motors_data[i], vkn_motors_groups, motor_names[i]
        );
        if (IS_ERR(vkn_motors_dev[i])) {
            error = PTR_ERR(vkn_motors_dev[i]);
            dev_err(&pdev->dev,
                    "failed to create sysfs device for %s: %d\n",
                    motor_names[i], error);
        }
        update_timer(&motors_data[i]);
    }
    if(error){
        free_all_gpios();
    }

    update_motors(&pdev->dev);
    start_pwm_timers();

    return error;
}

static int vkn_motor_remove(struct platform_device *pdev) {
    free_all_gpios();

    return 0;
}

static void vkn_motor_shutdown(struct platform_device *pdev) {
    free_all_gpios();
    return;
}

static int vkn_motor_suspend(struct platform_device *pdev, pm_message_t state) {
    stop_pwm_timers();
    for (int i=0; i<2; i++) {
        gpiod_set_value(motors_data[i].gpios.enable, 0);
        gpiod_set_value(motors_data[i].gpios.input_a, 0);
        gpiod_set_value(motors_data[i].gpios.input_b, 0);
    }
    return 0;
}

static int vkn_motor_resume(struct platform_device *pdev) {
    start_pwm_timers();
    update_motors(&pdev->dev);
    return 0;
}

struct platform_driver vkn_motor_driver = {
    .probe = vkn_motor_probe,
    .remove = vkn_motor_remove,
    .shutdown = vkn_motor_shutdown,
    .suspend = vkn_motor_suspend,
    .resume = vkn_motor_resume,
    .driver = {
        .name = KBUILD_MODNAME,
    }
};

static struct platform_device *motors_pdev;

static int __init vkn_motor_init(void) {
    int ret;

    ret = platform_driver_register(&vkn_motor_driver);
    if (ret)
        return ret;

    motors_pdev = platform_device_register_simple(KBUILD_MODNAME, -1, NULL, 0);
    if (IS_ERR(motors_pdev)) {
        platform_driver_unregister(&vkn_motor_driver);
        return PTR_ERR(motors_pdev);
    }

    return 0;
}

static void __exit vkn_motor_exit(void) {
    platform_device_unregister(motors_pdev);
    platform_driver_unregister(&vkn_motor_driver);
}

/* FIXME: Cheque a velocidade real pelo sensor de passo para determinar o impulso */
#define PWM_BOOST ( \
    m_data->pwm.duty == 0 || \
    ( \
        m_data->mode == WHEEL_MODE_IDLE || \
        m_data->mode == WHEEL_MODE_STOP \
    ) \
) ? 1 : 0

static SYSFS_SHOW_FUNC(speed) {
    struct motor_data *data = dev_get_drvdata(dev);

    return sysfs_emit(buf, "%u\n", data->speed);
}

static SYSFS_STORE_FUNC(speed) {
    struct motor_data *data = dev_get_drvdata(dev);

    u8 val;
    int ret;
    unsigned long sflag;

    ret = kstrtou8(buf, 10, &val);
    if (ret)
        return ret;

    spin_lock_irqsave(&data->slock_s, sflag);
    data->speed = val;
    update_timer(data);
    spin_unlock_irqrestore(&data->slock_s, sflag);

    return count;
}

static SYSFS_SHOW_FUNC(mode) {
    struct motor_data *data = dev_get_drvdata(dev);

    return sysfs_emit(buf, "%u\n", data->mode);;
}

static SYSFS_STORE_FUNC(mode) {
    struct motor_data *m_data = dev_get_drvdata(dev);

    u8 val;
    int ret;
    unsigned long flag;

    ret = kstrtou8(buf, 10, &val);
    if (ret)
        return ret;

    spin_lock(&m_data->slock_m);

    spin_lock_irqsave(&m_data->pwm.slock, flag);
    m_data->pwm.boost = PWM_BOOST;
    m_data->mode = val;
    spin_unlock_irqrestore(&m_data->pwm.slock, flag);

    update_motor(dev, m_data);
    spin_unlock(&m_data->slock_m);

    return count;
}

static void update_motor(struct device *dev, struct motor_data *m_data) {
    struct gpio_desc *m_in1 = m_data->gpios.input_a,
                     *m_in2 = m_data->gpios.input_b;

    switch(m_data->mode) {
        case WHEEL_MODE_IDLE:
            gpiod_set_value(m_in1, 0);
            gpiod_set_value(m_in2, 0);
        break;
        case WHEEL_MODE_STOP:
            gpiod_set_value(m_in1, 1);
            gpiod_set_value(m_in2, 1);
        break;
        case WHEEL_MODE_FORW:
            gpiod_set_value(m_in1, 1);
            gpiod_set_value(m_in2, 0);
        break;
        case WHEEL_MODE_BACK:
            gpiod_set_value(m_in1, 0);
            gpiod_set_value(m_in2, 1);
        break;
    }
}

static void update_motors(struct device *dev) {
    for (int i=0; i<2; i++) {
        update_motor(dev, &motors_data[i]);
    }
}

static void update_timer(struct motor_data *m_data) {
    u8 speed = m_data->speed;
    u32 ns_duty, ns_off;
    u8 level, rel_speed, boost=0;
    unsigned long flag;

    if(speed <= 0x00) {
        ns_duty = 0;
        ns_off = PWM_NS_TOTAL;
        level = 0;
    } else if (speed >= 0xFF) {
        ns_duty = PWM_NS_TOTAL;
        ns_off = 0;
        level = 1;
    } else {
        rel_speed = (speed * PWM_REL_DUTY) / 0xFF;
        ns_duty = ((PWM_NS_TOTAL * rel_speed) / 0xFF) + PWM_NS_INCREM;
        ns_off = PWM_NS_TOTAL - ns_duty;
        level = ns_duty > 0 ? 1 : 0;
        boost = PWM_BOOST;
    }

    spin_lock_irqsave(&m_data->pwm.slock, flag);
    m_data->pwm.duty = ns_duty;
    m_data -> pwm.off = ns_off;
    m_data -> pwm.level = level;
    m_data->pwm.boost = boost;
    spin_unlock_irqrestore(&m_data->pwm.slock, flag);
}

static enum hrtimer_restart pwm_timer(struct hrtimer *timer) {
    struct motor_pwm *pwm_d = container_of(timer, struct motor_pwm, timer);
    struct motor_data *motor_d = container_of(pwm_d, struct motor_data, pwm);
    struct motor_gpios *gpios_d = &motor_d->gpios;

    u32 ns_next, ns_nextcalc, ns_start, ns_final;
    unsigned long flag;

    ns_start = ktime_get_ns();

    spin_lock_irqsave(&pwm_d->slock, flag);

    if(pwm_d->boost) {
        gpiod_set_value(gpios_d->enable, 1);
        ns_next = PWM_NS_IMPULSE;
        pwm_d->boost = 0;
    }else {
        if(pwm_d->level) {
            gpiod_set_value(gpios_d->enable, 1);
            if(pwm_d->off > 0){
                ns_next = pwm_d->duty;
                pwm_d->level = 0;
            } else {
                ns_next = pwm_d->off;
            }
        }else {
            gpiod_set_value(gpios_d->enable, 0);
            if(pwm_d->duty > 0){
                ns_next = pwm_d->off;
                pwm_d->level = 1;
            } else {
                ns_next = pwm_d->duty;
            }
        }
    }

    spin_unlock_irqrestore(&pwm_d->slock, flag);
    ns_final = ktime_get_ns();
    ns_nextcalc = ns_final - ns_start;

    hrtimer_forward_now(timer, ns_to_ktime(ns_nextcalc >= ns_next ? 100 : ns_next - ns_nextcalc));
    return HRTIMER_RESTART;

}

static void start_pwm_timers() {
    for (int i=0; i<2; i++) {
        struct motor_pwm *pwm = &motors_data[i].pwm;
        hrtimer_start(&pwm->timer,
                      ns_to_ktime(1),
                      HRTIMER_MODE_REL);
    }
}

static void stop_pwm_timers() {
    for (int i=0; i<2; i++) {
        hrtimer_cancel(&motors_data[i].pwm.timer);
    }
}


module_init(vkn_motor_init);
module_exit(vkn_motor_exit);

MODULE_DESCRIPTION("VKN Motors Module");
MODULE_AUTHOR("João Luiz Lagreca <joaoluizlagrecadasilva@gmail.com>");
MODULE_LICENSE("GPL v2");
MODULE_VERSION("0.0.0");
