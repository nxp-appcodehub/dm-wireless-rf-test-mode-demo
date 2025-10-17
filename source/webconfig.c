/*
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2016-2023, 2025 NXP
 *
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*******************************************************************************
 * Includes
 ******************************************************************************/
#include "lwip/tcpip.h"
#include "board.h"
#include "app.h"
#include "wpl.h"
#include "timers.h"
#include "httpsrv.h"
#include "http_server.h"

#include "fsl_debug_console.h"
#include "webconfig.h"
#include "cred_flash_storage.h"
#include "mflash_file.h"

#include <stdio.h>

#include "FreeRTOS.h"

/*******************************************************************************
 * Prototypes
 ******************************************************************************/

static int CGI_HandleRFTMStart(HTTPSRV_CGI_REQ_STRUCT *param);
static int CGI_HandleRFTMSend(HTTPSRV_CGI_REQ_STRUCT *param);
static int CGI_HandleRFTMReceive(HTTPSRV_CGI_REQ_STRUCT *param);

static uint32_t SetBoardToClient();
static uint32_t SetBoardToAP();
static uint32_t CleanUpAP();
static uint32_t CleanUpClient();

extern void configure_rf_defaults();
RFConfig g_rf_config;

// Flags for each command
int wlan_version_flag = 0;
int wlan_mac_flag = 0;
int wlan_set_rf_test_mode_flag = 0;
int wlan_unset_rf_test_mode_flag = 0;
int wlan_set_rf_tx_antenna_flag = 0;
int wlan_get_rf_tx_antenna_flag = 0;
int wlan_set_rf_rx_antenna_flag = 0;
int wlan_get_rf_rx_antenna_flag = 0;
int wlan_set_rf_band_flag = 0;
int wlan_get_rf_band_flag = 0;
int wlan_set_rf_bandwidth_flag = 0;
int wlan_get_rf_bandwidth_flag = 0;
int wlan_set_rf_channel_flag = 0;
int wlan_get_rf_channel_flag = 0;
int wlan_set_rf_radio_mode_flag = 0;
int wlan_get_rf_radio_mode_flag = 0;
int wlan_set_rf_tx_power_flag = 0;
int wlan_set_rf_tx_cont_mode_flag = 0;
int wlan_set_rf_tx_frame_flag = 0;
int wlan_set_rf_trigger_frame_cfg_flag = 0;
int wlan_set_rf_he_tb_tx_flag = 0;
int wlan_get_and_reset_rf_per_flag = 0;
int wlan_set_rf_otp_mac_addr_flag = 0;
int wlan_get_rf_otp_mac_addr_flag = 0;
int wlan_set_rf_otp_cal_data_flag = 0;
int wlan_get_rf_otp_cal_data_flag = 0;
int bt_tx_power_flag = 0;
int bt_tx_test_flag = 0;
int bt_rx_test_flag = 0;
int Start_RFTM_mode = 0;
int bt_end_test_flag = 0;

int rf_per_interval_flag = 0; // 0 = disabled, 1 = enabled
int rf_per_interval_ms = 600*1000; // default 10 seconds

TimerHandle_t reboot_timer = NULL;
int pwr_reboot_flag = 0;

uint32_t g_rx_tot_pkt_count = 0;
uint32_t g_rx_mcast_bcast_count = 0;
uint32_t g_rx_pkt_fcs_error = 0;

/*******************************************************************************
 * Definitions
 ******************************************************************************/
typedef enum board_wifi_states
{
    WIFI_STATE_CLIENT,
    WIFI_STATE_CONNECTING,
    WIFI_STATE_CLIENT_SCAN,
    WIFI_STATE_AP,
    WIFI_STATE_AP_SCAN,
	WIFI_STATE_IDLE,
	WIFI_STATE_RFTM
} board_wifi_states;

struct board_state_variables
{
    board_wifi_states wifiState;
    char ssid[WPL_WIFI_SSID_LENGTH];
    char password[WPL_WIFI_PASSWORD_LENGTH];
    char security[WIFI_SECURITY_LENGTH];
    bool connected;
    TaskHandle_t mainTask;
};

const HTTPSRV_CGI_LINK_STRUCT cgi_lnk_tbl[] = {
	{"rftm_start", CGI_HandleRFTMStart},
	{"rftm_send", CGI_HandleRFTMSend},
	{"rftm_receive", CGI_HandleRFTMReceive},
    {0, 0} // DO NOT REMOVE - last item - end of table
};

void reboot_timer_callback(TimerHandle_t xTimer) {
    PRINTF("Reboot timer expired. Rebooting now...\n");
    NVIC_SystemReset();  // CMSIS function to reset the board
}

/*******************************************************************************
 * Variables
 ******************************************************************************/
struct board_state_variables g_BoardState;

/*******************************************************************************
 * Code
 ******************************************************************************/
/*CGI*/


/* The status  status.cgi request returns status */
static int CGI_HandleStatus(HTTPSRV_CGI_REQ_STRUCT *param)
{
    HTTPSRV_CGI_RES_STRUCT response = {0};

    response.ses_handle  = param->ses_handle;
    response.status_code = HTTPSRV_CODE_OK;

    /* Buffer for hodling response JSON data */
    char buffer[256] = {0};
    char ip[16];
    char status_str[32] = {'\0'};

    // Get the Board IP address
    switch (g_BoardState.wifiState)
    {
        case WIFI_STATE_CONNECTING:
            strcpy(status_str, "connecting");
            WPL_GetIP(ip, 0);
            break;
        case WIFI_STATE_CLIENT_SCAN:
            strcpy(status_str, "scan_");
        case WIFI_STATE_CLIENT:
            strcat(status_str, "client");
            WPL_GetIP(ip, 1);
            break;
        case WIFI_STATE_AP_SCAN:
            strcpy(status_str, "scan_");
        case WIFI_STATE_AP:
        default:
            strcat(status_str, "ap");
            WPL_GetIP(ip, 0);
    }

    // Build the response JSON
    snprintf(buffer, sizeof(buffer), "{\"info\":{\"name\":\"%s\",\"ip\":\"%s\",\"ap\":\"%s\",\"status\":\"%s\"}}",
             BOARD_NAME, ip, g_BoardState.ssid, status_str);

    // Send the response back to browser
    response.content_type   = HTTPSRV_CONTENT_TYPE_PLAIN;
    response.data           = buffer;
    response.data_length    = strlen(buffer);
    response.content_length = response.data_length;
    HTTPSRV_cgi_write(&response);

    return (response.content_length);
}

static int CGI_HandleRFTMStart(HTTPSRV_CGI_REQ_STRUCT *param)
{
 HTTPSRV_CGI_RES_STRUCT response = {0};
 response.ses_handle = param->ses_handle;
 response.status_code = HTTPSRV_CODE_OK;
 response.content_type = HTTPSRV_CONTENT_TYPE_PLAIN;

 // Updated response message
 static char message[] = "{\"status\":\"Device is turning off AP and starting RFTM mode\"}";
 response.data = message;
 response.data_length = strlen(message);
 response.content_length = response.data_length;

 HTTPSRV_cgi_write(&response);

 PRINTF("[RFTM] Start triggered\n");
 vTaskDelay(10000 / portTICK_PERIOD_MS);

 g_BoardState.wifiState = WIFI_STATE_RFTM;
 g_BoardState.connected = false;

 TaskHandle_t xHandle1 = xTaskGetCurrentTaskHandle();
 if (xHandle1 != g_BoardState.mainTask)
 {
 vTaskResume(g_BoardState.mainTask);
 }
 else
 {
 vTaskResume(NULL);
 }

 return response.data_length;
}

static int CGI_HandleRFTMSend(HTTPSRV_CGI_REQ_STRUCT *param)
{
    char buffer[512] = {0};
    char command_line[256] = {0};
    HTTPSRV_CGI_RES_STRUCT response = {0};
    response.ses_handle = param->ses_handle;
    response.status_code = HTTPSRV_CODE_OK;
    response.content_type = HTTPSRV_CONTENT_TYPE_PLAIN;
    uint32_t length = MIN(param->content_length, sizeof(buffer) - 1);
    HTTPSRV_cgi_read(param->ses_handle, buffer, length);
    buffer[length] = '\0';
    if (!cgi_get_varval(buffer, "command", command_line, sizeof(command_line))) {
        response.data = "{\"status\":\"Missing command\"}";
        response.data_length = strlen(response.data);
        goto send_response;
    }
    cgi_urldecode(command_line);
    format_post_data(command_line);
    char *tokens[20];
    int token_count = 0;
    char *token = strtok(command_line, " ");
    while (token && token_count < 20) {
        tokens[token_count++] = token;
        token = strtok(NULL, " ");
    }
    if (token_count == 0) {
        response.data = "{\"status\":\"Empty command\"}";
        response.data_length = strlen(response.data);
        goto send_response;
    }

    // Match commands and set flags
    if (strcmp(tokens[0], "wlan-version") == 0) {
        wlan_version_flag = 1;
        response.data = "status:wlan-version command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-mac") == 0) {
        wlan_mac_flag = 1;
        response.data = "status:wlan-mac command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-set-rf-test-mode") == 0) {
        wlan_set_rf_test_mode_flag = 1;
        response.data = "status:wlan-set-rf-test-mode command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-unset-rf-test-mode") == 0) {
        wlan_unset_rf_test_mode_flag = 1;
        response.data = "status:wlan-unset-rf-test-mode command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-set-rf-tx-antenna") == 0 && token_count == 2) {
        g_rf_config.tx_antenna = atoi(tokens[1]);
        wlan_set_rf_tx_antenna_flag = 1;
        response.data = "status:wlan-set-rf-tx-antenna command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-get-rf-tx-antenna") == 0) {
        wlan_get_rf_tx_antenna_flag = 1;
        response.data = "status:wlan-get-rf-tx-antenna command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-set-rf-rx-antenna") == 0 && token_count == 2) {
        g_rf_config.rx_antenna = atoi(tokens[1]);
        wlan_set_rf_rx_antenna_flag = 1;
        response.data = "status:wlan-set-rf-rx-antenna command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-get-rf-rx-antenna") == 0) {
        wlan_get_rf_rx_antenna_flag = 1;
        response.data = "status:wlan-get-rf-rx-antenna command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-set-rf-band") == 0 && token_count == 2) {
        g_rf_config.band = atoi(tokens[1]);
        wlan_set_rf_band_flag = 1;
        response.data = "status:wlan-set-rf-band command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-get-rf-band") == 0) {
        wlan_get_rf_band_flag = 1;
        response.data = "status:wlan-get-rf-band command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-set-rf-bandwidth") == 0 && token_count == 2) {
        g_rf_config.bandwidth = atoi(tokens[1]);
        wlan_set_rf_bandwidth_flag = 1;
        response.data = "status:wlan-set-rf-bandwidth command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-get-rf-bandwidth") == 0) {
        wlan_get_rf_bandwidth_flag = 1;
        response.data = "status:wlan-get-rf-bandwidth command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-set-rf-channel") == 0 && token_count == 2) {
        g_rf_config.channel = atoi(tokens[1]);
        wlan_set_rf_channel_flag = 1;
        response.data = "status:wlan-set-rf-channel command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-get-rf-channel") == 0) {
        wlan_get_rf_channel_flag = 1;
        response.data = "status:wlan-get-rf-channel command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-set-rf-radio-mode") == 0 && token_count == 2) {
        g_rf_config.radio_mode = atoi(tokens[1]);
        wlan_set_rf_radio_mode_flag = 1;
        response.data = "status:wlan-set-rf-radio-mode command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-get-rf-radio-mode") == 0) {
        wlan_get_rf_radio_mode_flag = 1;
        response.data = "status:wlan-get-rf-radio-mode command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-set-rf-tx-power") == 0 && token_count == 4) {
        g_rf_config.tx_power = atoi(tokens[1]);
        g_rf_config.modulation = atoi(tokens[2]);
        g_rf_config.path_id = atoi(tokens[3]);
        wlan_set_rf_tx_power_flag = 1;
        response.data = "status:wlan-set-rf-tx-power command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-set-rf-tx-cont-mode") == 0 && token_count == 7) {
        g_rf_config.enable_tx = atoi(tokens[1]);
        g_rf_config.cw_mode = atoi(tokens[2]);
        g_rf_config.payload_pattern = strtoul(tokens[3], NULL, 0);
        g_rf_config.cs_mode = atoi(tokens[4]);
        g_rf_config.act_sub_ch = atoi(tokens[5]);
        g_rf_config.tx_rate = atoi(tokens[6]);
        wlan_set_rf_tx_cont_mode_flag = 1;
        response.data = "status:wlan-set-rf-tx-cont-mode command accepted";
        goto send_response;

    } else if (strcmp(tokens[0], "wlan-set-rf-tx-frame") == 0 && token_count == 15) {
     g_rf_config.txf_enable = atoi(tokens[1]);
     g_rf_config.txf_data_rate = strtol(tokens[2], NULL, 16);
     g_rf_config.txf_frame_pattern = strtoul(tokens[3], NULL, 16);
     g_rf_config.txf_frame_len = strtol(tokens[4], NULL, 16);
     g_rf_config.txf_adjust_burst_sifs = atoi(tokens[5]);
     g_rf_config.txf_burst_sifs_us = atoi(tokens[6]);
     g_rf_config.txf_short_preamble = atoi(tokens[7]);
     g_rf_config.txf_act_sub_ch = atoi(tokens[8]);
     g_rf_config.txf_short_gi = atoi(tokens[9]);
     g_rf_config.txf_adv_coding = atoi(tokens[10]);
     g_rf_config.txf_tx_bf = atoi(tokens[11]);
     g_rf_config.txf_gf_mode = atoi(tokens[12]);
     g_rf_config.txf_stbc = atoi(tokens[13]);
     strncpy(g_rf_config.txf_bssid, tokens[14], sizeof(g_rf_config.txf_bssid) - 1);
     wlan_set_rf_tx_frame_flag = 1;
     response.data = "status:wlan-set-rf-tx-frame command accepted";
     goto send_response;


    } else if (strcmp(tokens[0], "wlan-set-rf-trigger-frame-cfg") == 0 ) {
     response.data = "status:wlan-set-rf-trigger-frame-cfg command not supported";
     goto send_response;


    } else if (strcmp(tokens[0], "wlan-set-rf-he-tb-tx") == 0 && token_count == 6) {
     g_rf_config.he_tb_enable = atoi(tokens[1]);
     g_rf_config.he_tb_qnum = atoi(tokens[2]);
     g_rf_config.he_tb_aid = atoi(tokens[3]);
     g_rf_config.he_tb_mu_timer = atoi(tokens[4]);
     g_rf_config.he_tb_tx_power = atoi(tokens[5]);
     wlan_set_rf_he_tb_tx_flag = 1;
     response.data = "status:wlan-set-rf-he-tb-tx command accepted";
     goto send_response;

    } else if (strcmp(tokens[0], "wlan-get-and-reset-rf-per") == 0) {
        wlan_get_and_reset_rf_per_flag = 1;
        response.data = "status:wlan-get-and-reset-rf-per command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-set-rf-otp-mac-addr") == 0 && token_count == 2) {
        strncpy(g_rf_config.bssid, tokens[1], sizeof(g_rf_config.bssid) - 1);
        wlan_set_rf_otp_mac_addr_flag = 1;
        response.data = "status:wlan-set-rf-otp-mac-addr command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-get-rf-otp-mac-addr") == 0) {
        wlan_get_rf_otp_mac_addr_flag = 1;
        response.data = "status:wlan-get-rf-otp-mac-addr command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-set-rf-otp-cal-data") == 0) {
        wlan_set_rf_otp_cal_data_flag = 1;
        response.data = "status:wlan-set-rf-otp-cal-data command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "wlan-get-rf-otp-cal-data") == 0) {
        wlan_get_rf_otp_cal_data_flag = 1;
        response.data = "status:wlan-get-rf-otp-cal-data command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "le_test.set_tx_power") == 0 && token_count == 3) {
        g_rf_config.bt_tx_power = atoi(tokens[1]);
        g_rf_config.bt_fe_loss = atoi(tokens[2]);
        bt_tx_power_flag = 1;
        response.data = "status:le_test.set_tx_power command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "le_test.tx_test") == 0 && token_count == 5) {
        g_rf_config.bt_channel = atoi(tokens[1]);
        g_rf_config.bt_data_len = atoi(tokens[2]);
        g_rf_config.bt_pkt_payload = atoi(tokens[3]);
        g_rf_config.bt_phy = atoi(tokens[4]);
        bt_tx_test_flag = 1;
        response.data = "status:le_test.tx_test command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "le_test.rx_test") == 0 && token_count == 4) {
        g_rf_config.bt_channel = atoi(tokens[1]);
        g_rf_config.bt_phy = atoi(tokens[2]);
        g_rf_config.bt_modulation_index = atoi(tokens[3]);
        bt_rx_test_flag = 1;
        response.data = "status:le_test.rx_test command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "le_test.end_test") == 0) {
    	bt_end_test_flag = 1;
        response.data = "status:le_test.end_test command accepted";
        goto send_response;
    } else if (strcmp(tokens[0], "per_calculate_int") == 0 && token_count == 2) {
        int seconds = atoi(tokens[1]);
        if (seconds > 0) {
            rf_per_interval_ms = seconds * 1000;
            response.data = "status:per_calculate_int command accepted";
            goto send_response;
        }
    }
    else if (strcmp(tokens[0], "pwr_reboot_minutes") == 0 && token_count == 2) {
        int minutes = atoi(tokens[1]);
        if (minutes > 0) {
            if (reboot_timer != NULL) {
                xTimerStop(reboot_timer, 0);
                xTimerDelete(reboot_timer, 0);
            }
            reboot_timer = xTimerCreate("RebootTimer", pdMS_TO_TICKS(minutes * 60 * 1000), pdFALSE, NULL, reboot_timer_callback);
            if (reboot_timer != NULL) {
                xTimerStart(reboot_timer, 0);
                pwr_reboot_flag = 1;
                response.data = "status:pwr_reboot_minutes command accepted";
            } else {
                response.data = "status:Failed to create reboot timer";
            }
            goto send_response;
        }
    }
    else {
        response.data = "status:Unknown or malformed command";
        response.data_length = strlen(response.data);
        goto send_response;
    }

send_response:
	response.data_length = strlen(response.data);
    response.content_length = response.data_length;
    HTTPSRV_cgi_write(&response);

    return response.data_length;
}


static int CGI_HandleRFTMReceive(HTTPSRV_CGI_REQ_STRUCT *param)
{
 HTTPSRV_CGI_RES_STRUCT response = {0};
 response.ses_handle = param->ses_handle;
 response.status_code = HTTPSRV_CODE_OK;
 response.content_type = HTTPSRV_CONTENT_TYPE_PLAIN;

 static char combined_output[4096];
 memset(combined_output, 0, sizeof(combined_output));

 // Read log data
 const uint8_t *log_data = NULL;
 uint32_t log_size = 0;
 status_t status = mflash_file_mmap("log", &log_data, &log_size);
 if (status == kStatus_Success && log_data && log_size > 0)
 {
 strncat(combined_output, (const char *)log_data, log_size);
 }
 else
 {
 strcat(combined_output, "No log data found.\n");
 }

 // Read PER log data (human-readable format)
 const uint8_t *per_log_data = NULL;
 uint32_t per_log_size = 0;
 status = mflash_file_mmap("per_log", &per_log_data, &per_log_size);
 PRINTF("PER log mmap status: %d, size: %lu\n", status, per_log_size);

 if (status == kStatus_Success && per_log_data && per_log_size > 0)
 {
 strcat(combined_output, "\n=== PER Log History ===\n");
 strncat(combined_output, (const char *)per_log_data, per_log_size);
 }
 else
 {
 strcat(combined_output, "\nNo PER log data found.\n");
 }

  // Read LE PER log
  const uint8_t *le_log_data = NULL;
  uint32_t le_log_size = 0;
  status = mflash_file_mmap("le_log", &le_log_data, &le_log_size);
  if (status == kStatus_Success && le_log_data && le_log_size > 0)
  {
  strcat(combined_output, "\n=== LE PER Log History ===\n");
  strncat(combined_output, (const char *)le_log_data, le_log_size);
  }
  else
  {
  strcat(combined_output, "\nNo LE PER log data found.\n");
  }

 response.data = combined_output;
 response.data_length = strlen(combined_output);
 response.content_length = response.data_length;
 HTTPSRV_cgi_write(&response);
 return response.data_length;
}

/* Link lost callback */
static void LinkStatusChangeCallback(bool linkState)
{
    if (linkState == false)
    {
        /* -------- LINK LOST -------- */
        /* DO SOMETHING */
        PRINTF("-------- LINK LOST --------\r\n");
    }
    else
    {
        /* -------- LINK REESTABLISHED -------- */
        /* DO SOMETHING */
        PRINTF("-------- LINK REESTABLISHED --------\r\n");
    }
}

/*!
 * @brief The main task function
 */
 void main_task(void *arg)
{
    uint32_t result = 1;

    PRINTF("\r\n" "Starting webconfig DEMO\r\n");
    init_flash_storage(CONNECTION_INFO_FILENAME);

    char ssid[WPL_WIFI_SSID_LENGTH];
    char password[WPL_WIFI_PASSWORD_LENGTH];
    char security[WIFI_SECURITY_LENGTH];


	WC_DEBUG("[i] Nothing stored yet\r\n");
	strcpy(g_BoardState.ssid, WIFI_SSID);
	strcpy(g_BoardState.password, WIFI_PASSWORD);
	g_BoardState.wifiState = WIFI_STATE_AP;
    g_BoardState.connected = false;

    WC_DEBUG("[i] Initializing Wi-Fi connection... \r\n");

    result = WPL_Init();
    if (result != WPLRET_SUCCESS)
    {
        PRINTF("[!] WPL Init failed: %d\r\n", (uint32_t)result);
        __BKPT(0);
    }

    result = WPL_Start(LinkStatusChangeCallback);
    if (result != WPLRET_SUCCESS)
    {
        PRINTF("[!] WPL Start failed %d\r\n", (uint32_t)result);
        __BKPT(0);
    }

    WC_DEBUG("[i] Successfully initialized Wi-Fi module\r\n");

//     Start WebServer
    if (xTaskCreate(http_srv_task, "http_srv_task", HTTPD_STACKSIZE, NULL, HTTPD_PRIORITY, NULL) != pdPASS)
    {
        PRINTF("[!] HTTPD Task creation failed.");
        while (1)
            __BKPT(0);
    }

//     Main Loop
    while (1)
    {
        switch (g_BoardState.wifiState)
        {
            case WIFI_STATE_AP:
                SetBoardToAP();
                vTaskSuspend(NULL);
                CleanUpAP();
                PRINTF("Ap mode stopped \r\n");
            case WIFI_STATE_RFTM:
            	 PRINTF("Starting RFTM mode \r\n");
               	 configure_rf_defaults();
            default:
            	 PRINTF("default state\r\n");
        }
    }
}
/* Initialize and start local AP */
static uint32_t SetBoardToAP()
{
    uint32_t result;

    /* Set the global ssid and password to the default AP ssid and password */
    strcpy(g_BoardState.ssid, WIFI_SSID);
    strcpy(g_BoardState.password, WIFI_PASSWORD);

    /* Start the access point */
    PRINTF("Starting Access Point: SSID: %s, Chnl: %d\r\n", g_BoardState.ssid, WIFI_AP_CHANNEL);
    result = WPL_Start_AP(g_BoardState.ssid, g_BoardState.password, WIFI_AP_CHANNEL);

    if (result != WPLRET_SUCCESS)
    {
        PRINTF("[!] Failed to start access point\r\n");
        while (1)
            __BKPT(0);
    }
    g_BoardState.connected = true;

    char ip[16];
    WPL_GetIP(ip, 0);
    PRINTF(" Now join that network on your device and connect to this IP: %s\r\n", ip);

    return 0;
}

/* Clean up the local AP after waiting for all tasks to clean up */
static uint32_t CleanUpAP()
{
    /* Give time for reply message to reach the web interface before destorying the conection */
    vTaskDelay(10000 / portTICK_PERIOD_MS);

    WC_DEBUG("[i] Stopping AP!\r\n");
    if (WPL_Stop_AP() != WPLRET_SUCCESS)
    {
        PRINTF("Error while stopping ap\r\n");
        while (1)
            __BKPT(0);
    }

    return 0;
}

/* Connect to the external AP in g_BoardState.ssid */
static uint32_t SetBoardToClient()
{
    int32_t result;
    // If we are already connected, skip the initialization
    if (!g_BoardState.connected)
    {
        /* Add Wi-Fi network */
        if (strstr(g_BoardState.security, "WPA3_SAE"))
        {
            result = WPL_AddNetworkWithSecurity(g_BoardState.ssid, g_BoardState.password, WIFI_NETWORK_LABEL, WPL_SECURITY_WPA3_SAE);
        }
        else
        {
            result = WPL_AddNetworkWithSecurity(g_BoardState.ssid, g_BoardState.password, WIFI_NETWORK_LABEL, WPL_SECURITY_WILDCARD);
        }
        if (result == WPLRET_SUCCESS)
        {
            PRINTF("Connecting as client to ssid: %s with password %s\r\n", g_BoardState.ssid, g_BoardState.password);
            result = WPL_Join(WIFI_NETWORK_LABEL);
        }

        if (result != WPLRET_SUCCESS)
        {
            PRINTF("[!] Cannot connect to Wi-Fi\r\n[!]ssid: %s\r\n[!]passphrase: %s\r\n", g_BoardState.ssid,
                   g_BoardState.password);
            char c;
            do
            {
                PRINTF("[i] To reset the board to AP mode, press 'r'.\r\n");
                PRINTF("[i] In order to try connecting again press 'a'.\r\n");

                do
                {
                    c = GETCHAR();
                    // Skip over \n and \r and don't print the prompt again, just get next char
                } while (c == '\n' || c == '\r');

                switch (c)
                {
                    case 'r':
                    case 'R':
                        if (reset_saved_wifi_credentials(CONNECTION_INFO_FILENAME) != 0)
                        {
                            PRINTF("[!] Error occured during resetting of saved credentials!\r\n");
                            while (1)
                                __BKPT(0);
                        }
                        else
                        {
                            // Reset back to AP mode
                            g_BoardState.wifiState = WIFI_STATE_AP;
                            return 0;
                        }
                        break;
                    case 'a':
                    case 'A':
                        // Try connecting again...
                        return 0;
                    default:
                        PRINTF("Unknown command %c, please try again.\r\n", c);
                }

            } while (1);
        }
        else
        {
            PRINTF("[i] Connected to Wi-Fi\r\nssid: %s\r\n[!]passphrase: %s\r\n", g_BoardState.ssid,
                   g_BoardState.password);
            g_BoardState.connected = true;
            char ip[16];
            WPL_GetIP(ip, 1);
            PRINTF(" Now join that network on your device and connect to this IP: %s\r\n", ip);
        }
    }
    return 0;
}

/* Wait for any transmissions to finish and clean up the Client connection */
static uint32_t CleanUpClient()
{
    /* Give time for reply message to reach the web interface before destroying the connection */
    vTaskDelay(1000 / portTICK_PERIOD_MS);

    /* Leave the external AP */
    if (WPL_Leave() != WPLRET_SUCCESS)
    {
        PRINTF("[!] Error Leaving from Client network.\r\n");
        __BKPT(0);
    }

    /* Remove the network profile */
    if (WPL_RemoveNetwork(WIFI_NETWORK_LABEL) != WPLRET_SUCCESS)
    {
        PRINTF("[!] Failed to remove network profile.\r\n");
        __BKPT(0);
    }

    return 0;
}
/*!
 * @brief Main function.
 */
int main(void)
{
//     Initialize the hardware
    BOARD_InitHardware();

//     Create the main Task
    if (xTaskCreate(main_task, "main_task", 4096, NULL, configMAX_PRIORITIES - 4, &g_BoardState.mainTask) != pdPASS)
    {
        PRINTF("[!] MAIN Task creation failed!\r\n");
        while (1)
            ;
    }

    vTaskStartScheduler();
//     Should not reach this statement
    for (;;)
        ;
}
