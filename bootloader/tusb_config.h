/*
 * TinyUSB Configuration for Boot3 - CLEANED VERSION
 * Minimal CDC-only configuration
 */

#ifndef _TUSB_CONFIG_H_
#define _TUSB_CONFIG_H_

#ifdef __cplusplus
extern "C" {
#endif

//--------------------------------------------------------------------
// Common Configuration
//--------------------------------------------------------------------
#define CFG_TUSB_MCU              OPT_MCU_RP2040  // RP2350 uses same USB controller as RP2040
#define CFG_TUSB_OS               OPT_OS_NONE
#define CFG_TUSB_DEBUG            2  // Enable debug for troubleshooting

// Device configuration
#define CFG_TUD_ENABLED           1
#define CFG_TUD_MAX_SPEED         OPT_MODE_DEFAULT_SPEED
#define CFG_TUD_ENDPOINT0_SIZE    64

// Device mode
#define CFG_TUSB_RHPORT0_MODE     OPT_MODE_DEVICE

//--------------------------------------------------------------------
// Device Class Configuration
//--------------------------------------------------------------------
#define CFG_TUD_CDC               1
#define CFG_TUD_MSC               0
#define CFG_TUD_HID               0
#define CFG_TUD_MIDI              0
#define CFG_TUD_VENDOR            0

// CDC configuration
#define CFG_TUD_CDC_RX_BUFSIZE    64
#define CFG_TUD_CDC_TX_BUFSIZE    64
#define CFG_TUD_CDC_EP_BUFSIZE    64

#ifdef __cplusplus
}
#endif

#endif /* _TUSB_CONFIG_H_ */