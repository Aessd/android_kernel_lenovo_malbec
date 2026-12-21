#include <linux/kernel.h>
#include <linux/gpio.h>
#include <linux/irq.h>
#include <linux/compat.h>
#include <linux/interrupt.h>
#include <linux/of.h>
#include <linux/of_fdt.h>
#include <linux/of_irq.h>
#include <linux/of_address.h>
#include <linux/of_gpio.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/input.h>
#include <linux/errno.h>
#include <linux/pinctrl/pinctrl.h>
#include <linux/pinctrl/consumer.h>
#include <linux/platform_device.h>
#include "hall_sensor.h"
#include <linux/delay.h>
#include <linux/sched.h>
#include <linux/workqueue.h>

#define HALL_DEBUG 1
#define LOG_TAG "[HALL_SENSOR] "

#if HALL_DEBUG
#define LOG_INFO(fmt, args...)    pr_err(LOG_TAG fmt, ##args)
#else
#define LOG_INFO(fmt, args...)
#endif

#define HALL_TNPEN_ENABLE 556  //44 wl_ocp_en
#define HALL_TNBOOT_ENABLE 557  //45 wl_boot_en
static irqreturn_t pen1_hall_irq_func(int irq_pen1, void * data);
static irqreturn_t pen2_hall_irq_func(int irq_pen2, void * data);
static irqreturn_t pen3_hall_irq_func(int irq_pen3, void * data);
static irqreturn_t pogo_hall_irq_func(int irq_pogo, void * data);
int hall_register_input_device(void);
extern int lenovo_qi_update_hall(int status, bool force_report);
extern void qi_set_hall_init(int (*func)(void));

static struct work_struct mywork;
struct workqueue_struct *hallwq;

#define HALL_COMPATIBLE_DEVICE_ID "tinno,hall_sensor"
static bool pen1_hall_state;
static bool pen2_hall_state;
static bool pen3_hall_state;
static bool pogo_hall_state;

module_param(pen1_hall_state,bool,0644);
module_param(pen2_hall_state,bool,0644);
module_param(pen3_hall_state,bool,0644);
module_param(pogo_hall_state,bool,0644);

struct hall_t hall_data;
const struct of_device_id hall_of_match[] = {
    { .compatible = HALL_COMPATIBLE_DEVICE_ID, },
    {},
};

static int detect_gpio_default_state(void)
{
    int ret, booten;
    unsigned long flag1, flag2, flag3;
    struct hall_t *halldsi = NULL;
    halldsi = &hall_data;
    if (halldsi->gpio_pen1 == 0 || halldsi->gpio_pen2 == 0 || halldsi->gpio_pen3 == 0) {
        LOG_INFO("%s init fail reason:hall_data is empty.\n", __func__);
        return -EINVAL;
    }
    ret = gpio_request(HALL_TNPEN_ENABLE, "HALL_TNPEN_ENABLE");
    if (ret) {
        LOG_INFO("can't request gpio HALL_TNPEN_ENABLE.\n");
        return -EINVAL;
    } else {
        ret = gpio_direction_output(HALL_TNPEN_ENABLE, 0);
        if (ret)
            LOG_INFO(" set HALL_TNPEN_ENABLE output fail\n");
    }
    ssleep(20);
    ret = gpio_request(HALL_TNBOOT_ENABLE, "HALL_TNBOOT_ENABLE");
    if (ret) {
        LOG_INFO("can't request gpio HALL_TNBOOT_ENABLE.\n");
        return -EINVAL;
    } else {
        ret = gpio_direction_output(HALL_TNBOOT_ENABLE, 0);
        if (ret)
            LOG_INFO(" set HALL_TNBOOT_ENABLE output fail\n");
    }
    ssleep(20);
    ret = gpio_get_value_cansleep(halldsi->gpio_pen1);
    spin_lock_irqsave(&halldsi->spin_pen1, flag1);
    if (1 == ret) {
        irq_set_irq_type(halldsi->irq_pen1, IRQ_TYPE_LEVEL_LOW);
        halldsi->pen1_curr_mode = HALL_FAR;
        LOG_INFO("%s HALL1_FAR\n", __func__);
    }
    else {
        irq_set_irq_type(halldsi->irq_pen1, IRQ_TYPE_LEVEL_HIGH);
        halldsi->pen1_curr_mode = HALL_NEAR;
        LOG_INFO("%s HALL1_NEAR\n", __func__);
    }
    spin_unlock_irqrestore(&halldsi->spin_pen1, flag1);
    if (ret == 0)
        lenovo_qi_update_hall(halldsi->pen1_curr_mode, false);

    ret = gpio_get_value_cansleep(halldsi->gpio_pen2);
    spin_lock_irqsave(&halldsi->spin_pen2, flag2);
    if (1 == ret) {
        irq_set_irq_type(halldsi->irq_pen2, IRQ_TYPE_LEVEL_LOW);
        halldsi->pen2_curr_mode = HALL_FAR;
        LOG_INFO("%s HALL2_FAR\n", __func__);
    }
    else {
        irq_set_irq_type(halldsi->irq_pen2, IRQ_TYPE_LEVEL_HIGH);
        halldsi->pen2_curr_mode = HALL_NEAR;
        LOG_INFO("%s HALL2_NEAR\n", __func__);
    }
    spin_unlock_irqrestore(&halldsi->spin_pen2, flag2);
    if (ret == 0)
        lenovo_qi_update_hall(halldsi->pen2_curr_mode, false);
    ret = gpio_get_value_cansleep(halldsi->gpio_pen3);
    spin_lock_irqsave(&halldsi->spin_pen3, flag3);
    if (1 == ret) {
        irq_set_irq_type(halldsi->irq_pen3, IRQ_TYPE_LEVEL_LOW);
        halldsi->pen3_curr_mode = HALL_FAR;
        LOG_INFO("%s HALL2_FAR\n", __func__);
    }
    else {
        irq_set_irq_type(halldsi->irq_pen3, IRQ_TYPE_LEVEL_HIGH);
        halldsi->pen3_curr_mode = HALL_NEAR;
        LOG_INFO("%s HALL3_NEAR\n", __func__);
    }
    spin_unlock_irqrestore(&halldsi->spin_pen3, flag3);
    if (ret == 0)
        lenovo_qi_update_hall(halldsi->pen3_curr_mode, false);
    ret = gpio_get_value(HALL_TNPEN_ENABLE);
    booten = gpio_get_value(HALL_TNBOOT_ENABLE);
    LOG_INFO("PWR gpio default status:%d\n", ret && booten);
    return 0;
}

void hall_work(struct work_struct *work)
{
    LOG_INFO("hall driver workqueue start\n");
    detect_gpio_default_state();
}

int hall_do_init(void)
{
    int ret = 0;

    LOG_INFO("Enter %s\n", __func__);

    struct device_node * node = NULL;
    pen1_hall_state = 0;
    pen2_hall_state = 0;
    pen3_hall_state = 0;
    pogo_hall_state = 0;

    LOG_INFO("Enter %s\n", __func__);

    hall_data.pen1_curr_mode = HALL_FAR;
    hall_data.pen2_curr_mode = HALL_FAR;
    hall_data.pen3_curr_mode = HALL_FAR;
    hall_data.pogo_curr_mode = HALL_FAR;


    /* input device start */
    ret = hall_register_input_device();
    if (ret) {
        LOG_INFO("register hall input failed\n");
        return ret;
    }
    /* input device end */

    node = of_find_matching_node(NULL, hall_of_match);
    if (NULL == node) {
        LOG_INFO("can't find compatible node\n");
        return -1;
    }
    hall_data.gpio_pen1 = of_get_named_gpio(node, "hall,pen1-gpios", 0);
    if (hall_data.gpio_pen1 < 0) {
		LOG_INFO("Reset gpio_pen1 missing from DT %d\n", hall_data.gpio_pen1);
		return hall_data.gpio_pen1;
	}
    hall_data.gpio_pen2 = of_get_named_gpio(node, "hall,pen2-gpios", 0);
    if (hall_data.gpio_pen2 < 0) {
		LOG_INFO("Reset gpio_pen2 missing from DT %d\n", hall_data.gpio_pen2);
		return hall_data.gpio_pen2;
	}
    hall_data.gpio_pen3 = of_get_named_gpio(node, "hall,pen3-gpios", 0);
    if (hall_data.gpio_pen3 < 0) {
		LOG_INFO("Reset gpio_pen3 missing from DT %d\n", hall_data.gpio_pen3);
		return hall_data.gpio_pen3;
	}
    hall_data.gpio_pogo = of_get_named_gpio(node, "hall,pogo-gpios", 0);
    if (hall_data.gpio_pogo < 0) {
		LOG_INFO("Reset gpio_pogo missing from DT %d\n", hall_data.gpio_pogo);
		return hall_data.gpio_pogo;
	}
    LOG_INFO("hall_data.gpio_pen1 is %d,hall_data.gpio_pen2 is %d\n", hall_data.gpio_pen1,hall_data.gpio_pen2);
    LOG_INFO("hall_data.gpio_pen3 is %d,hall_data.gpio_pogo is %d\n", hall_data.gpio_pen3,hall_data.gpio_pogo);

    gpio_direction_input(hall_data.gpio_pen1);
    hall_data.irq_pen1 = gpio_to_irq(hall_data.gpio_pen1);
    if (hall_data.irq_pen1 < 0) {
        LOG_INFO("Unable to configure irq_pen1\n");
        return -1;
    }

    gpio_direction_input(hall_data.gpio_pen2);
    hall_data.irq_pen2 = gpio_to_irq(hall_data.gpio_pen2);
    if (hall_data.irq_pen2 < 0) {
        LOG_INFO("Unable to configure irq_pen2\n");
        return -1;
    }

    gpio_direction_input(hall_data.gpio_pen3);
    hall_data.irq_pen3 = gpio_to_irq(hall_data.gpio_pen3);
    if (hall_data.irq_pen3 < 0) {
        LOG_INFO("Unable to configure irq_pen3\n");
        return -1;
    }

    gpio_direction_input(hall_data.gpio_pogo);
    hall_data.irq_pogo = gpio_to_irq(hall_data.gpio_pogo);
    if (hall_data.irq_pogo < 0) {
        LOG_INFO("Unable to configure irq_pogo\n");
        return -1;
    }

    spin_lock_init(&hall_data.spin_pen1);
    ret = request_threaded_irq(hall_data.irq_pen1, NULL, pen1_hall_irq_func, IRQF_TRIGGER_LOW | IRQF_ONESHOT, "hall_irq_pen1", &hall_data);
    if (!ret) {
        enable_irq_wake(hall_data.irq_pen1);
        LOG_INFO("enable irq_pen1 wake\n");
    }

    spin_lock_init(&hall_data.spin_pen2);
    ret = request_threaded_irq(hall_data.irq_pen2, NULL, pen2_hall_irq_func, IRQF_TRIGGER_LOW | IRQF_ONESHOT, "hall_irq_pen2", &hall_data);
    if (!ret) {
        enable_irq_wake(hall_data.irq_pen2);
        LOG_INFO("enable irq_pen2 wake\n");
    }

    spin_lock_init(&hall_data.spin_pen3);
    ret = request_threaded_irq(hall_data.irq_pen3, NULL, pen3_hall_irq_func, IRQF_TRIGGER_LOW | IRQF_ONESHOT, "hall_irq_pen3", &hall_data);
    if (!ret) {
        enable_irq_wake(hall_data.irq_pen3);
        LOG_INFO("enable irq_pen3 wake\n");
    }

    spin_lock_init(&hall_data.spin_pogo);
    ret = request_threaded_irq(hall_data.irq_pogo, NULL, pogo_hall_irq_func, IRQF_TRIGGER_LOW | IRQF_ONESHOT | IRQF_SHARED, "hall_irq_pogo", &hall_data);
    if (!ret) {
        enable_irq_wake(hall_data.irq_pogo);
        LOG_INFO("enable irq_pogo wake\n");
    }

    hallwq = create_workqueue("hallwq");
    if (hallwq == NULL){
        LOG_INFO("create hallwq fail.\n");
    } else {
        INIT_WORK(&mywork, hall_work);
        queue_work(hallwq, &mywork);
    }
    LOG_INFO("HALL_SENSOR init END\n");
    return ret;
}

static int hall_probe(struct platform_device * pdev)
{
    int ret = 0;
    pr_err("Enter %s\n", __func__);

    if (lenovo_qi_update_hall(HALL_NEAR, false) < 0) {
        qi_set_hall_init(hall_do_init);
    } else {
        LOG_INFO("Enter hall_do_init %s\n", __func__);
        ret = hall_do_init();
    }
    pr_err("successful %s\n", __func__);
    return ret;
}

static int hall_remove(struct platform_device * pdev)
{
    LOG_INFO("Enter %s\n", __func__);
    return 0;
}

static struct platform_driver hall_driver = {
    .driver = {
        .name = "hall_sensor",
        .owner = THIS_MODULE,
        .of_match_table = hall_of_match,
    },
    .probe  = hall_probe,
    .remove = hall_remove,
};

static irqreturn_t pen1_hall_irq_func(int irq_pen1, void * data)
{
    int ret = 0;
    struct hall_t * halldsi = NULL;
    unsigned long flags;

    LOG_INFO("Enter %s\n", __func__);

    halldsi = (struct hall_t *)data;
    ret = gpio_get_value_cansleep(halldsi->gpio_pen1);
    spin_lock_irqsave(&halldsi->spin_pen1, flags);
    if (1 == ret) {
        irq_set_irq_type(halldsi->irq_pen1, IRQ_TYPE_LEVEL_LOW);
        halldsi->pen1_curr_mode = HALL_FAR;
    }
    else {
        irq_set_irq_type(halldsi->irq_pen1, IRQ_TYPE_LEVEL_HIGH);
        halldsi->pen1_curr_mode = HALL_NEAR;
    }
    pen1_hall_state = !!halldsi->pen1_curr_mode;
    spin_unlock_irqrestore(&halldsi->spin_pen1, flags);
    lenovo_qi_update_hall(halldsi->pen1_curr_mode, true);
    return IRQ_HANDLED;
}

static irqreturn_t pen2_hall_irq_func(int irq_pen2, void * data)
{
    int ret = 0;
    struct hall_t * halldsi = NULL;
    unsigned long flags;

    LOG_INFO("Enter %s\n", __func__);

    halldsi = (struct hall_t *)data;
    ret = gpio_get_value_cansleep(halldsi->gpio_pen2);
    spin_lock_irqsave(&halldsi->spin_pen2, flags);

    if (1 == ret) {
        irq_set_irq_type(halldsi->irq_pen2, IRQ_TYPE_LEVEL_LOW);
        halldsi->pen2_curr_mode = HALL_FAR;
    }
    else {
        irq_set_irq_type(halldsi->irq_pen2, IRQ_TYPE_LEVEL_HIGH);
        halldsi->pen2_curr_mode = HALL_NEAR;
    }

    pen2_hall_state = !!halldsi->pen2_curr_mode;

    spin_unlock_irqrestore(&halldsi->spin_pen2, flags);
    lenovo_qi_update_hall(halldsi->pen2_curr_mode, true);
    return IRQ_HANDLED;
}

static irqreturn_t pen3_hall_irq_func(int irq_pen3, void * data)
{
    int ret = 0;
    struct hall_t * halldsi = NULL;
    unsigned long flags;

    LOG_INFO("Enter %s\n", __func__);

    halldsi = (struct hall_t *)data;
    ret = gpio_get_value_cansleep(halldsi->gpio_pen3);
    spin_lock_irqsave(&halldsi->spin_pen3, flags);
    if (1 == ret) {
        irq_set_irq_type(halldsi->irq_pen3, IRQ_TYPE_LEVEL_LOW);
        halldsi->pen3_curr_mode = HALL_FAR;
    }
    else {
        irq_set_irq_type(halldsi->irq_pen3, IRQ_TYPE_LEVEL_HIGH);
        halldsi->pen3_curr_mode = HALL_NEAR;
    }
    pen3_hall_state = !!halldsi->pen3_curr_mode;

    spin_unlock_irqrestore(&halldsi->spin_pen3, flags);
    lenovo_qi_update_hall(halldsi->pen3_curr_mode, true);
    return IRQ_HANDLED;
}

static irqreturn_t pogo_hall_irq_func(int irq_pogo, void * data)
{
    int ret = 0;
    struct hall_t * halldsi = NULL;
    unsigned long flags;

    LOG_INFO("Enter %s\n", __func__);

    halldsi = (struct hall_t *)data;

    spin_lock_irqsave(&halldsi->spin_pogo, flags);

    ret = gpio_get_value_cansleep(halldsi->gpio_pogo);
    if (1 == ret) {
        irq_set_irq_type(halldsi->irq_pogo, IRQ_TYPE_LEVEL_LOW);
        halldsi->pogo_curr_mode = HALL_FAR;
    }
    else {
        irq_set_irq_type(halldsi->irq_pogo, IRQ_TYPE_LEVEL_HIGH);
        halldsi->pogo_curr_mode = HALL_NEAR;
    }

    if (halldsi->pogo_curr_mode == HALL_NEAR) {
        input_report_key(halldsi->hall_dev, POGO_HALL_SLOW_IN, 1);
        input_report_key(halldsi->hall_dev, POGO_HALL_SLOW_IN, 0);
    } else {
        input_report_key(halldsi->hall_dev, POGO_HALL_SLOW_OUT, 1);
        input_report_key(halldsi->hall_dev, POGO_HALL_SLOW_OUT, 0);
    }
    pogo_hall_state = !!halldsi->pogo_curr_mode;
    input_sync(halldsi->hall_dev);

    spin_unlock_irqrestore(&halldsi->spin_pogo, flags);
    return IRQ_HANDLED;
}

int hall_register_input_device(void)
{
    int ret = 0;
    struct input_dev * input = NULL;

    LOG_INFO("Enter %s\n", __func__);

    input = input_allocate_device();
    if (!input) {
        LOG_INFO("Can't allocate input device! \n");
        return -1;
    }

    /* init input device data*/
    input->name = "hall_irq";
    __set_bit(EV_KEY, input->evbit);
    __set_bit(PEN1_HALL_SLOW_IN, input->keybit);
    __set_bit(PEN1_HALL_SLOW_OUT, input->keybit);
    __set_bit(PEN2_HALL_SLOW_IN, input->keybit);
    __set_bit(PEN2_HALL_SLOW_OUT, input->keybit);
    __set_bit(PEN3_HALL_SLOW_IN, input->keybit);
    __set_bit(PEN3_HALL_SLOW_OUT, input->keybit);
    __set_bit(POGO_HALL_SLOW_IN, input->keybit);
    __set_bit(POGO_HALL_SLOW_OUT, input->keybit);

    ret = input_register_device(input);
    if (ret) {
        LOG_INFO("Failed to register device\n");
        goto err_free_dev;
    }

    hall_data.hall_dev = input;
    return 0;

err_free_dev:
    input_free_device(input);
    return ret;
}

static int __init hall_init(void) {
    int ret = 0;
    LOG_INFO("Enter %s\n", __func__);

    /* pinctrl start */
    ret = platform_driver_register(&hall_driver);
    if (ret) {
        LOG_INFO("register hall_driver failed\n");
        return ret;
    }
    return 0;
}

static void __exit hall_exit(void) {
    LOG_INFO("Enter %s\n", __func__);

    input_unregister_device(hall_data.hall_dev);
    free_irq(hall_data.irq_pen1, pen1_hall_irq_func);
    free_irq(hall_data.irq_pen2, pen2_hall_irq_func);
    free_irq(hall_data.irq_pen3, pen3_hall_irq_func);
    free_irq(hall_data.irq_pogo, pogo_hall_irq_func);
    gpio_free(HALL_TNPEN_ENABLE);
    gpio_free(HALL_TNBOOT_ENABLE);
    destroy_workqueue(hallwq);
}

module_init(hall_init);
module_exit(hall_exit);
MODULE_LICENSE("GPL");
