// SPDX-License-Identifier:  GPL-2.0-or-later

#include <linux/err.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/gpio/machine.h>
#include <linux/platform_device.h>
#include <linux/gpio/consumer.h>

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

#define GPIO_DIR_IN         0x00
#define GPIO_DIR_OUT_LOW    0x01
#define GPIO_DIR_OUT_HIGH   0x02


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

struct gpio_desc *motora_ina, *motora_inb, *motora_en,
                 *motorb_ina, *motorb_inb, *motorb_en;

static int show_gpio_init_error(struct platform_device *pdev, struct gpio_desc *gpio, char *gpio_name, int direction) {
    int error = PTR_ERR_OR_ZERO(gpio);
    if (error) {
        dev_err(&pdev->dev,
                "failed to request GPIO %s: %d\n",
                gpio_name, error);
        return error;
    }

    error = 0;
    switch(direction){
        case GPIO_DIR_IN:
            error = gpiod_direction_input(gpio);
        break;
        case GPIO_DIR_OUT_LOW:
            error = gpiod_direction_output(gpio, 0);
        break;
        case GPIO_DIR_OUT_HIGH:
            error = gpiod_direction_output(gpio, 1);
        break;
    }

    if (error) {
        dev_err(&pdev->dev,
                "failed to set GPIO %s direction to %d: %d\n",
                gpio_name, direction, error);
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
    free_gpio(motora_en, 0);
    free_gpio(motora_ina, 0);
    free_gpio(motora_inb, 0);
    free_gpio(motorb_en, 0);
    free_gpio(motorb_ina, 0);
    free_gpio(motorb_inb, 0);

    gpiod_remove_lookup_table(&motors_table);
}

static int check_gpios_init(struct platform_device *pdev) {
    if(
        show_gpio_init_error(pdev, motora_en,  "MOTORA_ENABLE", GPIO_DIR_OUT_LOW)  |
        show_gpio_init_error(pdev, motora_ina, "MOTORA_INPUT1", GPIO_DIR_OUT_LOW) |
        show_gpio_init_error(pdev, motora_inb, "MOTORA_INPUT2", GPIO_DIR_OUT_LOW) |
        show_gpio_init_error(pdev, motorb_en,  "MOTORB_ENABLE", GPIO_DIR_OUT_LOW)  |
        show_gpio_init_error(pdev, motorb_ina, "MOTORB_INPUT1", GPIO_DIR_OUT_LOW) |
        show_gpio_init_error(pdev, motorb_inb, "MOTORB_INPUT2", GPIO_DIR_OUT_LOW)
    ) {
        return 1;
    }

    return 0;
}

static int vkn_motor_probe(struct platform_device *pdev) {
    gpiod_add_lookup_table(&motors_table);

    motora_en  = gpiod_get_index(&pdev->dev, MOTORA_GRP_NAME, 0, GPIOD_OUT_LOW);
    motora_ina = gpiod_get_index(&pdev->dev, MOTORA_GRP_NAME, 1, GPIOD_OUT_LOW);
    motora_inb = gpiod_get_index(&pdev->dev, MOTORA_GRP_NAME, 2, GPIOD_OUT_LOW);
    motorb_en  = gpiod_get_index(&pdev->dev, MOTORB_GRP_NAME, 0, GPIOD_OUT_LOW);
    motorb_ina = gpiod_get_index(&pdev->dev, MOTORB_GRP_NAME, 1, GPIOD_OUT_LOW);
    motorb_inb = gpiod_get_index(&pdev->dev, MOTORB_GRP_NAME, 2, GPIOD_OUT_LOW);
    if(check_gpios_init(pdev)) {
        free_all_gpios();
        return 1;
    }

    return 0;
}

static int vkn_motor_remove(struct platform_device *pdev) {
    free_all_gpios();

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

module_init(vkn_motor_init);
module_exit(vkn_motor_exit);

MODULE_DESCRIPTION("VKN Motors Module");
MODULE_AUTHOR("João Luiz Lagreca <joaoluizlagrecadasilva@gmail.com>");
MODULE_LICENSE("GPL v2");
MODULE_VERSION("0.0.0");
