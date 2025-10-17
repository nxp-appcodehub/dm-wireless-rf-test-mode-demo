/** @file wlan_test_mode_tests.c
 *
 *  @brief  This file provides WLAN Test Mode APIs
 *
 *  Copyright 2008-2020, 2023, 2025 NXP
 *
 *  SPDX-License-Identifier: BSD-3-Clause
 *
 */

#include <wlan.h>
#include <cli.h>
#include <cli_utils.h>
#include <string.h>
#include <wm_net.h> /* for net_inet_aton */
#include <wifi.h>
#include <wlan_tests.h>
#include <stdio.h>

#include "wlan_bt_fw.h"
#include <bluetooth/hci.h>
#include <bluetooth/hci_vs.h>
#include <net/buf.h>
#include "BT_common.h"
#include "bt_pal_hci_core.h"
#include "webconfig.h"
#define LOG_BUFFER_SIZE 1024
char log_buffer[LOG_BUFFER_SIZE];
static int log_offset = 0;
#include "cred_flash_storage.h"
#include "mflash_file.h"
//#define LOG_PRINTF(...) \
//    do { \
//        log_offset += snprintf(log_buffer + log_offset, LOG_BUFFER_SIZE - log_offset, __VA_ARGS__); \
//    } while (0)
#include <stdarg.h>
#include <stdbool.h>


extern int wlan_event_callback(enum wlan_event_reason reason, void *data);

void LOG_PRINTF(const char *fmt, ...) {
    if (!log_buffer || log_offset >= LOG_BUFFER_SIZE - 1)
        return;

    va_list args;
    va_start(args, fmt);
    int written = vsnprintf(log_buffer + log_offset, LOG_BUFFER_SIZE - log_offset, fmt, args);
    va_end(args);

    if (written <= 0 || written >= LOG_BUFFER_SIZE - log_offset)
        return;

    log_offset += written;

    // Check for two consecutive null characters
    for (int i = 1; i < log_offset; i++) {
        if (log_buffer[i] == '\0' && log_buffer[i - 1] == '\0') {
            log_offset = i - 1;  // Truncate before the double null
            break;
        }
    }
}
static void set_rf_per_interval(int argc, char *argv[]) {
    if (argc != 2) {
        LOG_PRINTF("Usage: per_calculate_int <seconds>\r\n");
        return;
    }
    int seconds = atoi(argv[1]);
    if (seconds <= 0) {
        LOG_PRINTF("Invalid interval. Must be > 0\r\n");
        return;
    }
    rf_per_interval_ms = seconds * 1000;
    LOG_PRINTF("RF PER interval set to %d ms\r\n", rf_per_interval_ms);
}

#define BT_OGF_TEST 0x06

#define BT_HCI_OP_ENABLE_TEST_MODE BT_OP(BT_OGF_TEST,0x03)

#define BT_HCI_OP_LE_TEST_TX_COUNT              BT_OP(BT_OGF_VS, 0x0085)
#define BT_HCI_OP_LE_SET_TX_POWER               BT_OP(BT_OGF_VS, 0x0087)
struct bt_hci_le_config {
	uint8_t  tx_power;
	uint8_t  feloss;
} __packed;

struct bt_hci_command {
	uint16_t ogf;
	uint16_t ocf;
	uint16_t opcode;
	uint8_t param_len;
};

/*
 * NXP Test Framework (MTF) functions
 */

#if CONFIG_RF_TEST_MODE

static bool rf_test_mode = false;



static void test_wlan_version(int argc, char **argv)
{
    char *version_str;

    version_str = wlan_get_firmware_version_ext();

    LOG_PRINTF("WLAN Driver Version   : %s\r\n", WLAN_DRV_VERSION);
    LOG_PRINTF("WLAN Firmware Version : %s\r\n", version_str);
}

static void test_wlan_get_mac_address(int argc, char **argv)
{
    uint8_t sta_mac[MLAN_MAC_ADDR_LENGTH];
#if UAP_SUPPORT
    uint8_t uap_mac[MLAN_MAC_ADDR_LENGTH];
#endif

    LOG_PRINTF("MAC address\r\n");
    if (wlan_get_mac_address(sta_mac)
#if UAP_SUPPORT
        || wlan_get_mac_address_uap(uap_mac)
#endif
        )
    {
    	LOG_PRINTF("Error: unable to retrieve MAC address\r\n");
    }
    else
    {
    	LOG_PRINTF("STA MAC Address: %02X:%02X:%02X:%02X:%02X:%02X\r\n", sta_mac[0], sta_mac[1], sta_mac[2],
                     sta_mac[3], sta_mac[4], sta_mac[5]);
#if UAP_SUPPORT
    	LOG_PRINTF("uAP MAC Address: %02X:%02X:%02X:%02X:%02X:%02X\r\n", uap_mac[0], uap_mac[1], uap_mac[2],
                     uap_mac[3], uap_mac[4], uap_mac[5]);
#endif
    }
}

static void dump_wlan_set_rf_test_mode_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-set-rf-test-mode \r\n");
    LOG_PRINTF("\r\n");
}

static void dump_wlan_set_rf_test_mode(void)
{
    LOG_PRINTF("RF Test Mode is not set\r\n");
    dump_wlan_set_rf_test_mode_usage();
}

static void wlan_rf_test_mode_set(int argc, char *argv[])
{
    int ret;

    if (argc != 1)
    {
        dump_wlan_set_rf_test_mode_usage();
        return;
    }

    ret = wlan_set_rf_test_mode();
    if (ret == WM_SUCCESS)
    {
        rf_test_mode = true;
        LOG_PRINTF("RF Test Mode Set configuration successful\r\n");
    }
    else
    {
        LOG_PRINTF("RF Test Mode Set configuration failed\r\n");
        dump_wlan_set_rf_test_mode_usage();
    }
}

static void dump_wlan_unset_rf_test_mode_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-unset-rf-test-mode \r\n");
    LOG_PRINTF("\r\n");
}

static void wlan_rf_test_mode_unset(int argc, char *argv[])
{
    int ret;

    if (argc != 1)
    {
        dump_wlan_unset_rf_test_mode_usage();
        return;
    }

    ret = wlan_unset_rf_test_mode();
    if (ret == WM_SUCCESS)
    {
        rf_test_mode = false;
        LOG_PRINTF("RF Test Mode Unset configuration successful\r\n");
    }
    else
    {
        LOG_PRINTF("RF Test Mode Unset configuration failed\r\n");
        dump_wlan_unset_rf_test_mode_usage();
    }
}

static void dump_wlan_set_channel_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-set-rf-channel <channel> \r\n");
    LOG_PRINTF("\r\n");
}

static void dump_wlan_set_radio_mode_usage()
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-set-rf-radio-mode <radio_mode> \r\n");
    LOG_PRINTF("0: set the radio in power down mode\r\n");
    LOG_PRINTF("3: sets the radio in 5GHz band, 1X1 mode(path A)\r\n");
    LOG_PRINTF("11: sets the radio in 2.4GHz band, 1X1 mode(path A)\r\n");
    LOG_PRINTF("\r\n");
}

static void wlan_rf_channel_set(int argc, char *argv[])
{
    int ret;
    uint8_t channel;

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 2)
    {
        dump_wlan_set_channel_usage();
        return;
    }

    channel = strtol(argv[1], NULL, 10);

    ret = wlan_set_rf_channel(channel);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("Channel configuration successful\r\n");
    }
    else
    {
        LOG_PRINTF("Channel configuration failed\r\n");
        dump_wlan_set_channel_usage();
    }
}

static void dump_wlan_get_radio_mode_usage()
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-get-rf-radio-mode \r\n");
}

static void wlan_rf_radio_mode_get(int argc, char *argv[])
{
    int ret;
    uint8_t radio_mode;

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 1)
    {
        dump_wlan_get_radio_mode_usage();
        return;
    }

    ret = wlan_get_rf_radio_mode(&radio_mode);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("Configured radio mode is: %d\r\n", radio_mode);
    }
    else
    {
        LOG_PRINTF("Radio mode configuration read failed\r\n");
        dump_wlan_get_radio_mode_usage();
    }
}

static void dump_wlan_get_channel_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-get-rf-channel \r\n");
}

static void wlan_rf_channel_get(int argc, char *argv[])
{
    int ret;
    uint8_t channel;

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 1)
    {
        dump_wlan_get_channel_usage();
        return;
    }

    ret = wlan_get_rf_channel(&channel);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("Configured channel is: %d\r\n", channel);
    }
    else
    {
        LOG_PRINTF("Channel configuration read failed\r\n");
        dump_wlan_get_channel_usage();
    }
}

static void dump_wlan_set_rf_band_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-set-rf-band <band> \r\n");
#if CONFIG_5GHz_SUPPORT
    LOG_PRINTF("band: 0=2.4G, 1=5G \r\n");
#else
    LOG_PRINTF("band: 0=2.4G \r\n");
#endif
    LOG_PRINTF("\r\n");
}

static void wlan_rf_band_set(int argc, char *argv[])
{
    int ret;
    uint8_t band;

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 2)
    {
        dump_wlan_set_rf_band_usage();
        return;
    }

    band = strtol(argv[1], NULL, 10);

    if (band != 0U
#if CONFIG_5GHz_SUPPORT
        && band != 1U
#endif
    )
    {
        dump_wlan_set_rf_band_usage();
        return;
    }

    ret = wlan_set_rf_band(band);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("RF Band configuration successful\r\n");
    }
    else
    {
        LOG_PRINTF("RF Band configuration failed\r\n");
        dump_wlan_set_rf_band_usage();
    }
}

static void dump_wlan_get_rf_band_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-get-rf-band \r\n");
}

static void wlan_rf_band_get(int argc, char *argv[])
{
    int ret;
    uint8_t band;

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 1)
    {
        dump_wlan_get_rf_band_usage();
        return;
    }

    ret = wlan_get_rf_band(&band);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("Configured RF Band is: %s\r\n", band ? "5G" : "2.4G");
    }
    else
    {
        LOG_PRINTF("RF Band configuration read failed\r\n");
        dump_wlan_get_rf_band_usage();
    }
}

static void dump_wlan_set_bandwidth_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-set-bandwidth <bandwidth> \r\n");
    LOG_PRINTF("\r\n");
    LOG_PRINTF("\t<bandwidth>: \r\n");
    LOG_PRINTF("\t        0: 20MHz\r\n");
#if CONFIG_5GHz_SUPPORT
    LOG_PRINTF("\t        1: 40MHz\r\n");
#endif
#if CONFIG_11AC
    LOG_PRINTF("\t        4: 80MHz\r\n");
#endif
    LOG_PRINTF("\r\n");
}

static void wlan_rf_bandwidth_set(int argc, char *argv[])
{
    int ret;
    uint8_t bandwidth;

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 2)
    {
        dump_wlan_set_bandwidth_usage();
        return;
    }

    bandwidth = strtol(argv[1], NULL, 10);

    ret = wlan_set_rf_bandwidth(bandwidth);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("Bandwidth configuration successful\r\n");
    }
    else
    {
        LOG_PRINTF("Bandwidth configuration failed\r\n");
        dump_wlan_set_bandwidth_usage();
    }
}

static void dump_wlan_get_bandwidth_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-get-rf-bandwidth \r\n");
}

static void wlan_rf_bandwidth_get(int argc, char *argv[])
{
    int ret;
    uint8_t bandwidth;

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 1)
    {
        dump_wlan_get_bandwidth_usage();
        return;
    }

    ret = wlan_get_rf_bandwidth(&bandwidth);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("Configured bandwidth is: %s\r\n", bandwidth == 0 ? "20MHz" : bandwidth == 1U ? "40MHz" : "80MHz");
    }
    else
    {
        LOG_PRINTF("Bandwidth configuration read failed\r\n");
        dump_wlan_get_bandwidth_usage();
    }
}

static void dump_wlan_get_and_reset_per_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-get-rf-per \r\n");
}
/*

static void wlan_rf_per_get(int argc, char *argv[])
{
    int ret;
    uint32_t rx_tot_pkt_count, rx_mcast_bcast_count, rx_pkt_fcs_error;

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 1)
    {
        dump_wlan_get_and_reset_per_usage();
        return;
    }

    ret = wlan_get_rf_per(&rx_tot_pkt_count, &rx_mcast_bcast_count, &rx_pkt_fcs_error);
    if (ret == WM_SUCCESS)
    {
        (void)PRINTF("PER is as below: \r\n");
        (void)PRINTF("  Total Rx Packet Count                    : %d\r\n", rx_tot_pkt_count);
        (void)PRINTF("  Total Rx Multicast/Broadcast Packet Count: %d\r\n", rx_mcast_bcast_count);
        (void)PRINTF("  Total Rx Packets with FCS error          : %d\r\n", rx_pkt_fcs_error);

        // Store in global variables
        g_rx_tot_pkt_count = rx_tot_pkt_count;
        g_rx_mcast_bcast_count = rx_mcast_bcast_count;
        g_rx_pkt_fcs_error = rx_pkt_fcs_error;

    }
    else
    {
        LOG_PRINTF("PER configuration read failed\r\n");
        dump_wlan_get_and_reset_per_usage();
    }
}
*/

static void wlan_rf_per_get(int argc, char *argv[])
{
 int ret;
 uint32_t rx_tot_pkt_count, rx_mcast_bcast_count, rx_pkt_fcs_error;

 if (!rf_test_mode)
 {
 dump_wlan_set_rf_test_mode();
 return;
 }

 if (argc != 1)
 {
 dump_wlan_get_and_reset_per_usage();
 return;
 }

 ret = wlan_get_rf_per(&rx_tot_pkt_count, &rx_mcast_bcast_count, &rx_pkt_fcs_error);
 if (ret == WM_SUCCESS)
 {
 (void)PRINTF("PER is as below: \r\n");
 (void)PRINTF(" Total Rx Packet Count : %d\r\n", rx_tot_pkt_count);
 (void)PRINTF(" Total Rx Multicast/Broadcast Packet Count: %d\r\n", rx_mcast_bcast_count);
 (void)PRINTF(" Total Rx Packets with FCS error : %d\r\n", rx_pkt_fcs_error);

 // Store in global variables
 g_rx_tot_pkt_count = rx_tot_pkt_count;
 g_rx_mcast_bcast_count = rx_mcast_bcast_count;
 g_rx_pkt_fcs_error = rx_pkt_fcs_error;

 // Format and append to log
 char log_entry[PER_LOG_ENTRY_SIZE];
 snprintf(log_entry, sizeof(log_entry),
 "PER is as below:\n"
 " Total Rx Packet Count: %lu\n"
 " Total Rx Multicast/Broadcast Packet Count: %lu\n"
 " Total Rx Packets with FCS error: %lu\n",
 rx_tot_pkt_count, rx_mcast_bcast_count, rx_pkt_fcs_error);

 append_per_log_entry(log_entry);
PRINTF("wlan_rf_per_get at %s ", log_entry);
 }
 else
 {
 LOG_PRINTF("PER configuration read failed\r\n");
 dump_wlan_get_and_reset_per_usage();
 }
}

static void dump_wlan_set_tx_cont_mode_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF(
        "wlan-set-rf-tx-cont-mode <enable_tx> <cw_mode> <payload_pattern> <cs_mode> <act_sub_ch> <tx_rate> \r\n");
    LOG_PRINTF("Enable                (0:disable, 1:enable)\r\n");
    LOG_PRINTF("Continuous Wave Mode  (0:disable, 1:enable)\r\n");
    LOG_PRINTF("Payload Pattern       (0 to 0xFFFFFFFF) (Enter hexadecimal value)\r\n");
    LOG_PRINTF("CS Mode               (Applicable only when continuous wave is disabled) (0:disable, 1:enable)\r\n");
    LOG_PRINTF("Active SubChannel     (0:low, 1:upper, 3:both)\r\n");
    LOG_PRINTF("Tx Data Rate          (Rate Index corresponding to legacy/HT/VHT rates)\r\n");
    LOG_PRINTF("\r\n");
    LOG_PRINTF("To Disable:\r\n");
#if defined(SD9177) || defined(IW610)
    LOG_PRINTF("Set all parameters with expected values\r\n");
#else
    LOG_PRINTF("  In Continuous Wave Mode:\r\n");
    LOG_PRINTF("    Step1: wlan-set-rf-tx-cont-mode 0 1 0 0 0 0 \r\n");
    LOG_PRINTF("    Step2: wlan-set-rf-tx-cont-mode 0 \r\n");
    LOG_PRINTF("  In none continuous Wave Mode:\r\n");
    LOG_PRINTF("    Step1: wlan-set-rf-tx-cont-mode 0 \r\n");
#endif
    LOG_PRINTF("\r\n");
}

static void wlan_rf_tx_cont_mode_set(int argc, char *argv[])
{
    int ret;
    uint32_t enable_tx, cw_mode, payload_pattern, cs_mode, act_sub_ch, tx_rate;

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc == 2 && strtol(argv[1], NULL, 10) == 0)
    {
        enable_tx       = 0;
        cw_mode         = 0;
        payload_pattern = 0;
        cs_mode         = 0;
        act_sub_ch      = 0;
        tx_rate         = 0;
        goto disable;
    }
    else if (argc != 7)
    {
        dump_wlan_set_tx_cont_mode_usage();
        return;
    }
    else
    { /*Do nothing*/
    }

    enable_tx       = strtol(argv[1], NULL, 10);
    cw_mode         = strtol(argv[2], NULL, 10);
    errno           = 0;
    payload_pattern = strtol(argv[3], NULL, 16);
    if (errno != 0)
    {
        LOG_PRINTF("Error during strtoul errno:%d", errno);
    }
    cs_mode    = strtol(argv[4], NULL, 10);
    act_sub_ch = strtol(argv[5], NULL, 10);
    tx_rate    = strtol(argv[6], NULL, 10);

disable:
    ret = wlan_set_rf_tx_cont_mode(enable_tx, cw_mode, payload_pattern, cs_mode, act_sub_ch, tx_rate);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("Tx continuous configuration successful\r\n");
        LOG_PRINTF("  Enable                : %s\r\n", enable_tx ? "enable" : "disable");
        LOG_PRINTF("  Continuous Wave Mode  : %s\r\n", cw_mode ? "enable" : "disable");
        LOG_PRINTF("  Payload Pattern       : 0x%08X\r\n", payload_pattern);
        LOG_PRINTF("  CS Mode               : %s\r\n", cs_mode ? "enable" : "disable");
        LOG_PRINTF("  Active SubChannel     : %s\r\n", act_sub_ch == 0U ? "low" :
                                                         act_sub_ch == 1U ? "upper" :
                                                                            "both");
        LOG_PRINTF("  Tx Data Rate          : %d\r\n", tx_rate);
    }
    else
    {
        LOG_PRINTF("Tx continuous configuration failed\r\n");
        dump_wlan_set_tx_cont_mode_usage();
    }
}

static void dump_wlan_set_tx_antenna_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-set-rf-tx-antenna <antenna> \r\n");
    LOG_PRINTF("antenna: 1=Main, 2=Aux \r\n");
    LOG_PRINTF("\r\n");
}

static void wlan_rf_tx_antenna_set(int argc, char *argv[])
{
    int ret;
    uint8_t ant;

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 2)
    {
        dump_wlan_set_tx_antenna_usage();
        return;
    }

    ant = strtol(argv[1], NULL, 10);

    if (ant != 1U && ant != 2U)
    {
        dump_wlan_set_tx_antenna_usage();
        return;
    }

    ret = wlan_set_rf_tx_antenna(ant);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("Tx Antenna configuration successful\r\n");
    }
    else
    {
        LOG_PRINTF("Tx Antenna configuration failed\r\n");
        dump_wlan_set_tx_antenna_usage();
    }
}

static void dump_wlan_get_tx_antenna_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-get-rf-tx-antenna \r\n");
}

static void wlan_rf_tx_antenna_get(int argc, char *argv[])
{
    int ret;
    uint8_t ant;

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 1)
    {
        dump_wlan_get_tx_antenna_usage();
        return;
    }

    ret = wlan_get_rf_tx_antenna(&ant);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("Configured Tx Antenna is: %s\r\n", ant == 1U ? "Main" : "Aux");
    }
    else
    {
        LOG_PRINTF("Tx Antenna configuration read failed\r\n");
        dump_wlan_get_tx_antenna_usage();
    }
}

static void dump_wlan_set_rx_antenna_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-set-rf-rx-antenna <antenna> \r\n");
    LOG_PRINTF("antenna: 1=Main, 2=Aux \r\n");
    LOG_PRINTF("\r\n");
}

static void wlan_rf_rx_antenna_set(int argc, char *argv[])
{
    int ret;
    uint8_t ant;

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 2)
    {
        dump_wlan_set_rx_antenna_usage();
        return;
    }

    ant = strtol(argv[1], NULL, 10);

    if (ant != 1U && ant != 2U)
    {
        dump_wlan_set_rx_antenna_usage();
        return;
    }

    ret = wlan_set_rf_rx_antenna(ant);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("Rx Antenna configuration successful\r\n");
    }
    else
    {
        LOG_PRINTF("Rx Antenna configuration failed\r\n");
        dump_wlan_set_rx_antenna_usage();
    }
}

static void dump_wlan_get_rx_antenna_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-get-rf-rx-antenna \r\n");
}

static void wlan_rf_rx_antenna_get(int argc, char *argv[])
{
    int ret;
    uint8_t ant;

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 1)
    {
        dump_wlan_get_rx_antenna_usage();
        return;
    }

    ret = wlan_get_rf_rx_antenna(&ant);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("Configured Rx Antenna is: %s\r\n", ant == 1U ? "Main" : "Aux");
    }
    else
    {
        LOG_PRINTF("Rx Antenna configuration read failed\r\n");
        dump_wlan_get_rx_antenna_usage();
    }
}

static void dump_wlan_set_tx_power_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-set-rf-tx-power <tx_power> <modulation> <path_id> \r\n");
#ifdef RW610
    LOG_PRINTF("Power       (0 to 20 dBm)\r\n");
#else
    LOG_PRINTF("Power       (0 to 24 dBm)\r\n");
#endif
    LOG_PRINTF("Modulation  (0: CCK, 1:OFDM, 2:MCS)\r\n");
    LOG_PRINTF("Path ID     (0: PathA, 1:PathB, 2:PathA+B)\r\n");
    LOG_PRINTF("\r\n");
}

#if !defined(SD8978) && !defined(SD8987) && !defined(SD9177) && !defined(SD8801) && !defined(IW610)
/*
 *  @brief PowerLevelToDUT11Bits
 *
 *  @param Pwr		A user txpwr values of type int
 *  @param PowerLevel	A Pointer of uint32 type for converted txpwr vals
 *  @return		nothing just exit
 */
static void PowerLevelToDUT11Bits(int Pwr, uint32_t *PowerLevel)
{
    int Z = 0;

    if ((Pwr > 64) || (Pwr < -64))
        return;

    Z = (int)(Pwr * 16);
    if (Z < 0)
    {
        Z = Z + (1 << 11);
    }
    (*PowerLevel) = (uint32_t)Z;

    return;
}
#endif

static void wlan_rf_tx_power_set(int argc, char *argv[])
{
    int ret;
    uint32_t power;
    uint8_t mod;
    uint8_t path_id;
#if !defined(SD8978) && !defined(SD8987) && !defined(SD9177) && !defined(SD8801) && !defined(IW610)
    uint32_t power_converted = 0xffffffff;
#endif

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 4)
    {
        dump_wlan_set_tx_power_usage();
        return;
    }

    power   = strtol(argv[1], NULL, 10);
    mod     = strtol(argv[2], NULL, 10);
    path_id = strtol(argv[3], NULL, 10);

#ifdef RW610
    if (power > 20U)
#else
    if (power > 24U)
#endif
    {
        dump_wlan_set_tx_power_usage();
        return;
    }

    if (mod != 0U && mod != 1U && mod != 2U)
    {
        dump_wlan_set_tx_power_usage();
        return;
    }

    if (path_id != 0U && path_id != 1U && path_id != 2U)
    {
        dump_wlan_set_tx_power_usage();
        return;
    }

#if !defined(SD8978) && !defined(SD8987) && !defined(SD9177) && !defined(SD8801) && !defined(IW610)
    /* We need to convert user power vals including -ve vals as per labtool */
    PowerLevelToDUT11Bits((int)power, &power_converted);
    ret = wlan_set_rf_tx_power(power_converted, mod, path_id);
#else
    ret = wlan_set_rf_tx_power(power, mod, path_id);
#endif
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("Tx Power configuration successful\r\n");
        LOG_PRINTF("  Power         : %d dBm\r\n", power);
        LOG_PRINTF("  Modulation    : %s\r\n", mod == 0 ? "CCK" : mod == 1 ? "OFDM" : "MCS");
        LOG_PRINTF("  Path ID       : %s\r\n", path_id == 0 ? "PathA" : path_id == 1 ? "PathB" : "PathA+B");
    }
    else
    {
        LOG_PRINTF("Tx Power configuration failed\r\n");
        dump_wlan_set_tx_power_usage();
    }
}

static void dump_wlan_set_tx_frame_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF(
        "wlan-set-rf-tx-frame <start> <data_rate> <frame_pattern> <frame_len> <adjust_burst_sifs> <burst_sifs_in_us> "
        "<short_preamble> <act_sub_ch> <short_gi> <adv_coding> <tx_bf> <gf_mode> <stbc> <bssid>\r\n");
    LOG_PRINTF("Enable                 (0:disable, 1:enable)\r\n");
    LOG_PRINTF(
        "Tx Data Rate           (Rate Index corresponding to legacy/HT/VHT rates)(Enter hexadecimal value)\r\n");
    LOG_PRINTF("Payload Pattern        (0 to 0xFFFFFFFF) (Enter hexadecimal value)\r\n");
    LOG_PRINTF("Payload Length         (1 to 0x400) (Enter hexadecimal value)\r\n");
    LOG_PRINTF("Adjust Burst SIFS3 Gap (0:disable, 1:enable)\r\n");
    LOG_PRINTF("Burst SIFS in us       (0 to 255us)\r\n");
    LOG_PRINTF("Short Preamble         (0:disable, 1:enable)\r\n");
    LOG_PRINTF("Active SubChannel      (0:low, 1:upper, 3:both)\r\n");
    LOG_PRINTF("Short GI               (0:disable, 1:enable)\r\n");
    LOG_PRINTF("Adv Coding             (0:disable, 1:enable)\r\n");
    LOG_PRINTF("Beamforming            (0:disable, 1:enable)\r\n");
    LOG_PRINTF("GreenField Mode        (0:disable, 1:enable)\r\n");
    LOG_PRINTF("STBC                   (0:disable, 1:enable)\r\n");
    LOG_PRINTF("BSSID                  (xx:xx:xx:xx:xx:xx)\r\n");
    LOG_PRINTF("\r\n");
    LOG_PRINTF("To Disable:\r\n");
    LOG_PRINTF("wlan-set-rf-tx-frame 0\r\n");
    LOG_PRINTF("\r\n");
}

static void wlan_rf_tx_frame_set(int argc, char *argv[])
{
    int ret;
    uint32_t enable;
    uint32_t data_rate;
    uint32_t frame_pattern;
    uint32_t frame_length;
    uint16_t adjust_burst_sifs;
    uint32_t burst_sifs_in_us;
    uint32_t short_preamble;
    uint32_t act_sub_ch;
    uint32_t short_gi;
    uint32_t adv_coding;
    uint32_t tx_bf;
    uint32_t gf_mode;
    uint32_t stbc;
    uint8_t bssid[MLAN_MAC_ADDR_LENGTH];

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc == 2 && strtol(argv[1], NULL, 10) == 0)
    {
        enable            = 0;
        data_rate         = 0;
        frame_pattern     = 0;
        frame_length      = 1;
        adjust_burst_sifs = 0;
        burst_sifs_in_us  = 0;
        short_preamble    = 0;
        act_sub_ch        = 0;
        short_gi          = 0;
        adv_coding        = 0;
        tx_bf             = 0;
        gf_mode           = 0;
        stbc              = 0;
        (void)memset(bssid, 0, MLAN_MAC_ADDR_LENGTH);
        goto disable;
    }
    else if (argc != 15)
    {
        dump_wlan_set_tx_frame_usage();
        return;
    }

    enable        = strtol(argv[1], NULL, 10);
    data_rate     = strtol(argv[2], NULL, 16);
    errno         = 0;
    frame_pattern = strtoul(argv[3], NULL, 16);
    if (errno != 0)
    {
        LOG_PRINTF("Error during strtoul errno:%d", errno);
    }
    errno        = 0;
    frame_length = strtol(argv[4], NULL, 16);
    if (errno != 0)
    {
        LOG_PRINTF("Error during strtoul errno:%d", errno);
    }
    adjust_burst_sifs = strtol(argv[5], NULL, 10);
    burst_sifs_in_us  = strtol(argv[6], NULL, 10);
    short_preamble    = strtol(argv[7], NULL, 10);
    act_sub_ch        = strtol(argv[8], NULL, 10);
    short_gi          = strtol(argv[9], NULL, 10);
    adv_coding        = strtol(argv[10], NULL, 10);
    tx_bf             = strtol(argv[11], NULL, 10);
    gf_mode           = strtol(argv[12], NULL, 10);
    stbc              = strtol(argv[13], NULL, 10);
    ret               = get_mac((const char *)argv[14], (char *)bssid, ':');
    if (ret != 0U)
    {
        dump_wlan_set_tx_frame_usage();
        return;
    }

    if (enable > 1U || frame_length < 1 || frame_length > 0x400U || burst_sifs_in_us > 255U || short_preamble > 1U ||
        act_sub_ch == 2 || act_sub_ch > 3 || short_gi > 1U || adv_coding > 1U || tx_bf > 1U || gf_mode > 1U ||
        stbc > 1U)
    {
        dump_wlan_set_tx_frame_usage();
        return;
    }

disable:
    ret = wlan_set_rf_tx_frame(enable, data_rate, frame_pattern, frame_length, adjust_burst_sifs, burst_sifs_in_us,
                               short_preamble, act_sub_ch, short_gi, adv_coding, tx_bf, gf_mode, stbc, bssid);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("Tx Frame configuration successful\r\n");
        LOG_PRINTF("  Enable                    : %s\r\n", enable ? "enable" : "disable");
        LOG_PRINTF("  Tx Data Rate              : %d\r\n", data_rate);
        LOG_PRINTF("  Payload Pattern           : 0x%X\r\n", frame_pattern);
        LOG_PRINTF("  Payload Length            : 0x%X\r\n", frame_length);
        LOG_PRINTF("  Adjust Burst SIFS3 Gap    : %s\r\n", adjust_burst_sifs ? "enable" : "disable");
        LOG_PRINTF("  Burst SIFS in us          : %d us\r\n", burst_sifs_in_us);
        LOG_PRINTF("  Short Preamble            : %s\r\n", short_preamble ? "enable" : "disable");
        LOG_PRINTF("  Active SubChannel         : %s\r\n", act_sub_ch == 0U ? "low" :
                                                             act_sub_ch == 1U ? "upper" :
                                                                                "both");
        LOG_PRINTF("  Short GI                  : %s\r\n", short_gi ? "enable" : "disable");
        LOG_PRINTF("  Adv Coding                : %s\r\n", adv_coding ? "enable" : "disable");
        LOG_PRINTF("  Beamforming               : %s\r\n", tx_bf ? "enable" : "disable");
        LOG_PRINTF("  GreenField Mode           : %s\r\n", gf_mode ? "enable" : "disable");
        LOG_PRINTF("  STBC                      : %s\r\n", stbc ? "enable" : "disable");
        LOG_PRINTF("  BSSID                     : ");
        print_mac((const char *)bssid);
        LOG_PRINTF("\r\n");
    }
    else
    {
        LOG_PRINTF("Tx Frame configuration failed\r\n");
        dump_wlan_set_tx_frame_usage();
    }
}

static void dump_wlan_set_rf_trigger_frame_cfg_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF(
        "wlan-set-rf-trigger-frame-cfg <Enable_tx> <Standalone_hetb> <FRAME_CTRL_TYPE> <FRAME_CTRL_SUBTYPE> "
        "<FRAME_DURATION>"
        "<TriggerType> <UlLen> <MoreTF> <CSRequired> <UlBw> <LTFType> <LTFMode>"
        "<LTFSymbol> <UlSTBC> <LdpcESS> <ApTxPwr> <PreFecPadFct> <PeDisambig> <SpatialReuse>"
        "<Doppler> <HeSig2> <AID12> <RUAllocReg> <RUAlloc> <UlCodingType> <UlMCS> <UlDCM>"
        "<SSAlloc> <UlTargetRSSI> <MPDU_MU_SF> <TID_AL> <AC_PL> <Pref_AC>\r\n");
    LOG_PRINTF("Enable_tx                   (Enable/Disable trigger frame transmission)\r\n");
    LOG_PRINTF("Standalone_hetb             (Enable/Disable Standalone HE TB support.)\r\n");
    LOG_PRINTF("FRAME_CTRL_TYPE             (Frame control type)\r\n");
    LOG_PRINTF("FRAME_CTRL_SUBTYPE          (Frame control subtype)\r\n");
    LOG_PRINTF("FRAME_DURATION              (Max Duration time)\r\n");
    LOG_PRINTF("TriggerType                 (Identifies the Trigger frame variant and its encoding)\r\n");
    LOG_PRINTF(
        "UlLen                       (Indicates the value of the L-SIG LENGTH field of the solicited HE TB PPDU)\r\n");
    LOG_PRINTF(
        "MoreTF                      (Indicates whether a subsequent Trigger frame is scheduled for transmission)\r\n");
    LOG_PRINTF(
        "CSRequired                  (Required to use ED to sense the medium and to consider the medium state and the "
        "NAV in determining whether to respond)\r\n");
    LOG_PRINTF("UlBw                        (Indicates the bandwidth in the HE-SIG-A field of the HE TB PPDU)\r\n");
    LOG_PRINTF("LTFType                     (Indicates the LTF type of the HE TB PPDU response)\r\n");
    LOG_PRINTF("LTFMode                     (Indicates the LTF mode for an HE TB PPDU)\r\n");
    LOG_PRINTF("LTFSymbol                   (Indicates the number of LTF symbols present in the HE TB PPDU)\r\n");
    LOG_PRINTF(
        "UlSTBC                      (Indicates the status of STBC encoding for the solicited HE TB PPDUs)\r\n");
    LOG_PRINTF("LdpcESS                     (Indicates the status of the LDPC extra symbol segment)\r\n");
    LOG_PRINTF(
        "ApTxPwr                     (Indicates the AP’s combined transmit power at the transmit antenna connector of "
        "all the antennas used to transmit the triggering PPDU)\r\n");
    LOG_PRINTF("PreFecPadFct                (Indicates the pre-FEC padding factor)\r\n");
    LOG_PRINTF("PeDisambig                  (Indicates PE disambiguity)\r\n");
    LOG_PRINTF(
        "SpatialReuse                (Carries the values to be included in the Spatial Reuse fields in the HE-SIG-A "
        "field of the solicited HE TB PPDUs)\r\n");
    LOG_PRINTF("Doppler                     (Indicate that a midamble is present in the HE TB PPDU)\r\n");
    LOG_PRINTF(
        "HeSig2                      (Carries the value to be included in the Reserved field in the HE-SIG-A2 subfield "
        "of the solicited HE TB PPDUs)\r\n");
    LOG_PRINTF(
        "AID12                       (If set to 0 allocates one or more contiguous RA-RUs for associated STAs)\r\n");
    LOG_PRINTF("RUAllocReg                  (RUAllocReg)\r\n");
    LOG_PRINTF("RUAlloc                     (Identifies the size and the location of the RU)\r\n");
    LOG_PRINTF("UlCodingType                (Indicates the code type of the solicited HE TB PPDU)\r\n");
    LOG_PRINTF("UlMCS                       (Indicates the HE-MCS of the solicited HE TB PPDU)\r\n");
    LOG_PRINTF("UlDCM                       (Indicates DCM of the solicited HE TB PPDU)\r\n");
    LOG_PRINTF("SSAlloc                     (Indicates the spatial streams of the solicited HE TB PPDU)\r\n");
    LOG_PRINTF("UlTargetRSSI                (Indicates the expected receive signal power)\r\n");
    LOG_PRINTF(
        "MPDU_MU_SF                  (Used for calculating the value by which the minimum MPDU start spacing is "
        "multiplied)\r\n");
    LOG_PRINTF(
        "TID_AL                      (Indicates the MPDUs allowed in an A-MPDU carried in the HE TB PPDU and the "
        "maximum number of TIDs that can be aggregated by the STA in the A-MPDU)\r\n");
    LOG_PRINTF("AC_PL                       (Reserved)\r\n");
    LOG_PRINTF(
        "Pref_AC                     (Indicates the lowest AC that is recommended for aggregation of MPDUs in the "
        "A-MPDU contained in the HE TB PPDU sent as a response to the Trigger frame)\r\n");
}

static void wlan_set_rf_trigger_frame_cfg(int argc, char *argv[])
{
    int ret;
    uint32_t Enable_tx;
    uint32_t Standalone_hetb;
    uint8_t FRAME_CTRL_TYPE;
    uint8_t FRAME_CTRL_SUBTYPE;
    uint16_t FRAME_DURATION;
    uint64_t TriggerType;
    uint64_t UlLen;
    uint64_t MoreTF;
    uint64_t CSRequired;
    uint64_t UlBw;
    uint64_t LTFType;
    uint64_t LTFMode;
    uint64_t LTFSymbol;
    uint64_t UlSTBC;
    uint64_t LdpcESS;
    uint64_t ApTxPwr;
    uint64_t PreFecPadFct;
    uint64_t PeDisambig;
    uint64_t SpatialReuse;
    uint64_t Doppler;
    uint64_t HeSig2;
    uint32_t AID12;
    uint32_t RUAllocReg;
    uint32_t RUAlloc;
    uint32_t UlCodingType;
    uint32_t UlMCS;
    uint32_t UlDCM;
    uint32_t SSAlloc;
    uint8_t UlTargetRSSI;
    uint8_t MPDU_MU_SF;
    uint8_t TID_AL;
    uint8_t AC_PL;
    uint8_t Pref_AC;

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 34)
    {
        dump_wlan_set_rf_trigger_frame_cfg_usage();
        return;
    }

    Enable_tx          = strtol(argv[1], NULL, 10);
    Standalone_hetb    = strtol(argv[2], NULL, 10);
    FRAME_CTRL_TYPE    = strtol(argv[3], NULL, 10);
    FRAME_CTRL_SUBTYPE = strtol(argv[4], NULL, 10);
    FRAME_DURATION     = strtol(argv[5], NULL, 10);
    TriggerType        = strtol(argv[6], NULL, 10);
    UlLen              = strtol(argv[7], NULL, 10);
    MoreTF             = strtol(argv[8], NULL, 10);
    CSRequired         = strtol(argv[9], NULL, 10);
    UlBw               = strtol(argv[10], NULL, 10);
    LTFType            = strtol(argv[11], NULL, 10);
    LTFMode            = strtol(argv[12], NULL, 10);
    LTFSymbol          = strtol(argv[13], NULL, 10);
    UlSTBC             = strtol(argv[14], NULL, 10);
    LdpcESS            = strtol(argv[15], NULL, 10);
    ApTxPwr            = strtol(argv[16], NULL, 10);
    PreFecPadFct       = strtol(argv[17], NULL, 10);
    PeDisambig         = strtol(argv[18], NULL, 10);
    SpatialReuse       = strtol(argv[19], NULL, 10);
    Doppler            = strtol(argv[20], NULL, 10);
    HeSig2             = strtol(argv[21], NULL, 10);
    AID12              = strtol(argv[22], NULL, 10);
    RUAllocReg         = strtol(argv[23], NULL, 10);
    RUAlloc            = strtol(argv[24], NULL, 10);
    UlCodingType       = strtol(argv[25], NULL, 10);
    UlMCS              = strtol(argv[26], NULL, 10);
    UlDCM              = strtol(argv[27], NULL, 10);
    SSAlloc            = strtol(argv[28], NULL, 10);
    UlTargetRSSI       = strtol(argv[29], NULL, 10);
    MPDU_MU_SF         = strtol(argv[30], NULL, 10);
    TID_AL             = strtol(argv[31], NULL, 10);
    AC_PL              = strtol(argv[32], NULL, 10);
    Pref_AC            = strtol(argv[33], NULL, 10);

    ret = wlan_rf_trigger_frame_cfg(Enable_tx, Standalone_hetb, FRAME_CTRL_TYPE, FRAME_CTRL_SUBTYPE, FRAME_DURATION,
                                    TriggerType, UlLen, MoreTF, CSRequired, UlBw, LTFType, LTFMode, LTFSymbol, UlSTBC,
                                    LdpcESS, ApTxPwr, PreFecPadFct, PeDisambig, SpatialReuse, Doppler, HeSig2, AID12,
                                    RUAllocReg, RUAlloc, UlCodingType, UlMCS, UlDCM, SSAlloc, UlTargetRSSI, MPDU_MU_SF,
                                    TID_AL, AC_PL, Pref_AC);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("RF Trigger Frame configuration successful\r\n");
        LOG_PRINTF("Enable_tx                   : %d\r\n", Enable_tx);
        LOG_PRINTF("Standalone_hetb             : %d\r\n", Standalone_hetb);
        LOG_PRINTF("FRAME_CTRL_TYPE             : %d\r\n", FRAME_CTRL_TYPE);
        LOG_PRINTF("FRAME_CTRL_SUBTYPE          : %d\r\n", FRAME_CTRL_SUBTYPE);
        LOG_PRINTF("FRAME_DURATION              : %d\r\n", FRAME_DURATION);
        LOG_PRINTF("TriggerType                 : %lld\r\n", TriggerType);
        LOG_PRINTF("UlLen                       : %lld\r\n", UlLen);
        LOG_PRINTF("MoreTF                      : %lld\r\n", MoreTF);
        LOG_PRINTF("CSRequired                  : %lld\r\n", CSRequired);
        LOG_PRINTF("UlBw                        : %lld\r\n", UlBw);
        LOG_PRINTF("LTFType                     : %lld\r\n", LTFType);
        LOG_PRINTF("LTFMode                     : %lld\r\n", LTFMode);
        LOG_PRINTF("LTFSymbol                   : %lld\r\n", LTFSymbol);
        LOG_PRINTF("UlSTBC                      : %lld\r\n", UlSTBC);
        LOG_PRINTF("LdpcESS                     : %lld\r\n", LdpcESS);
        LOG_PRINTF("ApTxPwr                     : %lld\r\n", ApTxPwr);
        LOG_PRINTF("PreFecPadFct                : %lld\r\n", PreFecPadFct);
        LOG_PRINTF("PeDisambig                  : %lld\r\n", PeDisambig);
        LOG_PRINTF("SpatialReuse                : %lld\r\n", SpatialReuse);
        LOG_PRINTF("Doppler                     : %lld\r\n", Doppler);
        LOG_PRINTF("HeSig2                      : %lld\r\n", HeSig2);
        LOG_PRINTF("AID12                       : %d\r\n", AID12);
        LOG_PRINTF("RUAllocReg                  : %d\r\n", RUAllocReg);
        LOG_PRINTF("RUAlloc                     : %d\r\n", RUAlloc);
        LOG_PRINTF("UlCodingType                : %d\r\n", UlCodingType);
        LOG_PRINTF("UlMCS                       : %d\r\n", UlMCS);
        LOG_PRINTF("UlDCM                       : %d\r\n", UlDCM);
        LOG_PRINTF("SSAlloc                     : %d\r\n", SSAlloc);
        LOG_PRINTF("UlTargetRSSI                : %d\r\n", UlTargetRSSI);
        LOG_PRINTF("MPDU_MU_SF                  : %d\r\n", MPDU_MU_SF);
        LOG_PRINTF("TID_AL                      : %d\r\n", TID_AL);
        LOG_PRINTF("AC_PL                       : %d\r\n", AC_PL);
        LOG_PRINTF("Pref_AC                     : %d\r\n", Pref_AC);
    }
    else
    {
        LOG_PRINTF("RF Trigger Frame configuration failed\r\n");
        dump_wlan_set_rf_trigger_frame_cfg_usage();
    }
}

static void dump_wlan_set_rf_he_tb_tx_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-set-rf-he-tb-tx <enable> <qnum> <uint16_t aid> <axq_mu_timer> <tx_power>\r\n");
    LOG_PRINTF("Enable           (Enable/Disable trigger response mode)\r\n");
    LOG_PRINTF("qnum             (AXQ to be used for the trigger response frame)\r\n");
    LOG_PRINTF("aid              (AID of the peer to which response is to be generated)\r\n");
    LOG_PRINTF("axq_mu_timer     (MU timer for the AXQ on which response is sent)\r\n");
    LOG_PRINTF("tx_power         (TxPwr to be configured for the response)\r\n");
}

static void wlan_set_rf_he_tb_tx(int argc, char *argv[])
{
    int ret;

    uint16_t enable;
    uint16_t qnum;
    uint16_t aid;
    uint16_t axq_mu_timer;
    int16_t tx_power;

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 6)
    {
        dump_wlan_set_rf_he_tb_tx_usage();
        return;
    }

    enable       = strtol(argv[1], NULL, 10);
    qnum         = strtol(argv[2], NULL, 10);
    aid          = strtol(argv[3], NULL, 10);
    axq_mu_timer = strtol(argv[4], NULL, 10);
    tx_power     = strtol(argv[5], NULL, 10);

    ret = wlan_cfg_rf_he_tb_tx(enable, qnum, aid, axq_mu_timer, tx_power);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("HE TB Tx configuration successful\r\n");
        LOG_PRINTF("Enable           : %d\r\n", enable);
        LOG_PRINTF("qnum             : %d\r\n", qnum);
        LOG_PRINTF("aid              : %d\r\n", aid);
        LOG_PRINTF("axq_mu_timer     : %d\r\n", axq_mu_timer);
        LOG_PRINTF("tx_power         : %d\r\n", tx_power);
    }
    else
    {
        LOG_PRINTF("Wrong he tb tx configurations\r\n");
        dump_wlan_set_rf_he_tb_tx_usage();
    }
}

static void wlan_rf_radio_mode_set(int argc, char *argv[])
{
    int ret;
    uint8_t radio_mode;

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 2)
    {
        dump_wlan_set_radio_mode_usage();
        return;
    }

    radio_mode = atoi(argv[1]);
    ret        = wlan_set_rf_radio_mode(radio_mode);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("Set radio mode successful\r\n");
    }
    else
    {
        LOG_PRINTF("Set radio mode failed!\r\n");
        dump_wlan_set_radio_mode_usage();
    }
}

static void dump_wlan_set_otp_mac_addr_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-set-rf-otp-mac-addr <mac_addr> \r\n");
}

static void wlan_rf_otp_mac_addr_set(int argc, char *argv[])
{
    int ret;
    uint8_t mac_addr[MLAN_MAC_ADDR_LENGTH];

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 2)
    {
        dump_wlan_set_otp_mac_addr_usage();
        return;
    }

    ret = get_mac(argv[1], (char *)mac_addr, ':');
    if (ret != 0)
    {
        LOG_PRINTF("Error: invalid MAC argument\r\n");
        return;
    }

    ret = wlan_set_rf_otp_mac_addr(mac_addr);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("OTP MAC address configuration successful\r\n");
    }
    else
    {
        LOG_PRINTF("OTP MAC address configuration failed\r\n");
        dump_wlan_set_otp_mac_addr_usage();
    }
}

static void dump_wlan_get_otp_mac_addr_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-get-rf-otp-mac-addr \r\n");
}

static void wlan_rf_otp_mac_addr_get(int argc, char *argv[])
{
    int ret;
    uint8_t mac_addr[MLAN_MAC_ADDR_LENGTH];

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 1)
    {
        dump_wlan_get_otp_mac_addr_usage();
        return;
    }

    ret = wlan_get_rf_otp_mac_addr(mac_addr);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("OTP MAC address: %02X:%02X:%02X:%02X:%02X:%02X\r\n", mac_addr[0], mac_addr[1], mac_addr[2],
                     mac_addr[3], mac_addr[4], mac_addr[5]);
    }
    else
    {
        LOG_PRINTF("OTP MAC address read failed\r\n");
        dump_wlan_get_otp_mac_addr_usage();
    }
}

const uint8_t otp_cal_data[] = {
    0x01, 0x00, 0x0F, 0x00, 0x88, 0x00, 0x00, 0x20, 0x44, 0x0F, 0x00, 0x00, 0x00, 0x20, 0xFF, 0xFF, 0x40, 0x00,
    0x77, 0x00, 0x29, 0x12, 0x00, 0x00, 0x00, 0x10, 0x00, 0x04, 0x6A, 0xB1, 0x02, 0x00, 0x00, 0x3F, 0x01, 0x00,
    0x00, 0x0D, 0x00, 0x18, 0x97, 0x53, 0x00, 0x00, 0x00, 0x38, 0x39, 0x22, 0x3C, 0x55, 0xBC, 0x68, 0x6A, 0x37,
    0xBE, 0x82, 0x22, 0xB4, 0x41, 0x64, 0x8D, 0xCE, 0x00, 0x1C, 0x9F, 0x37, 0x00, 0x00, 0x00, 0x54, 0x02, 0x04,
    0x00, 0x01, 0x00, 0x00, 0x00, 0x08, 0x00, 0x2D, 0xC6, 0xC0, 0x43, 0x00, 0x00, 0x66, 0x00, 0x00, 0x00, 0x50,
    0x00, 0x1C, 0x49, 0x5F, 0x00, 0x00, 0x00, 0x70, 0x02, 0x05, 0x00, 0x01, 0x00, 0x00, 0x00, 0x08, 0x00, 0x2D,
    0xC6, 0xC0, 0x43, 0x00, 0x00, 0x77, 0x00, 0x00, 0x00, 0x50, 0x00, 0x18, 0xB2, 0x68, 0xFF, 0xFF, 0xFF, 0xFF,
    0xD3, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

static void dump_wlan_set_otp_cal_data_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-set-rf-otp-cal-data\r\n");
}

static void wlan_rf_otp_cal_data_set(int argc, char *argv[])
{
    int ret;

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    ret = wlan_set_rf_otp_cal_data(otp_cal_data, sizeof(otp_cal_data));
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("OTP cal data configuration successful\r\n");
    }
    else
    {
        LOG_PRINTF("OTP cal data configuration failed\r\n");
        dump_wlan_set_otp_cal_data_usage();
    }
}

static void dump_wlan_get_otp_cal_data_usage(void)
{
    LOG_PRINTF("Usage:\r\n");
    LOG_PRINTF("wlan-get-rf-otp-cal-data \r\n");
}

static void wlan_rf_otp_cal_data_get(int argc, char *argv[])
{
    int ret;
    // int i = 0;
    uint8_t *cal_data = NULL;

    if (!rf_test_mode)
    {
        dump_wlan_set_rf_test_mode();
        return;
    }

    if (argc != 1)
    {
        dump_wlan_get_otp_cal_data_usage();
        return;
    }
#if !CONFIG_MEM_POOLS
    cal_data = (uint8_t *)OSA_MemoryAllocate(CAL_DATA_LEN);
#else
    cal_data = (uint8_t *)OSA_MemoryPoolAllocate(buf_3072_MemoryPool);
#endif
    if (!cal_data)
    {
        LOG_PRINTF("Error: failed to alloc memory!\r\n");
        return;
    }

    ret = wlan_get_rf_otp_cal_data(cal_data);
    if (ret == WM_SUCCESS)
    {
        LOG_PRINTF("OTP cal data read successfully: 1\r\n");
#if 0
        while (i < CAL_DATA_LEN)
        {
            LOG_PRINTF("%02x ", cal_data[i++]);
            if (!(i % 16))
            {
                LOG_PRINTF("\r\n");
            }
        }
#endif
    }
    else
    {
        LOG_PRINTF("OTP cal data read failed: 0\r\n");
        dump_wlan_get_otp_cal_data_usage();
    }
#if !CONFIG_MEM_POOLS
    (void)OSA_MemoryFree(cal_data);
#else
    OSA_MemoryPoolFree(buf_3072_MemoryPool, cal_data);
#endif
}

static struct cli_command wlan_test_mode_commands[] = {
    {"wlan-version", NULL, test_wlan_version},
	{"wlan-mac", NULL, test_wlan_get_mac_address},
    {"wlan-set-rf-test-mode", NULL, wlan_rf_test_mode_set},
    {"wlan-unset-rf-test-mode", NULL, wlan_rf_test_mode_unset},
    {"wlan-set-rf-tx-antenna", "<antenna>", wlan_rf_tx_antenna_set},
    {"wlan-get-rf-tx-antenna", NULL, wlan_rf_tx_antenna_get},
    {"wlan-set-rf-rx-antenna", "<antenna>", wlan_rf_rx_antenna_set},
    {"wlan-get-rf-rx-antenna", NULL, wlan_rf_rx_antenna_get},
    {"wlan-set-rf-band", "<band>", wlan_rf_band_set},
    {"wlan-get-rf-band", NULL, wlan_rf_band_get},
    {"wlan-set-rf-bandwidth", "<bandwidth>", wlan_rf_bandwidth_set},
    {"wlan-get-rf-bandwidth", NULL, wlan_rf_bandwidth_get},
    {"wlan-set-rf-channel", "<channel>", wlan_rf_channel_set},
    {"wlan-get-rf-channel", NULL, wlan_rf_channel_get},
    {"wlan-set-rf-radio-mode", "<radio_mode>", wlan_rf_radio_mode_set},
    {"wlan-get-rf-radio-mode", NULL, wlan_rf_radio_mode_get},
    {"wlan-set-rf-tx-power", "<tx_power> <modulation> <path_id>", wlan_rf_tx_power_set},
    {"wlan-set-rf-tx-cont-mode", "<enable_tx> <cw_mode> <payload_pattern> <cs_mode> <act_sub_ch> <tx_rate>",
     wlan_rf_tx_cont_mode_set},
    {"wlan-set-rf-tx-frame",
     "<start> <data_rate> <frame_pattern> <frame_len> <adjust_burst_sifs> <burst_sifs_in_us> <short_preamble> "
     "<act_sub_ch> <short_gi> <adv_coding> <tx_bf> <gf_mode> <stbc> <bssid>",
     wlan_rf_tx_frame_set},
    {"wlan-set-rf-trigger-frame-cfg",
     "<Enable_tx> <Standalone_hetb> <FRAME_CTRL_TYPE> <FRAME_CTRL_SUBTYPE> <FRAME_DURATION>"
     "<TriggerType> <UlLen> <MoreTF> <CSRequired> <UlBw> <LTFType> <LTFMode>"
     "<LTFSymbol> <UlSTBC> <LdpcESS> <ApTxPwr> <PreFecPadFct> <PeDisambig> <SpatialReuse>"
     "<Doppler> <HeSig2> <AID12> <RUAllocReg> <RUAlloc> <UlCodingType> <UlMCS> <UlDCM>"
     "<SSAlloc> <UlTargetRSSI> <MPDU_MU_SF> <TID_AL> <AC_PL> <Pref_AC> ",
     wlan_set_rf_trigger_frame_cfg},
    {"wlan-set-rf-he-tb-tx", "<enable> <qnum> <aid> <axq_mu_timer> <tx_power>", wlan_set_rf_he_tb_tx},
    {"wlan-get-and-reset-rf-per", NULL, wlan_rf_per_get},
    {"wlan-set-rf-otp-mac-addr", "<mac_addr>", wlan_rf_otp_mac_addr_set},
    {"wlan-get-rf-otp-mac-addr", NULL, wlan_rf_otp_mac_addr_get},
    {"wlan-set-rf-otp-cal-data", NULL, wlan_rf_otp_cal_data_set},
    {"wlan-get-rf-otp-cal-data", NULL, wlan_rf_otp_cal_data_get},
	{"per_calculate_int", "<seconds>", set_rf_per_interval},

};

int wlan_test_mode_cli_init(void)
{
    if (cli_register_commands(wlan_test_mode_commands, sizeof(wlan_test_mode_commands) / sizeof(struct cli_command)) != 0U)
    {
        return -WM_FAIL;
    }

    return WM_SUCCESS;
}

int wlan_test_mode_cli_deinit(void)
{
    if (cli_unregister_commands(wlan_test_mode_commands,
                                sizeof(wlan_test_mode_commands) / sizeof(struct cli_command)) != 0U)
    {
        return -WM_FAIL;
    }

    return WM_SUCCESS;
}


///----************************************----///

static void print_hci_response(const uint8_t *data, size_t len) {
    LOG_PRINTF("@bt>  HCI Command Response : ");
    while (len--) {
        LOG_PRINTF("%02X ", *data++);
    }
    LOG_PRINTF("\r\n");
}

// Set TX Power
void rf_set_tx_power(uint8_t tx_power, uint8_t feloss) {
    struct net_buf *buf = NULL, *rsp = NULL;
    struct bt_hci_le_config *cp;

    LOG_PRINTF("@bt> le_test.set_tx_power %u %u\r\n", tx_power,feloss);
    buf = bt_hci_cmd_create(BT_HCI_OP_LE_SET_TX_POWER, sizeof(*cp));
    if (buf) {
        cp = net_buf_add(buf, sizeof(*cp));
        cp->tx_power = tx_power;
        cp->feloss = (feloss >= 1) ? 1 : feloss;
        LOG_PRINTF("tx_power= %u\r\n", cp->tx_power);
           LOG_PRINTF("feloss= %u\r\n", cp->feloss);

        if (bt_hci_cmd_send_sync(BT_HCI_OP_LE_SET_TX_POWER, buf, &rsp) == 0) {
            if (rsp) {
                print_hci_response(rsp->data, rsp->len);
                net_buf_unref(rsp);
            }
        }
        else {
        	LOG_PRINTF("Failed to send HCI command.\r\n");
        PRINTF("Failed to send HCI command.\r\n");
        }

//        bt_hci_cmd_send_sync(BT_HCI_OP_LE_SET_TX_POWER, buf, &rsp);
//        net_buf_unref(rsp);
    }
}

// Start TX Test
void rf_tx_test(uint8_t channel, uint8_t data_len, uint8_t pkt_payload, uint8_t phy) {
    struct net_buf *buf = NULL, *rsp = NULL;
    struct bt_hci_cp_le_enh_tx_test *cp;

    LOG_PRINTF("@bt> le_test.tx_test %u %u %u %u\r\n", channel, data_len, pkt_payload, phy);

    buf = bt_hci_cmd_create(BT_HCI_OP_LE_ENH_TX_TEST, sizeof(*cp));
    if (buf) {
        cp = net_buf_add(buf, sizeof(*cp));
        cp->tx_ch = channel;
        cp->test_data_len = data_len;
        cp->pkt_payload = pkt_payload;
        cp->phy = phy;
        LOG_PRINTF("tx_channel= %u\r\n", cp->tx_ch);
		LOG_PRINTF("test_data_len= %u\r\n", cp->test_data_len);
		LOG_PRINTF("pkt_payload= %u\r\n", cp->pkt_payload);
		LOG_PRINTF("phy= %u\r\n", cp->phy);
        if (bt_hci_cmd_send_sync(BT_HCI_OP_LE_ENH_TX_TEST, buf, &rsp) == 0) {
                    if (rsp) {
                        print_hci_response(rsp->data, rsp->len);
                        net_buf_unref(rsp);
                    }
                }
                else {
                	LOG_PRINTF("Failed to send HCI command.\r\n");
                PRINTF("Failed to send HCI command.\r\n");
                }

    }
}

// Start RX Test
void rf_rx_test(uint8_t channel, uint8_t phy, uint8_t modulation_index) {
    struct net_buf *buf = NULL, *rsp = NULL;
    struct bt_hci_cp_le_enh_rx_test *cp;
    LOG_PRINTF("@bt> le_test.rx_test %u %u %u\r\n", channel, phy, modulation_index);
    buf = bt_hci_cmd_create(BT_HCI_OP_LE_ENH_RX_TEST, sizeof(*cp));
    if (buf) {
        cp = net_buf_add(buf, sizeof(*cp));
        cp->rx_ch = channel;
        cp->phy = phy;
        cp->mod_index = modulation_index;

        LOG_PRINTF("rx_channel= %u\r\n", cp->rx_ch);
        LOG_PRINTF("phy= %u\r\n", cp->phy);
        LOG_PRINTF("modulation_index= %u\r\n", cp->mod_index);

        if (bt_hci_cmd_send_sync(BT_HCI_OP_LE_ENH_RX_TEST, buf, &rsp) == 0) {
                           if (rsp) {
                               print_hci_response(rsp->data, rsp->len);
                               net_buf_unref(rsp);
                           }
                       }
                       else {
                       LOG_PRINTF ("Failed to send HCI command.\r\n");
                       PRINTF("Failed to send HCI command.\r\n");
                       }

           }
}

void le_end_test(void)
{
    int err;
    struct net_buf *rsp;
    struct bt_hci_rp_le_test_end *rp;

    err = bt_hci_cmd_send_sync(BT_HCI_OP_LE_TEST_END, NULL, &rsp);
    if (err)
    {
        PRINTF("LE test end command failed (err %d)\r\n", err);
        return;
    }

    rp = (void *)rsp->data;
    uint16_t rx_pkt_count = rp->rx_pkt_count;

    PRINTF("LE test completed.\r\n");
    PRINTF("Number of packets received: %d\r\n", rx_pkt_count);

    // Format and log to flash
    char log_entry[LE_LOG_ENTRY_SIZE];
    snprintf(log_entry, sizeof(log_entry), "LE RX Packets: %u\n", rx_pkt_count);
    append_le_log_entry(log_entry);

    net_buf_unref(rsp);
}


void configure_rf_defaults() {

    char arg0[] = "cmd";
    char arg1[32], arg2[32], arg3[32];

    if (wlan_unset_rf_test_mode_flag) {
        char *argv[] = {arg0};
        wlan_rf_test_mode_unset(1, argv);
        OSA_TimeDelay(200);
    }

    if (wlan_set_rf_test_mode_flag) {
        char *argv[] = {arg0};
        wlan_rf_test_mode_set(1, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_set_rf_band_flag) {
        snprintf(arg1, sizeof(arg1), "%d", g_rf_config.band);
        char *argv[] = {arg0, arg1};
        wlan_rf_band_set(2, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_get_rf_band_flag) {
        char *argv[] = {arg0};
        wlan_rf_band_get(1, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_set_rf_channel_flag) {
        snprintf(arg1, sizeof(arg1), "%d", g_rf_config.channel);
        char *argv[] = {arg0, arg1};
        wlan_rf_channel_set(2, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_get_rf_channel_flag) {
        char *argv[] = {arg0};
        wlan_rf_channel_get(1, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_set_rf_bandwidth_flag) {
        snprintf(arg1, sizeof(arg1), "%d", g_rf_config.bandwidth);
        char *argv[] = {arg0, arg1};
        wlan_rf_bandwidth_set(2, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_get_rf_bandwidth_flag) {
        char *argv[] = {arg0};
        wlan_rf_bandwidth_get(1, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_set_rf_radio_mode_flag) {
        snprintf(arg1, sizeof(arg1), "%d", g_rf_config.radio_mode);
        char *argv[] = {arg0, arg1};
        wlan_rf_radio_mode_set(2, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_get_rf_radio_mode_flag) {
        char *argv[] = {arg0};
        wlan_rf_radio_mode_get(1, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_set_rf_tx_antenna_flag) {
        snprintf(arg1, sizeof(arg1), "%d", g_rf_config.tx_antenna);
        char *argv[] = {arg0, arg1};
        wlan_rf_tx_antenna_set(2, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_get_rf_tx_antenna_flag) {
        char *argv[] = {arg0};
        wlan_rf_tx_antenna_get(1, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_set_rf_rx_antenna_flag) {
        snprintf(arg1, sizeof(arg1), "%d", g_rf_config.rx_antenna);
        char *argv[] = {arg0, arg1};
        wlan_rf_rx_antenna_set(2, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_get_rf_rx_antenna_flag) {
        char *argv[] = {arg0};
        wlan_rf_rx_antenna_get(1, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_set_rf_tx_power_flag) {
        snprintf(arg1, sizeof(arg1), "%d", g_rf_config.tx_power);
        snprintf(arg2, sizeof(arg2), "%d", g_rf_config.modulation);
        snprintf(arg3, sizeof(arg3), "%d", g_rf_config.path_id);
        char *argv[] = {arg0, arg1, arg2, arg3};
        wlan_rf_tx_power_set(4, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_set_rf_tx_cont_mode_flag) {
        char payload_str[16], cs_str[8], subch_str[8], rate_str[8];
        snprintf(arg1, sizeof(arg1), "%d", g_rf_config.enable_tx);
        snprintf(arg2, sizeof(arg2), "%d", g_rf_config.cw_mode);
        snprintf(payload_str, sizeof(payload_str), "%x", g_rf_config.payload_pattern);
        snprintf(cs_str, sizeof(cs_str), "%d", g_rf_config.cs_mode);
        snprintf(subch_str, sizeof(subch_str), "%d", g_rf_config.act_sub_ch);
        snprintf(rate_str, sizeof(rate_str), "%d", g_rf_config.tx_rate);
        char *argv[] = {arg0, arg1, arg2, payload_str, cs_str, subch_str, rate_str};
        wlan_rf_tx_cont_mode_set(7, argv);
        OSA_TimeDelay(100);
    }


    if (wlan_set_rf_tx_frame_flag) {
     char arg1[16], arg2[16], arg3[16], arg4[16], arg5[16], arg6[16], arg7[16], arg8[16], arg9[16], arg10[16], arg11[16], arg12[16], arg13[16];
     snprintf(arg1, sizeof(arg1), "%d", g_rf_config.txf_enable);
     snprintf(arg2, sizeof(arg2), "%x", g_rf_config.txf_data_rate);
     snprintf(arg3, sizeof(arg3), "%x", g_rf_config.txf_frame_pattern);
     snprintf(arg4, sizeof(arg4), "%x", g_rf_config.txf_frame_len);
     snprintf(arg5, sizeof(arg5), "%d", g_rf_config.txf_adjust_burst_sifs);
     snprintf(arg6, sizeof(arg6), "%d", g_rf_config.txf_burst_sifs_us);
     snprintf(arg7, sizeof(arg7), "%d", g_rf_config.txf_short_preamble);
     snprintf(arg8, sizeof(arg8), "%d", g_rf_config.txf_act_sub_ch);
     snprintf(arg9, sizeof(arg9), "%d", g_rf_config.txf_short_gi);
     snprintf(arg10, sizeof(arg10), "%d", g_rf_config.txf_adv_coding);
     snprintf(arg11, sizeof(arg11), "%d", g_rf_config.txf_tx_bf);
     snprintf(arg12, sizeof(arg12), "%d", g_rf_config.txf_gf_mode);
     snprintf(arg13, sizeof(arg13), "%d", g_rf_config.txf_stbc);
     char *argv[] = {arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, arg8, arg9, arg10, arg11, arg12, arg13, g_rf_config.txf_bssid};
     wlan_rf_tx_frame_set(15, argv);
     OSA_TimeDelay(100);
    }


    if (wlan_set_rf_trigger_frame_cfg_flag) {
     char *argv[35];
     argv[0] = arg0;
     for (int i = 0; i < 34; i++) {
     argv[i + 1] = pvPortMalloc(16);
     snprintf(argv[i + 1], 16, "%lu", g_rf_config.trigger_cfg_args[i]);
     }
     wlan_set_rf_trigger_frame_cfg(35, argv);
     for (int i = 1; i < 35; i++) {
     vPortFree(argv[i]);
     }
     OSA_TimeDelay(100);
    }

    if (wlan_set_rf_he_tb_tx_flag) {
     char arg1[8], arg2[8], arg3[8], arg4[8], arg5[8];
     snprintf(arg1, sizeof(arg1), "%d", g_rf_config.he_tb_enable);
     snprintf(arg2, sizeof(arg2), "%d", g_rf_config.he_tb_qnum);
     snprintf(arg3, sizeof(arg3), "%d", g_rf_config.he_tb_aid);
     snprintf(arg4, sizeof(arg4), "%d", g_rf_config.he_tb_mu_timer);
     snprintf(arg5, sizeof(arg5), "%d", g_rf_config.he_tb_tx_power);
     char *argv[] = {arg0, arg1, arg2, arg3, arg4, arg5};
     wlan_set_rf_he_tb_tx(6, argv);
     OSA_TimeDelay(100);
    }


    if (wlan_get_and_reset_rf_per_flag) {
        char *argv[] = {arg0};
        wlan_rf_per_get(1, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_set_rf_otp_mac_addr_flag) {
        char *argv[] = {arg0, g_rf_config.bssid};
        wlan_rf_otp_mac_addr_set(2, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_get_rf_otp_mac_addr_flag) {
        char *argv[] = {arg0};
        wlan_rf_otp_mac_addr_get(1, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_set_rf_otp_cal_data_flag) {
        char *argv[] = {arg0};
        wlan_rf_otp_cal_data_set(1, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_get_rf_otp_cal_data_flag) {
        char *argv[] = {arg0};
        wlan_rf_otp_cal_data_get(1, argv);
        OSA_TimeDelay(100);
    }

    if (wlan_version_flag) {
		char *argv[] = {arg0};
		test_wlan_version(1, argv);
		OSA_TimeDelay(100);

    }

    if (wlan_mac_flag) {
		char *argv[] = {arg0};
		test_wlan_get_mac_address(1, argv);
		OSA_TimeDelay(100);
     }

    if (bt_tx_power_flag) {
  	  int err = bt_enable(NULL);
  	   if (err)
  	   {
  		   LOG_PRINTF("Bluetooth init failed (err %d)\n", err);
  	   }
      vTaskDelay(1000 / portTICK_PERIOD_MS);

      rf_set_tx_power(g_rf_config.bt_tx_power, g_rf_config.bt_fe_loss);


        OSA_TimeDelay(100);
    }

    if (bt_tx_test_flag) {
    	 vTaskDelay(1000 / portTICK_PERIOD_MS);
        rf_tx_test(g_rf_config.bt_channel, g_rf_config.bt_data_len, g_rf_config.bt_pkt_payload, g_rf_config.bt_phy);  // PRBS9, 1M PHY

        OSA_TimeDelay(100);

    }

    if (bt_rx_test_flag) {

        rf_rx_test(g_rf_config.bt_channel, g_rf_config.bt_phy, g_rf_config.bt_modulation_index);  // 1M PHY, standard modulation

        OSA_TimeDelay(100);

    }

    PRINTF("done\n");
    // Print the entire log buffer at once
    (void)PRINTF("%s", log_buffer);
    // Save log buffer to flash before entering the loop
//    mflash_save_log_buffer("log", log_buffer, strlen(log_buffer) + 1);
    status_t save_status = mflash_save_log_buffer("log", log_buffer, strlen(log_buffer) + 1);
    if (save_status != kStatus_Success) {
        PRINTF("Failed to save log buffer to flash.\r\n");
    }



	while(1)
	{
		vTaskDelay(rf_per_interval_ms / portTICK_PERIOD_MS);

 		  PRINTF("%d ms while loop\n",rf_per_interval_ms);
 		  if (wlan_get_and_reset_rf_per_flag)
 		  {
 		        char *argv[] = {arg0};
 		        wlan_rf_per_get(1, argv);
 		  }
 		 if(bt_end_test_flag)
 		 {
 			le_end_test();
 		 }
	}
}

/////////////////////////////////////////////////


#endif
