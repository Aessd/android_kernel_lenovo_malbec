#ifndef __HALL_DETECT_H__
#define __HALL_DETECT_H__

#define HALL_NEAR  (1)
#define HALL_FAR   (0)

#define PEN1_HALL_SLOW_IN 0x2ee
#define PEN1_HALL_SLOW_OUT 0x2ef
#define PEN2_HALL_SLOW_IN 0x2f0
#define PEN2_HALL_SLOW_OUT 0x2f1
#define PEN3_HALL_SLOW_IN 0x2f2
#define PEN3_HALL_SLOW_OUT 0x2f3
#define POGO_HALL_SLOW_IN 0x2f4
#define POGO_HALL_SLOW_OUT 0x2f5

struct hall_t {
    unsigned int irq_pen1;
    unsigned int irq_pen2;
    unsigned int irq_pen3;
    unsigned int irq_pogo;
    unsigned int gpio_pen1;
    unsigned int gpio_pen2;
    unsigned int gpio_pen3;
    unsigned int gpio_pogo;
    unsigned int pen1_curr_mode;
    unsigned int pen2_curr_mode;
    unsigned int pen3_curr_mode;
    unsigned int pogo_curr_mode;
    spinlock_t   spin_pen1;
    spinlock_t   spin_pen2;
    spinlock_t   spin_pen3;
    spinlock_t   spin_pogo;
    unsigned int retry_cnt;
    struct input_dev * hall_dev;
};

#endif /* __HALL_DETECT_H__*/