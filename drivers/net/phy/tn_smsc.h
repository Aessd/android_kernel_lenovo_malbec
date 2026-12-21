/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __LINUX_tn_SMSCPHY_H__
#define __LINUX_tn_SMSCPHY_H__

int tn_smsc_phy_config_intr(struct phy_device *phydev);
irqreturn_t tn_smsc_phy_handle_interrupt(struct phy_device *phydev);
int tn_smsc_phy_config_init(struct phy_device *phydev);
int tn_lan87xx_read_status(struct phy_device *phydev);
int tn_smsc_phy_get_tunable(struct phy_device *phydev,
			 struct ethtool_tunable *tuna, void *data);
int tn_smsc_phy_set_tunable(struct phy_device *phydev,
			 struct ethtool_tunable *tuna, const void *data);
int tn_smsc_phy_probe(struct phy_device *phydev);

#endif /* __LINUX_tn_SMSCPHY_H__ */
