/*
 * Copyright 2025 NXP
 *
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "cred_flash_storage.h"
#include "webconfig.h"
#include "fsl_debug_console.h"
#include "mflash_file.h"
#include "wpl.h"

uint32_t per_log_index = 0;
static bool per_log_initialized = false;

#define FILE_HEADER "wifi_credentials:"

static uint32_t save_file(char *filename, char *data, uint32_t data_len)
{
    if ((filename == NULL) || (strlen(filename) > 63) || (data == NULL) || (data_len <= 0))
        return 1;

    if (kStatus_Success != mflash_file_save(filename, (uint8_t *)data, data_len))
    {
        PRINTF("[!] mflash_save_file failed\r\n");
        __BKPT(0);
        return 1;
    }

    PRINTF("[i] mflash_save_file success\r\n");
    return 0;
}


uint32_t init_flash_storage(char *filename)
{
 (void)filename;

 mflash_file_t file_table[] = {
 { .path = "log", .max_size = 1024 },
 { .path = "per_log", .max_size = 2048 }, // Adjusted for 10 human-readable entries
 { .path = "le_log", .max_size = 1024 },
 {0}
 };

 if (mflash_init(file_table, 1) != kStatus_Success)
 {
 PRINTF("[!] ERROR in mflash_init!\n");
 __BKPT(0);
 return 1;
 }

 const uint8_t *check_data = NULL;
 uint32_t check_size = 0;
 status_t status = mflash_file_mmap("per_log", &check_data, &check_size);

 PRINTF("[debug] mmap status: %d, size: %lu\n", status, check_size);

 if (status != kStatus_Success || check_size == 0)
 {
 PRINTF("[i] Initializing per_log with empty string buffer...\n");
 char empty_data[1] = {0}; // Just a null terminator
 status = mflash_file_save("per_log", (const uint8_t *)empty_data, sizeof(empty_data));
 if (status != kStatus_Success)
 {
 PRINTF("[!] Failed to initialize per_log\n");
 return 1;
 }

 const uint8_t *le_check_data = NULL;
 uint32_t le_check_size = 0;
 status = mflash_file_mmap("le_log", &le_check_data, &le_check_size);
 if (status != kStatus_Success || le_check_size == 0)
 {

     PRINTF("[i] Initializing le_log with empty string buffer...\n");
     char empty_data[1] = {0};
     mflash_file_save("le_log", (const uint8_t *)empty_data, sizeof(empty_data));
 }


 // Optional: verify metadata
 const uint8_t *meta_check;
 uint32_t meta_size;
 if (mflash_file_mmap("per_log", &meta_check, &meta_size) == kStatus_Success)
 {
 uint32_t file_size = *((uint32_t *)meta_check - 2);
 uint32_t magic = *((uint32_t *)meta_check - 1);
 PRINTF("[debug] Metadata after save: size=%lu, magic=0x%08X\n", file_size, magic);
 }
 }
 else
 {
 PRINTF("[i] per_log already initialized. Size: %lu bytes\n", check_size);
 }

 per_log_initialized = true;
 return 0;
}


uint32_t save_wifi_credentials(char *filename, char *ssid, char *passphrase, char *security)
{
    if (filename == NULL || strlen(filename) > 63)
        return 1;

    if (strlen(ssid) > WPL_WIFI_SSID_LENGTH)
    {
        PRINTF("[!] SSID is too long. Max %d chars, got %d.\n", WPL_WIFI_SSID_LENGTH, strlen(ssid));
        return 1;
    }

    if (strlen(passphrase) > WPL_WIFI_PASSWORD_LENGTH)
    {
        PRINTF("[!] Password is too long. Max %d chars, got %d.\n", WPL_WIFI_PASSWORD_LENGTH, strlen(passphrase));
        return 1;
    }

    if (strlen(security) > WIFI_SECURITY_LENGTH)
    {
        PRINTF("[!] Security string is too long.\n");
        return 1;
    }

    char credentials_buf[sizeof(FILE_HEADER) + WPL_WIFI_SSID_LENGTH + WPL_WIFI_PASSWORD_LENGTH + WIFI_SECURITY_LENGTH + 4];
    strcpy(credentials_buf, FILE_HEADER);
    strcat(credentials_buf, ssid);
    strcat(credentials_buf, "\n");
    strcat(credentials_buf, passphrase);
    strcat(credentials_buf, "\n");
    strcat(credentials_buf, security);
    strcat(credentials_buf, "\n");

    return save_file(filename, credentials_buf, strlen(credentials_buf) + 1);
}

uint32_t get_saved_wifi_credentials(char *filename, char *ssid, char *passphrase, char *security)
{
    const uint8_t *credentials_buf;
    uint32_t data_len = 0;

    if (filename == NULL || strlen(filename) > 63)
        return 1;

    ssid[0] = '\0';
    passphrase[0] = '\0';
    security[0] = '\0';

    if (mflash_file_mmap(filename, &credentials_buf, &data_len) != kStatus_Success)
        return 1;

    if (data_len > sizeof(FILE_HEADER) &&
        strncmp((char *)credentials_buf, FILE_HEADER, strlen(FILE_HEADER)) == 0)
    {
        credentials_buf += strlen(FILE_HEADER);
        uint32_t pos = 0;

        while (*credentials_buf != '\n' && pos <= WPL_WIFI_SSID_LENGTH)
            ssid[pos++] = *credentials_buf++;
        ssid[pos] = '\0'; credentials_buf++;

        pos = 0;
        while (*credentials_buf != '\n' && pos <= WPL_WIFI_PASSWORD_LENGTH)
            passphrase[pos++] = *credentials_buf++;
        passphrase[pos] = '\0'; credentials_buf++;

        pos = 0;
        while (*credentials_buf != '\n' && pos <= WIFI_SECURITY_LENGTH)
            security[pos++] = *credentials_buf++;
        security[pos] = '\0';
    }

    return 0;
}

uint32_t reset_saved_wifi_credentials(char *filename)
{
    if (filename == NULL || strlen(filename) > 63)
        return 1;

    return save_file(filename, "", 1);
}


static char per_log_buffer[PER_LOG_BUFFER_SIZE] = {0};
static uint32_t per_log_buffer_offset = 0;

void append_per_log_entry(const char *entry)
{
 size_t entry_len = strlen(entry);
 if (entry_len + per_log_buffer_offset >= PER_LOG_BUFFER_SIZE)
 {
 // Shift buffer left by one record
 memmove(per_log_buffer, per_log_buffer + PER_LOG_ENTRY_SIZE, PER_LOG_BUFFER_SIZE - PER_LOG_ENTRY_SIZE);
 per_log_buffer_offset -= PER_LOG_ENTRY_SIZE;
 memset(&per_log_buffer[per_log_buffer_offset], 0, PER_LOG_ENTRY_SIZE);
 }

 memcpy(&per_log_buffer[per_log_buffer_offset], entry, entry_len);
 per_log_buffer_offset += entry_len;

 // Save to flash
 mflash_file_save("per_log", (const uint8_t *)per_log_buffer, per_log_buffer_offset);


}


void print_per_log_from_flash(void)
{
 const uint8_t *log_data = NULL;
 uint32_t log_size = 0;

 status_t status = mflash_file_mmap("per_log", &log_data, &log_size);
 if (status == kStatus_Success && log_data && log_size > 0)
 {
 PRINTF("=== PER Log History ===\r\n");
 PRINTF("%.*s\r\n", log_size, log_data); // Print entire log buffer
 }
 else
 {
 PRINTF("No PER log data found.\r\n");
 }
}


void append_le_log_entry(const char *entry)
{
    size_t entry_len = strlen(entry);
    if (entry_len + le_log_offset >= LE_LOG_BUFFER_SIZE)
    {
        memmove(le_log_buffer, le_log_buffer + LE_LOG_ENTRY_SIZE, LE_LOG_BUFFER_SIZE - LE_LOG_ENTRY_SIZE);
        le_log_offset -= LE_LOG_ENTRY_SIZE;
        memset(&le_log_buffer[le_log_offset], 0, LE_LOG_ENTRY_SIZE);
    }
    memcpy(&le_log_buffer[le_log_offset], entry, entry_len);
    le_log_offset += entry_len;

    mflash_file_save("le_log", (const uint8_t *)le_log_buffer, le_log_offset);
}


