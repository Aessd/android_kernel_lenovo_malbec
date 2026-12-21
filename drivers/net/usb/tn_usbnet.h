// SPDX-License-Identifier: GPL-2.0+
/*
* USB Networking Link Interface
*
* Copyright (C) 2000-2005 by David Brownell <dbrownell@users.sourceforge.net>
* Copyright (C) 2003-2005 David Hollis <dhollis@davehollis.com>
*/

#ifndef	__LINUX_tn_USB_USBNET_H
#define	__LINUX_tn_USB_USBNET_H

#include <linux/mii.h>
#include <linux/netdevice.h>
#include <linux/skbuff.h>
#include <linux/types.h>
#include <linux/usb.h>
#include <linux/android_kabi.h>
//#include <linux/tn_kallsyms.h>



extern int tn_usbnet_get_endpoints(struct usbnet *dev, struct usb_interface *intf);
extern int tn_usbnet_get_ethernet_addr(struct usbnet *dev, int iMACAddress);
extern int tn_usbnet_status_start(struct usbnet *dev, gfp_t mem_flags);
extern void tn_usbnet_status_stop(struct usbnet *dev);
extern void tn_usbnet_skb_return (struct usbnet *dev, struct sk_buff *skb);
extern void tn_usbnet_update_max_qlen(struct usbnet *dev);
extern int tn_usbnet_change_mtu (struct net_device *net, int new_mtu);
extern void tn_usbnet_defer_kevent (struct usbnet *dev, int work);
extern void tn_usbnet_pause_rx(struct usbnet *dev);
extern void tn_usbnet_resume_rx(struct usbnet *dev);
extern void tn_usbnet_purge_paused_rxq(struct usbnet *dev);
extern void tn_usbnet_unlink_rx_urbs(struct usbnet *dev);
extern int tn_usbnet_stop (struct net_device *net);
extern int tn_usbnet_open (struct net_device *net);
extern int tn_usbnet_get_link_ksettings_mii(struct net_device *net,
			      struct ethtool_link_ksettings *cmd);
extern int tn_usbnet_set_link_ksettings_mii(struct net_device *net,
			      const struct ethtool_link_ksettings *cmd);
extern u32 tn_usbnet_get_link (struct net_device *net);
extern int tn_usbnet_nway_reset(struct net_device *net);
extern void tn_usbnet_get_drvinfo (struct net_device *net, struct ethtool_drvinfo *info);
extern u32 tn_usbnet_get_msglevel (struct net_device *net);
extern void tn_usbnet_set_msglevel (struct net_device *net, u32 level);
extern void tn_usbnet_tx_timeout (struct net_device *net, unsigned int txqueue);
extern netdev_tx_t tn_usbnet_start_xmit (struct sk_buff *skb,
				     struct net_device *net);
extern void tn_usbnet_disconnect (struct usb_interface *intf);
extern int tn_usbnet_probe (struct usb_interface *udev, const struct usb_device_id *prod);
extern int tn_usbnet_suspend (struct usb_interface *intf, pm_message_t message);
extern int tn_usbnet_resume (struct usb_interface *intf);
extern int tn_usbnet_read_cmd(struct usbnet *dev, u8 cmd, u8 reqtype,
		    u16 value, u16 index, void *data, u16 size);
extern int tn_usbnet_write_cmd(struct usbnet *dev, u8 cmd, u8 reqtype,
		     u16 value, u16 index, const void *data, u16 size);
extern int tn_usbnet_read_cmd_nopm(struct usbnet *dev, u8 cmd, u8 reqtype,
			  u16 value, u16 index, void *data, u16 size);
extern int tn_usbnet_write_cmd_nopm(struct usbnet *dev, u8 cmd, u8 reqtype,
			  u16 value, u16 index, const void *data,
			  u16 size);
extern int tn_usbnet_write_cmd_async(struct usbnet *dev, u8 cmd, u8 reqtype,
			   u16 value, u16 index, const void *data, u16 size);
extern void tn_usbnet_device_suggests_idle(struct usbnet *dev);
extern void tn_usbnet_link_change(struct usbnet *dev, bool link, bool need_reset);

extern int tn_mii_link_ok (struct mii_if_info *mii);
extern int tn_mii_nway_restart (struct mii_if_info *mii);
extern void tn_mii_ethtool_gset(struct mii_if_info *mii, struct ethtool_cmd *ecmd);
extern void tn_mii_ethtool_get_link_ksettings(
	struct mii_if_info *mii, struct ethtool_link_ksettings *cmd);
extern int tn_mii_ethtool_sset(struct mii_if_info *mii, struct ethtool_cmd *ecmd);
extern int tn_mii_ethtool_set_link_ksettings(
	struct mii_if_info *mii, const struct ethtool_link_ksettings *cmd);
extern int tn_mii_check_gmii_support(struct mii_if_info *mii);
extern void tn_mii_check_link (struct mii_if_info *mii);
extern unsigned int tn_mii_check_media (struct mii_if_info *mii,
				     unsigned int ok_to_print,
				     unsigned int init_media);
extern int tn_generic_mii_ioctl(struct mii_if_info *mii_if,
			     struct mii_ioctl_data *mii_data, int cmd,
			     unsigned int *duplex_changed);

#endif /* __LINUX_tn_USB_USBNET_H */
