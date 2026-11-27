/*
 * Copyright (c) 2020 Raspberry Pi (Trading) Ltd.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _PICOBOOT_CONNECTION_H
#define _PICOBOOT_CONNECTION_H

// todo we should use fully encapsulate libusb

#include <assert.h>
#if HAS_LIBUSB
#ifdef _WIN32
#define NOMINMAX
#endif
#include <libusb.h>
#endif
#include "boot/picoboot.h"
#include "model.h"

#define VENDOR_ID_RASPBERRY_PI      0x2e8au
#define PRODUCT_ID_RP2040_USBBOOT   0x0003u
#define PRODUCT_ID_DEBUGPROBE_OLD   0x0004u
#define PRODUCT_ID_MICROPYTHON      0x0005u
#define PRODUCT_ID_STDIO_USB        0x0009u
#define PRODUCT_ID_RP2040_STDIO_USB 0x000au
#define PRODUCT_ID_CIRCUITPYTHON    0x000bu
#define PRODUCT_ID_DEBUGPROBE       0x000cu
#define PRODUCT_ID_RP2350_USBBOOT   0x000fu

#ifdef __cplusplus
extern "C" {
#endif

enum picoboot_device_result {
    // For these comments, selected vid/pid means either BOOTSEL vid/pid, stdio_usb vid/pid, or vid/pid was passed to picoboot_open_device
    // (e.g. by passing --vid, --pid, or --debugprobe)
    //
    // NOTE: the order of this enum matters

    // Devices that can be used by picotool
    dr_vidpid_bootrom_ok,               // selected vid/pid has a picoboot interface (i.e. device in BOOTSEL)
    dr_vidpid_usb_reset,                // selected vid/pid has a USB reset interface (e.g. stdio_usb, or custom vid/pid)

    // Devices missing required interfaces, so cannot be used by picotool
    dr_vidpid_bootrom_no_interface,     // selected vid/pid has no picoboot interface (and no reset interface as that is checked for first)
    dr_vidpid_debugprobe_no_reset,      // debugprobe vid/pid, but no reset interface (e.g. firmware <=2.3.1)
    dr_vidpid_stdio_usb_no_reset,       // stdio_usb vid/pid, but no reset interface (e.g. PICO_ENABLE_USB_RESET_VIA_VENDOR_INTERFACE=0)

    // Devices failed to open (e.g. requires sudo)
    dr_vidpid_bootrom_cant_connect,     // bootrom vid/pid
    dr_vidpid_bootrom_cant_claim,       // PICOBOOT interface could not be claimed (e.g. in use by another program)
    dr_vidpid_debugprobe_cant_connect,  // debugprobe vid/pid
    dr_vidpid_stdio_usb_cant_connect,   // stdio_usb vid/pid
    dr_vidpid_cant_connect,             // custom vid/pid

    // Special known pids that require extra detection (e.g. USB reset interface)
    dr_vidpid_debugprobe,               // debugprobe vid/pid, with a USB reset interface - only returned when not searching for debugprobe vid/pid

    // Everything below here is never a target device
    // Other known pids for no device found messages
    dr_vidpid_micropython,              // micropython vid/pid
    dr_vidpid_circuitpython,            // circuitpython vid/pid
    dr_vidpid_debugprobe_old,           // old picoprobe vid/pid (custom OpenOCD protocol, before the CMSIS-DAP releases)

    // Ignored devices
    dr_vidpid_unknown,                  // unknown device (e.g. no vid/pid/serial match)
    dr_error,                           // an error occurred (e.g. libusb_get_device_descriptor or libusb_get_active_config_descriptor failed)
};


#if HAS_LIBUSB
// note that vid and pid are filters, unless both are specified in which case a device with that VID and PID is allowed for RP2350
// debugprobe should be set when targeting DebugProbes with --debugprobe, so RP2040s in BOOTSEL mode are also reported
enum picoboot_device_result picoboot_open_device(libusb_device *device, libusb_device_handle **dev_handle, chip_t *chip, int vid, int pid, const char* ser, bool debugprobe);

int picoboot_reset(libusb_device_handle *usb_device);
int picoboot_cmd_status_verbose(libusb_device_handle *usb_device, struct picoboot_cmd_status *status,
                                bool local_verbose);
int picoboot_cmd_status(libusb_device_handle *usb_device, struct picoboot_cmd_status *status);
int picoboot_exclusive_access(libusb_device_handle *usb_device, uint8_t exclusive);
int picoboot_enter_cmd_xip(libusb_device_handle *usb_device);
int picoboot_exit_xip(libusb_device_handle *usb_device);
int picoboot_reboot(libusb_device_handle *usb_device, uint32_t pc, uint32_t sp, uint32_t delay_ms);
int picoboot_reboot2(libusb_device_handle *usb_device, struct picoboot_reboot2_cmd *reboot_cmd);
int picoboot_get_info(libusb_device_handle *usb_device, struct picoboot_get_info_cmd *cmd, uint8_t *buffer, uint32_t len);
int picoboot_exec(libusb_device_handle *usb_device, uint32_t addr);
int picoboot_flash_erase(libusb_device_handle *usb_device, uint32_t addr, uint32_t len);
int picoboot_vector(libusb_device_handle *usb_device, uint32_t addr);
int picoboot_write(libusb_device_handle *usb_device, uint32_t addr, uint8_t *buffer, uint32_t len);
int picoboot_read(libusb_device_handle *usb_device, uint32_t addr, uint8_t *buffer, uint32_t len);
int picoboot_otp_write(libusb_device_handle *usb_device, struct picoboot_otp_cmd *otp_cmd, uint8_t *buffer, uint32_t len);
int picoboot_otp_read(libusb_device_handle *usb_device, struct picoboot_otp_cmd *otp_cmd, uint8_t *buffer, uint32_t len);
int picoboot_poke(libusb_device_handle *usb_device, uint32_t addr, uint32_t data);
int picoboot_peek(libusb_device_handle *usb_device, uint32_t addr, uint32_t *data);
int picoboot_flash_id(libusb_device_handle *usb_device, uint64_t *data);
#endif

// we require 256 (as this is the page size supported by the device)
#define LOG2_PAGE_SIZE 8u
#ifdef PAGE_SIZE
#undef PAGE_SIZE
#endif
#define PAGE_SIZE (1u << LOG2_PAGE_SIZE)
#define FLASH_SECTOR_ERASE_SIZE 4096u

static inline bool is_size_aligned(uint32_t addr, int size) {
#ifndef _MSC_VER
    assert(__builtin_popcount(size)==1);
#endif
    return !(addr & (size-1));
}

#ifdef __cplusplus
}
#endif
#endif
