/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Bluetooth MIDI, as the panel sees it (0.7.3). The firmware that has a
 * radio (HAWK CHUA's experimental BLE runtime, runtime/hawk/orch_hawk_glue.c)
 * hands the panel a table of what it can do; a build without one hands
 * nothing, and the CONSOLE page keeps a single bank. Every call here is made
 * from the main loop, never from the audio interrupt, and never inside
 * fm1_engine_pause(): starting the radio holds the audio for a moment.
 *
 * The numbers are HAWK's (core.h: BLE_APP_*), so the glue passes them on.
 * The radio starts Off at every boot and the mode is not saved.
 */
#ifndef ORCH_BLE_H
#define ORCH_BLE_H

enum { ORCH_BLE_OFF = 0, ORCH_BLE_DEVICE = 1, ORCH_BLE_HOST = 2, ORCH_BLE_MODES = 3 };
enum {
    ORCH_BLE_ST_OFF = 0, ORCH_BLE_ST_ADVERTISING, ORCH_BLE_ST_SCANNING,
    ORCH_BLE_ST_CONNECTING, ORCH_BLE_ST_CONNECTED, ORCH_BLE_ST_READY,
    ORCH_BLE_ST_ERROR, ORCH_BLE_ST_COUNT
};

struct orch_ble_ops {
    int (*set_mode)(unsigned mode);          /* 0 on success */
    unsigned (*mode)(void);
    unsigned (*status)(void);
    int (*scan_start)(void);                 /* HOST: look for MIDI peripherals */
    unsigned (*scan_count)(void);
    int (*scan_device)(unsigned index, char name[24], int *rssi);
    int (*connect)(unsigned index);          /* HOST: to a device the scan found */
    void (*disconnect)(void);
};

/* NULL: no radio in this build (the default) */
void orch_ui_set_ble(const struct orch_ble_ops *ops);

#endif
