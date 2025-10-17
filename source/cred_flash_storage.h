/*
 * Copyright 2020, 2025 NXP
 * All rights reserved.
 *
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdint.h>

#ifndef CRED_FLASH_STORAGE_H
#define CRED_FLASH_STORAGE_H

uint32_t init_flash_storage(char *filename);

uint32_t save_wifi_credentials(char *filename, char *ssid, char *passphrase, char *security);

uint32_t get_saved_wifi_credentials(char *filename, char *ssid, char *passphrase, char *security);

uint32_t reset_saved_wifi_credentials(char *filename);
void mflash_save_per_record(void);

#define PER_LOG_FILE "per_log"


#define PER_LOG_MAX_RECORDS 10
#define PER_LOG_ENTRY_SIZE 200
#define PER_LOG_BUFFER_SIZE (PER_LOG_MAX_RECORDS * PER_LOG_ENTRY_SIZE)
#define LE_LOG_ENTRY_SIZE 32
#define LE_LOG_BUFFER_SIZE (LE_LOG_ENTRY_SIZE * 10)  // 320 bytes total

static char le_log_buffer[LE_LOG_BUFFER_SIZE] = {0};
static uint32_t le_log_offset = 0;


void append_per_log_entry(const char *entry);
void print_per_log_from_flash(void);
void append_le_log_entry(const char *entry);
#endif
