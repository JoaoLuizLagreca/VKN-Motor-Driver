// SPDX-License-Identifier:  GPL-2.0-or-later

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/gpio/machine.h>
#include <linux/platform_device.h>

#define MOTORA_ENA_CHIP     "GPIOB"
#define MOTORA_ENA_LINE     13
#define MOTORA_ENA_NAME     "motor_a_ena"
#define MOTORA_IN1_CHIP     "GPIOC"
#define MOTORA_IN1_LINE     0
#define MOTORA_IN1_NAME     "motor_a_in1"
#define MOTORA_IN2_CHIP     "GPIOC"
#define MOTORA_IN2_LINE     1
#define MOTORA_IN2_NAME     "motor_a_in2"
#define MOTORA_LEVEL        GPIO_ACTIVE_HIGH

#define MOTORB_ENA_CHIP     "GPIOB"
#define MOTORB_ENA_LINE     10
#define MOTORB_ENA_NAME     "motor_b_ena"
#define MOTORB_IN1_CHIP     "GPIOC"
#define MOTORB_IN1_LINE     4
#define MOTORB_IN1_NAME     "motor_b_in1"
#define MOTORB_IN2_CHIP     "GPIOC"
#define MOTORB_IN2_LINE     24
#define MOTORB_IN2_NAME     "motor_b_in2"
#define MOTORB_LEVEL        GPIO_ACTIVE_HIGH


static struct gpiod_lookup_table motors_table = {
    .dev_id = "motors",
    .table = {
        GPIO_LOOKUP(
            MOTORA_ENA_CHIP,
            MOTORA_ENA_LINE,
            MOTORA_ENA_NAME,
            MOTORA_LEVEL
        ),
        GPIO_LOOKUP(
            MOTORA_IN1_CHIP,
            MOTORA_IN1_LINE,
            MOTORA_IN1_NAME,
            MOTORA_LEVEL
        ),
        GPIO_LOOKUP(
            MOTORA_IN2_CHIP,
            MOTORA_IN2_LINE,
            MOTORA_IN2_NAME,
            MOTORA_LEVEL
        ),
        GPIO_LOOKUP(
            MOTORB_ENA_CHIP,
            MOTORB_ENA_LINE,
            MOTORB_ENA_NAME,
            MOTORB_LEVEL
        ),
        GPIO_LOOKUP(
            MOTORB_IN1_CHIP,
            MOTORB_IN1_LINE,
            MOTORB_IN1_NAME,
            MOTORB_LEVEL
        ),
        GPIO_LOOKUP(
            MOTORB_IN2_CHIP,
            MOTORB_IN2_LINE,
            MOTORB_IN2_NAME,
            MOTORB_LEVEL
        ),
        {}
    },
};


static int vkn_motor_probe(struct platform_device *pdev) {
    gpiod_add_lookup_table(&motors_table);

    return 0;
}

static int vkn_motor_remove(struct platform_device *pdev) {
    gpiod_remove_lookup_table(&motors_table);

    return 0;
}

static void vkn_motor_shutdown(struct platform_device *pdev) {
    return;
}

static int vkn_motor_suspend(struct platform_device *pdev, pm_message_t state) {
    return 0;
}

static int vkn_motor_resume(struct platform_device *pdev) {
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

module_platform_driver(vkn_motor_driver);

MODULE_DESCRIPTION("VKN Motors Module");
MODULE_AUTHOR("João Luiz Lagreca <joaoluizlagrecadasilva@gmail.com>");
MODULE_LICENSE("GPL v2");
MODULE_VERSION("0.0.0");
