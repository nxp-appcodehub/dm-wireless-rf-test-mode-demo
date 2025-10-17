/*
 * Copyright 2020-2023, 2025 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _WEBCONFIG_H_
#define _WEBCONFIG_H_

/*******************************************************************************
 * Definitions
 ******************************************************************************/

/* @TEST_ANCHOR */
#include <stdint.h>
#define WIFI_SECURITY_LENGTH  63

/* Common Wi-Fi parameters */
#ifndef WIFI_SSID
#define WIFI_SSID "nxp_configuration_access_point"
#endif

#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD "NXP0123456789"
#endif

#define WIFI_NETWORK_LABEL "MyWifi"

/* Parameters that apply to AP mode only */
#ifndef WIFI_AP_CHANNEL
#define WIFI_AP_CHANNEL 1
#endif

#define MAX_RETRY_TICKS 50

#ifndef HTTPD_STACKSIZE
#define HTTPD_STACKSIZE 512
#endif
#ifndef HTTPD_PRIORITY
#define HTTPD_PRIORITY DEFAULT_THREAD_PRIO
#endif

#define CONNECTION_INFO_FILENAME ("connection_info.dat")

#define WEBCONFIG_DEBUG

#ifdef WEBCONFIG_DEBUG
#define WC_DEBUG(__fmt__, ...) PRINTF(__fmt__, ##__VA_ARGS__)
#else
#define WC_DEBUG(...)
#endif


typedef struct {
    int band;
    int channel;
    int bandwidth;
    int radio_mode;
    int tx_antenna;
    int rx_antenna;
    int tx_power;
    int modulation;
    int path_id;
    int enable_tx;
    int cw_mode;
    uint32_t payload_pattern;
    int cs_mode;
    int act_sub_ch;
    char bssid[32];
    int data_rate;
    int frame_len;
    int short_preamble;
    int short_gi;
    int adv_coding;
    int tx_bf;
    int gf_mode;
    int stbc;
    int tx_rate;
    uint8_t bt_tx_power;
    uint8_t bt_fe_loss;
    uint8_t bt_channel;
    uint8_t bt_data_len;
    uint8_t bt_pkt_payload;
    uint8_t bt_phy;
    uint8_t bt_modulation_index;


    // For wlan-set-rf-tx-frame
    uint32_t txf_enable;
    uint32_t txf_data_rate;
    uint32_t txf_frame_pattern;
    uint32_t txf_frame_len;
    uint16_t txf_adjust_burst_sifs;
    uint32_t txf_burst_sifs_us;
    uint32_t txf_short_preamble;
    uint32_t txf_act_sub_ch;
    uint32_t txf_short_gi;
    uint32_t txf_adv_coding;
    uint32_t txf_tx_bf;
    uint32_t txf_gf_mode;
    uint32_t txf_stbc;
    char txf_bssid[32];

    // For wlan-set-rf-trigger-frame-cfg
    uint32_t trigger_cfg_args[34];

    // For wlan-set-rf-he-tb-tx
    uint16_t he_tb_enable;
    uint16_t he_tb_qnum;
    uint16_t he_tb_aid;
    uint16_t he_tb_mu_timer;
    int16_t he_tb_tx_power;

} RFConfig;

extern RFConfig g_rf_config;


// Flags for each command
extern int  wlan_version_flag;
extern int  wlan_mac_flag;
extern int  wlan_set_rf_test_mode_flag;
extern int  wlan_unset_rf_test_mode_flag;
extern int  wlan_set_rf_tx_antenna_flag;
extern int  wlan_get_rf_tx_antenna_flag;
extern int  wlan_set_rf_rx_antenna_flag;
extern int  wlan_get_rf_rx_antenna_flag;
extern int  wlan_set_rf_band_flag;
extern int  wlan_get_rf_band_flag;
extern int  wlan_set_rf_bandwidth_flag;
extern int  wlan_get_rf_bandwidth_flag;
extern int  wlan_set_rf_channel_flag;
extern int  wlan_get_rf_channel_flag;
extern int  wlan_set_rf_radio_mode_flag;
extern int  wlan_get_rf_radio_mode_flag;
extern int  wlan_set_rf_tx_power_flag;
extern int  wlan_set_rf_tx_cont_mode_flag;
extern int  wlan_set_rf_tx_frame_flag;
extern int  wlan_set_rf_trigger_frame_cfg_flag;
extern int  wlan_set_rf_he_tb_tx_flag;
extern int  wlan_get_and_reset_rf_per_flag;
extern int  wlan_set_rf_otp_mac_addr_flag;
extern int  wlan_get_rf_otp_mac_addr_flag;
extern int  wlan_set_rf_otp_cal_data_flag;
extern int  wlan_get_rf_otp_cal_data_flag;
extern int bt_tx_power_flag;
extern int bt_tx_test_flag;
extern int bt_rx_test_flag;
extern int Start_RFTM_mode;
extern int rf_per_interval_flag; // 0 = disabled, 1 = enabled
extern int rf_per_interval_ms; // default 10 seconds
extern int bt_end_test_flag;

extern uint32_t g_rx_tot_pkt_count;
extern uint32_t g_rx_mcast_bcast_count;
extern uint32_t g_rx_pkt_fcs_error;


#endif /* _WEBCONFIG_H_ */
