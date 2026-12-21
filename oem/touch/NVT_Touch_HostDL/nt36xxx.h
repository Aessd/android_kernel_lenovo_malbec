/*
 * Copyright (C) 2024 Novatek, Inc.
 *
 * $Revision: 133614 $
 * $Date: 2024-01-30 18:51:16 +0800 (週二, 30 一月 2024) $
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 */
#ifndef 	_LINUX_NVT_TOUCH_H
#define		_LINUX_NVT_TOUCH_H

#include <linux/delay.h>
#include <linux/input.h>
#include <linux/of.h>
#include <linux/spi/spi.h>
#include <linux/uaccess.h>
#include <linux/version.h>
#include <linux/platform_device.h>

#include <linux/power_supply.h>

#ifdef CONFIG_HAS_EARLYSUSPEND
#include <linux/earlysuspend.h>
#endif

#define NVT_PEN_RAW 1
#if NVT_PEN_RAW
#include <linux/string.h>
#include <linux/cdev.h>
#endif

#include "nt36xxx_mem_map.h"
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 12, 0)
#define SPI_CONTROLLER_STRUCT
#endif
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 1, 0)
#define BUS_DRIVER_REMOVE_VOID_RETURN
#endif
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 15, 0)
#define SPI_CS_DELAY
#endif
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
#define HAVE_PROC_OPS
#endif
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 14, 0)
#define HAVE_VFS_WRITE
#endif
#if LINUX_VERSION_CODE < KERNEL_VERSION(3, 13, 0)
#define reinit_completion(x) INIT_COMPLETION(*(x))
#endif

#ifdef CONFIG_MTK_SPI
/* Please copy mt_spi.h file under mtk spi driver folder */
#include "mt_spi.h"
#endif

#ifdef CONFIG_SPI_MT65XX
#include <linux/platform_data/spi-mt65xx.h>
#endif

#define NVT_DEBUG 1

//---GPIO number---
#define NVTTOUCH_RST_PIN 980
#define NVTTOUCH_INT_PIN 943


//---INT trigger mode---
//#define IRQ_TYPE_EDGE_RISING 1
//#define IRQ_TYPE_EDGE_FALLING 2
#define INT_TRIGGER_TYPE IRQ_TYPE_EDGE_RISING

//---bus transfer length---
#define BUS_TRANSFER_LENGTH  256

//---SPI driver info.---
#define NVT_SPI_NAME "NVT-ts"
#define NVT_PLATFORM_DRIVER_NAME "novatek_ts"

#if NVT_DEBUG
#define NVT_LOG(fmt, args...)    pr_err("[%s] %s %d: " fmt, NVT_SPI_NAME, __func__, __LINE__, ##args)
#else
#define NVT_LOG(fmt, args...)    pr_info("[%s] %s %d: " fmt, NVT_SPI_NAME, __func__, __LINE__, ##args)
#endif
#define NVT_ERR(fmt, args...)    pr_err("[%s] %s %d: " fmt, NVT_SPI_NAME, __func__, __LINE__, ##args)

//---Input device info.---
#define NVT_TS_NAME "NVTCapacitiveTouchScreen"
#define NVT_PEN_NAME "NVTCapacitivePen"

//---Touch info.---
#define NVT_SUPER_RESOLUTION_N 10
#if NVT_SUPER_RESOLUTION_N
#define POINT_DATA_LEN 108
#define TOUCH_MAX_WIDTH 2190 * NVT_SUPER_RESOLUTION_N
#define TOUCH_MAX_HEIGHT 3504 * NVT_SUPER_RESOLUTION_N
#define PEN_MAX_WIDTH 2190 * NVT_SUPER_RESOLUTION_N
#define PEN_MAX_HEIGHT 3504 * NVT_SUPER_RESOLUTION_N
#else
#define POINT_DATA_LEN 65
#define TOUCH_MAX_WIDTH 1200
#define TOUCH_MAX_HEIGHT 1920
#define PEN_MAX_WIDTH 2400
#define PEN_MAX_HEIGHT 3840
#endif
#define TOUCH_MAX_FINGER_NUM 10
#define TOUCH_KEY_NUM 0
#if TOUCH_KEY_NUM > 0
extern const uint16_t touch_key_array[TOUCH_KEY_NUM];
#endif
#define TOUCH_FORCE_NUM 1
//---for Pen---
#define PEN_PRESSURE_MAX (4095)
#define PEN_DISTANCE_MAX (1)
#define PEN_TILT_MIN (-60)
#define PEN_TILT_MAX (60)

#define NVT_HALL_CHECK 1

/* Enable only when module have tp reset pin and connected to host */
#define NVT_TOUCH_SUPPORT_HW_RST 0

//---Customerized func.---
#define NVT_TOUCH_PROC 1
#define NVT_TOUCH_EXT_PROC 1
#define NVT_TOUCH_MP 1
#define NVT_SAVE_TEST_DATA_IN_FILE 0
#define MT_PROTOCOL_B 1
#define NVT_FOLIO_CASE 1
#define WAKEUP_GESTURE 1
#define NVT_CUST_PROC_CMD 1
#define NVT_DPR_SWITCH 0
#define NVT_PEN_HAPTICS 1
#define NVT_HIGH_REPORT_RATE 1
#define NVT_PLATFORM_DRIVER 1
#define NVT_REPORT_PEN_ID 1
#define NVT_REPORT_PEN_MAC_ADDR 1
#define NVT_REPORT_PEN_INFO 1
#define NVT_CHARGER_NOTIFIER_CALLBACK 1
#define NVT_SUPPORT_PEN 1
#if NVT_THP_ARCH
#define THP_MISC_DEVICE_NAME "thp"
#define THP_IO_TYPE		(0xB8)
#define THP_IOCTL_CMD_GET_FRAME	_IOR(THP_IO_TYPE, 0x01, unsigned long)
#define THP_IOCTL_CMD_REPORT_DATA	_IOW(THP_IO_TYPE, 0x02, unsigned long)
#define THP_IOCTL_CMD_GET_FW_STATUS	_IOR(THP_IO_TYPE, 0x03, unsigned long)
#define THP_IOCTL_CMD_FORCE_CALIBRATE   _IO(THP_IO_TYPE, 0x04)
#define THP_IOCTL_CMD_DOZE_MODE _IO(THP_IO_TYPE, 0x05)
#define THP_IOCTL_CMD_HAPTIC_MODE _IOW(THP_IO_TYPE, 0x07, unsigned long)
#define THP_IOCTL_CMD_LCD_INFO _IOR(THP_IO_TYPE, 0x08, unsigned long)
#define NVT_EDGE_REJECT 0
#define NVT_EDGE_GRID_ZONE 0
#define NVT_PALM_MODE 0
#define NVT_PEN_TYPE 0
#define NVT_GAME_EDGE 0
#define NVT_REPORT_THRESHOLD 0
#else
#define NVT_EDGE_REJECT 1
#define NVT_EDGE_GRID_ZONE 1
#define NVT_PALM_MODE 1
#define NVT_PEN_TYPE 1
#define NVT_GAME_EDGE 1
#define NVT_REPORT_THRESHOLD 1
#endif

#if NVT_CHARGER_NOTIFIER_CALLBACK
extern int fw_info_flag;
#endif

#if WAKEUP_GESTURE
extern const uint16_t gesture_key_array[];
#endif
#define BOOT_UPDATE_FIRMWARE 1
//#define BOOT_UPDATE_FIRMWARE_NAME "csot_novatek_ts_fw.bin"
//#define BOOT_UPDATE_FIRMWARE_NAME "boe_novatek_ts_fw.bin"
//#define MP_UPDATE_FIRMWARE_NAME   "novatek_ts_mp.bin"

#if NVT_HALL_CHECK
#define NVT_HALL_WORK_DELAY 1000
#endif

#define POINT_DATA_CHECKSUM 1
#define POINT_DATA_CHECKSUM_LEN 65
#define NVT_PM_WAIT_BUS_RESUME_COMPLETE 1

//---Download firmware boost---
#define NVT_RESET_RELOAD_ATTN    1

//---ESD Protect.---
#define NVT_TOUCH_ESD_PROTECT 0
#define NVT_TOUCH_ESD_CHECK_PERIOD 1500	/* ms */
#define NVT_TOUCH_WDT_RECOVERY 1

#define CHECK_PEN_DATA_CHECKSUM 0

#if BOOT_UPDATE_FIRMWARE
#define SIZE_4KB 4096
#define FLASH_SECTOR_SIZE SIZE_4KB
#define FW_BIN_VER_OFFSET (fw_need_write_size - SIZE_4KB)
#define FW_BIN_VER_BAR_OFFSET (FW_BIN_VER_OFFSET + 1)
#define NVT_FLASH_END_FLAG_LEN 3
#define NVT_FLASH_END_FLAG_ADDR (fw_need_write_size - NVT_FLASH_END_FLAG_LEN)
#endif

#if LINUX_VERSION_CODE < KERNEL_VERSION(5, 10, 0)
#if IS_ENABLED(CONFIG_DRM_PANEL)
#define NVT_DRM_PANEL_NOTIFY 1
#elif IS_ENABLED(_MSM_DRM_NOTIFY_H_)
#define NVT_MSM_DRM_NOTIFY 1
#elif IS_ENABLED(CONFIG_FB)
#define NVT_FB_NOTIFY 1
#elif IS_ENABLED(CONFIG_HAS_EARLYSUSPEND)
#define NVT_EARLYSUSPEND_NOTIFY 1
#endif
#else /* LINUX_VERSION_CODE >= KERNEL_VERSION(5, 10, 0) */
#if IS_ENABLED(CONFIG_QCOM_PANEL_EVENT_NOTIFIER)
#define NVT_QCOM_PANEL_EVENT_NOTIFY 1
#elif IS_ENABLED(CONFIG_DRM_MEDIATEK) || IS_ENABLED(CONFIG_DRM_MEDIATEK_V2)
#define NVT_MTK_DRM_NOTIFY 1
#endif
#endif

enum TP_MODEL {
	MODEL_DEF = 0,
	MODEL_CSOT,
	MODEL_AUO,
	MODEL_BOE,
	MODEL_INX,
	MODEL_DJ,
	MODEL_TXD,
	MODEL_TM
};

#if NVT_THP_ARCH
#define EVENT_BUF_DATA_LEN  256
#define PACKET_HEADER_LEN 128
#define RAWDATA_LEN 5216
#define THP_FRAMEDATA_MAX_LEN (EVENT_BUF_DATA_LEN+PACKET_HEADER_LEN+RAWDATA_LEN)
struct thp_fw_header {
	uint16_t protocol_version;
	uint32_t checksum;
	uint32_t checksum_bar;
	uint16_t data_frame_count;
	uint16_t data_lengh;
	uint8_t display_status;
	uint8_t data_type;
	uint16_t event_flag;
};
#endif

#if NVT_CUST_PROC_CMD
struct edge_grid_zone_info {
    uint8_t degree;
    uint8_t direction;
    uint16_t y1;
    uint16_t y2;
};
#endif
#if NVT_REPORT_PEN_ID
struct penid_info {
	uint8_t results[2];
    uint8_t id[7];
    uint8_t checksum;
    uint8_t type;
    uint32_t sn;
    uint16_t vid;
    uint16_t pid;
};
#endif

struct nvt_ts_device {
	char *name;
	int bus_type;
	struct device *dev;
};
//---SPI READ/WRITE---
#define SPI_WRITE_MASK(a)	(a | 0x80)
#define SPI_READ_MASK(a)	(a & 0x7F)

#define DUMMY_BYTES (1)
#define NVT_TRANSFER_LEN	(15*1024)
#define NVT_READ_LEN		(6*1024)
#define NVT_XBUF_LEN		(NVT_TRANSFER_LEN+1+DUMMY_BYTES)

#define BOE_FW_REQUEST_NAME           "boe_novatek_ts_fw.bin"
#define DJ_FW_REQUEST_NAME            "dj_novatek_ts_fw.bin"
#define TXD_FW_REQUEST_NAME           "txd_novatek_ts_fw.bin"
#define TM_FW_REQUEST_NAME            "tm_novatek_ts_fw.bin"
#define INX_FW_REQUEST_NAME           "inx_novatek_ts_fw.bin"
#define AUO_FW_REQUEST_NAME           "auo_novatek_ts_fw.bin"
#define CSOT_FW_REQUEST_NAME          "csot_novatek_ts_fw.bin"
#define FW_REQUEST_NAME               "novatek_ts_fw.bin"

#define BOE_MP_REQUEST_NAME           "boe_novatek_ts_mp.bin"
#define DJ_MP_REQUEST_NAME            "dj_novatek_ts_mp.bin"
#define TXD_MP_REQUEST_NAME           "txd_novatek_ts_mp.bin"
#define TM_MP_REQUEST_NAME            "tm_novatek_ts_mp.bin"
#define INX_MP_REQUEST_NAME           "inx_novatek_ts_mp.bin"
#define AUO_MP_REQUEST_NAME           "auo_novatek_ts_mp.bin"
#define CSOT_MP_REQUEST_NAME          "csot_novatek_ts_mp.bin"
#define MP_REQUEST_NAME               "novatek_ts_mp.bin"

typedef enum {
	RESET_STATE_INIT = 0xA0,// IC reset
	RESET_STATE_REK,		// ReK baseline
	RESET_STATE_REK_FINISH,	// baseline is ready
	RESET_STATE_NORMAL_RUN,	// normal run
	RESET_STATE_MAX  = 0xAF
} RST_COMPLETE_STATE;

typedef enum {
    EVENT_MAP_HOST_CMD                      = 0x50,
    EVENT_MAP_HANDSHAKING_or_SUB_CMD_BYTE   = 0x51,
    EVENT_MAP_RESET_COMPLETE                = 0x60,
    EVENT_MAP_FWINFO                        = 0x78,
    EVENT_MAP_PROJECTID                     = 0x9A,
} SPI_EVENT_MAP;

typedef enum {
	NVTWRITE = 0,
	NVTREAD  = 1
} NVT_SPI_RW;

typedef enum {
	STATE_WAIT_FOR_NEXT_LOAD				= 0x00,
	STATE_RESET_ATTN_RECEIVED				= 0x01,
	STATE_LOAD_COMPLETE						= 0x02,
} HOSTDL_LOAD_STATE;

struct nvt_ts_data {
	struct spi_device *client;
	struct input_dev *input_dev;
	struct delayed_work nvt_fwu_work;
	uint16_t addr;
	int8_t phys[32];
#if IS_ENABLED(NVT_DRM_PANEL_NOTIFY)
	struct notifier_block drm_panel_notif;
#elif IS_ENABLED(NVT_MSM_DRM_NOTIFY)
	struct notifier_block drm_notif;
#elif IS_ENABLED(NVT_FB_NOTIFY)
	struct notifier_block fb_notif;
#elif IS_ENABLED(NVT_EARLYSUSPEND_NOTIFY)
	struct early_suspend early_suspend;
#elif IS_ENABLED(NVT_MTK_DRM_NOTIFY)
	struct notifier_block disp_notifier;
#endif
	uint8_t fw_ver;
	uint8_t x_num;
	uint8_t y_num;
	uint8_t max_touch_num;
	uint8_t max_button_num;
	uint32_t int_trigger_type;
	int32_t irq_gpio;
	int32_t reset_gpio;
#if NVT_FOLIO_CASE
	uint8_t fc_mode;
#endif
#if NVT_HALL_CHECK
	int32_t hall_gpio;
#endif
	int32_t cs_gpio;
	struct mutex lock;
	const struct nvt_ts_mem_map *mmap;
	uint8_t hw_crc;
	uint8_t auto_copy;
	uint8_t bld_multi_header;
	uint16_t nvt_pid;
	uint8_t *rbuf;
	uint8_t *xbuf;
	struct mutex xbuf_lock;
	bool irq_enabled;
	bool pen_support;
	bool is_cascade;
	uint8_t x_gang_num;
	uint8_t y_gang_num;
	struct input_dev *pen_input_dev;
	int8_t pen_phys[32];
	uint32_t chip_ver_trim_addr;
	uint32_t swrst_sif_addr;
	uint32_t bld_spe_pups_addr;
#ifdef CONFIG_MTK_SPI
	struct mt_chip_conf spi_ctrl;
#endif
#ifdef CONFIG_SPI_MT65XX
    struct mtk_chip_config spi_ctrl;
#endif
#if WAKEUP_GESTURE
	uint8_t gesture_mode;
#endif
#if NVT_CUST_PROC_CMD
	int32_t edge_reject_state;
	struct edge_grid_zone_info edge_grid_zone_info;
	uint8_t game_mode_state;
	uint8_t pen_state;
	uint8_t probe_state;
	uint8_t fw_pen_state;
	uint8_t haptics_state;
	uint8_t pen_wakeup_state;
	uint8_t pen_type;
	uint8_t high_report_rate_state;
	uint8_t report_threshld_state;
	uint8_t game_edge_state;
	uint8_t pen_attached_state;
#endif
#if NVT_REPORT_PEN_ID
	struct penid_info penid;
#endif
#if NVT_PM_WAIT_BUS_RESUME_COMPLETE
	bool dev_pm_suspend;
	struct completion dev_pm_resume_completion;
#endif
	HOSTDL_LOAD_STATE hostdl_load_state;
	uint8_t trim_id[NVT_ID_BYTE_MAX];
#if NVT_THP_ARCH
	uint8_t *data_buf;
	uint8_t *thp_data_buf;
	struct thp_fw_header fw_header;
	wait_queue_head_t thp_read_wait;
	bool thp_data_ready;
	struct mutex input_event_lock;
	struct mutex cmd_lock;
#endif
	int tp_module;
	char *config_fw_name;
	char *config_mp_name;
	char *module_name;
#if NVT_CHARGER_NOTIFIER_CALLBACK
        struct notifier_block notifier_charger;
        struct workqueue_struct *charger_notify_wq;
        struct work_struct update_charger;
        int usb_plug_status;
#endif
};

#if NVT_TOUCH_PROC
struct nvt_flash_data{
	rwlock_t lock;
};
#endif

#if NVT_PEN_RAW
#define LENOVO_MAX_BUFFER 32
#define MAX_IO_CONTROL_REPORT	16

enum{
    DATA_TYPE_RAW = 0
};

struct lenovo_pen_coords_buffer {
	signed char status;
	signed char tool_type;
	signed char tilt_x;
	signed char tilt_y;
	unsigned long int x;
	unsigned long int y;
	unsigned long int p;
};

struct lenovo_pen_info {
	unsigned char frame_no;
	unsigned char data_type;
	u16 frame_t;
	struct lenovo_pen_coords_buffer coords;
};

struct io_pen_report {
	unsigned char report_num;
	unsigned char reserve[3];
	struct lenovo_pen_info pen_info[MAX_IO_CONTROL_REPORT];
};

enum pen_status{
	TS_NONE,
	TS_RELEASE,
	TS_TOUCH,
};
#endif

//---extern structures---
extern struct nvt_ts_data *ts;

extern void nvt_gesture_enable(bool enable);
extern void nvt_pen_wakeup_enable(bool enable);
extern void nvt_update_firmware_work(void);
int32_t nvt_pen_wakeup_set(uint8_t status);
//---extern functions---
int32_t CTP_SPI_READ(struct spi_device *client, uint8_t *buf, uint16_t len);
int32_t CTP_SPI_WRITE(struct spi_device *client, uint8_t *buf, uint16_t len);
void nvt_bootloader_reset(void);
void nvt_eng_reset(void);
void nvt_sw_reset(void);
void nvt_sw_reset_idle(void);
void nvt_boot_ready(void);
void nvt_fw_crc_enable(void);
void nvt_tx_auto_copy_mode(void);
void nvt_read_fw_history_all(void);
int32_t nvt_update_firmware(char *firmware_name);
int32_t nvt_check_fw_reset_state(RST_COMPLETE_STATE check_reset_state);
int32_t nvt_get_fw_info(void);
int32_t nvt_clear_fw_status(void);
int32_t nvt_check_fw_status(void);
int32_t nvt_set_page(uint32_t addr);
int32_t nvt_wait_auto_copy(void);
int32_t nvt_write_addr(uint32_t addr, uint8_t data);
#if NVT_TOUCH_ESD_PROTECT
extern void nvt_esd_check_enable(uint8_t enable);
#endif /* #if NVT_TOUCH_ESD_PROTECT */
#if NVT_PLATFORM_DRIVER
int32_t nvt_ts_platform_driver_init(void);
#endif

#if NVT_PEN_RAW
void nvt_lenovo_report(enum pen_status status, uint32_t pen_x, uint32_t pen_y, uint32_t pen_tilt_x, uint32_t pen_tilt_y, uint32_t pen_pressure);
#endif

extern void nvt_pen_max_pressure_reconfig(uint8_t level);

#endif /* _LINUX_NVT_TOUCH_H */
