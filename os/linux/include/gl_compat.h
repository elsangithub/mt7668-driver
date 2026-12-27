/******************************************************************************
 * Centralized Linux kernel compatibility layer for MT7668 SDIO driver.
 *
 * All feature-detection flags can be overridden from the compiler command line
 * (e.g. -DMTK_HAVE_CFG80211_WDEV_CALLBACKS=1) when building against vendor or
 * distribution kernels that backport API changes independently of version.
 *****************************************************************************/
#ifndef _GL_COMPAT_H
#define _GL_COMPAT_H

#include <linux/version.h>

#ifndef MTK_CFG80211_VER
#ifdef CFG80211_VERSION_CODE
#define MTK_CFG80211_VER CFG80211_VERSION_CODE
#else
#define MTK_CFG80211_VER LINUX_VERSION_CODE
#endif
#endif

/* procfs: struct proc_ops replaced struct file_operations in Linux 5.6 */
#ifndef MTK_HAVE_PROC_OPS
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
#define MTK_HAVE_PROC_OPS 1
#else
#define MTK_HAVE_PROC_OPS 0
#endif
#endif

#if MTK_HAVE_PROC_OPS
#define MTK_PROC_OPS		struct proc_ops
#define MTK_PROC_OPEN		.proc_open
#define MTK_PROC_READ		.proc_read
#define MTK_PROC_WRITE		.proc_write
#define MTK_PROC_LSEEK		.proc_lseek
#define MTK_PROC_RELEASE	.proc_release
#else
#define MTK_PROC_OPS		struct file_operations
#define MTK_PROC_OPEN		.open
#define MTK_PROC_READ		.read
#define MTK_PROC_WRITE		.write
#define MTK_PROC_LSEEK		.llseek
#define MTK_PROC_RELEASE	.release
#endif

/* MLO links[] in cfg80211_roam_info and cfg80211_connect_resp_params (6.0+) */
#ifndef MTK_HAVE_CFG80211_LINKS
#if MTK_CFG80211_VER >= KERNEL_VERSION(6, 0, 0)
#define MTK_HAVE_CFG80211_LINKS 1
#else
#define MTK_HAVE_CFG80211_LINKS 0
#endif
#endif

/* change_beacon takes struct cfg80211_ap_update * starting in Linux 6.7 */
#ifndef MTK_HAVE_CFG80211_AP_UPDATE
#if MTK_CFG80211_VER >= KERNEL_VERSION(6, 7, 0)
#define MTK_HAVE_CFG80211_AP_UPDATE 1
#else
#define MTK_HAVE_CFG80211_AP_UPDATE 0
#endif
#endif

/* cfg80211 key/station callbacks take struct wireless_dev * (6.17+/backport) */
#ifndef MTK_HAVE_CFG80211_WDEV_CALLBACKS
#if MTK_CFG80211_VER >= KERNEL_VERSION(6, 17, 0)
#define MTK_HAVE_CFG80211_WDEV_CALLBACKS 1
#else
#define MTK_HAVE_CFG80211_WDEV_CALLBACKS 0
#endif
#endif

/* set_wiphy_params / set_tx_power take int radio_idx (6.17+/backport) */
#ifndef MTK_HAVE_CFG80211_RADIO_IDX
#if MTK_CFG80211_VER >= KERNEL_VERSION(6, 17, 0)
#define MTK_HAVE_CFG80211_RADIO_IDX 1
#else
#define MTK_HAVE_CFG80211_RADIO_IDX 0
#endif
#endif

/* remain_on_channel / mgmt_tx take u64 cookie by value (6.17+/backport) */
#ifndef MTK_HAVE_CFG80211_COOKIE_VALUE
#if MTK_CFG80211_VER >= KERNEL_VERSION(6, 17, 0)
#define MTK_HAVE_CFG80211_COOKIE_VALUE 1
#else
#define MTK_HAVE_CFG80211_COOKIE_VALUE 0
#endif
#endif

/* add_key / get_key / del_key take enum nl80211_key_type instead of bool pairwise */
#ifndef MTK_HAVE_CFG80211_KEY_TYPE
#if MTK_CFG80211_VER >= KERNEL_VERSION(6, 17, 0)
#define MTK_HAVE_CFG80211_KEY_TYPE 1
#else
#define MTK_HAVE_CFG80211_KEY_TYPE 0
#endif
#endif

/* start_radar_detection takes int link_id starting in Linux 6.12 */
#ifndef MTK_HAVE_CFG80211_RADAR_LINK_ID
#if MTK_CFG80211_VER >= KERNEL_VERSION(6, 12, 0)
#define MTK_HAVE_CFG80211_RADAR_LINK_ID 1
#else
#define MTK_HAVE_CFG80211_RADAR_LINK_ID 0
#endif
#endif

/* get_tx_power takes unsigned int link_id (6.17+/backport) */
#ifndef MTK_HAVE_CFG80211_TXPOWER_LINK_ID
#if MTK_CFG80211_VER >= KERNEL_VERSION(6, 17, 0)
#define MTK_HAVE_CFG80211_TXPOWER_LINK_ID 1
#else
#define MTK_HAVE_CFG80211_TXPOWER_LINK_ID 0
#endif
#endif

/* netdev_ops: ndo_siocdevprivate split from ndo_do_ioctl in Linux 5.15 */
#ifndef MTK_HAVE_NDO_SIOCDEVPRIVATE
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 15, 0)
#define MTK_HAVE_NDO_SIOCDEVPRIVATE 1
#else
#define MTK_HAVE_NDO_SIOCDEVPRIVATE 0
#endif
#endif

/* cfg80211_ch_switch_notify argument count across LTS series:
 *   < 6.0      : (dev, chandef)
 *   6.0 - 6.2  : (dev, chandef, link_id)
 *   6.3 - 6.8  : (dev, chandef, link_id, punct_bitmap)
 *   >= 6.9     : (dev, chandef, link_id)
 */
#ifndef MTK_CFG80211_CH_SWITCH_NOTIFY_ARGS
#if MTK_CFG80211_VER >= KERNEL_VERSION(6, 9, 0)
#define MTK_CFG80211_CH_SWITCH_NOTIFY_ARGS 3
#elif MTK_CFG80211_VER >= KERNEL_VERSION(6, 3, 0)
#define MTK_CFG80211_CH_SWITCH_NOTIFY_ARGS 4
#elif MTK_CFG80211_VER >= KERNEL_VERSION(6, 0, 0)
#define MTK_CFG80211_CH_SWITCH_NOTIFY_ARGS 3
#else
#define MTK_CFG80211_CH_SWITCH_NOTIFY_ARGS 2
#endif
#endif

#if defined(CONFIG_CFG80211) || defined(CONFIG_CFG80211_MODULE)
#include <net/cfg80211.h>
static inline void mtk_cfg80211_ch_switch_notify(struct net_device *dev,
						 struct cfg80211_chan_def *chandef)
{
#if MTK_CFG80211_CH_SWITCH_NOTIFY_ARGS == 4
	cfg80211_ch_switch_notify(dev, chandef, 0, 0);
#elif MTK_CFG80211_CH_SWITCH_NOTIFY_ARGS == 3
	cfg80211_ch_switch_notify(dev, chandef, 0);
#else
	cfg80211_ch_switch_notify(dev, chandef);
#endif
}
#endif

#endif /* _GL_COMPAT_H */
