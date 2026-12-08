#pragma once
#include <furi_hal_usb_cdc.h>

/* App callbacks must be nonblocking. CLI ownership must already be released. */
void fw_usb_callbacks_set(CdcCallbacks* callbacks, void* context);
