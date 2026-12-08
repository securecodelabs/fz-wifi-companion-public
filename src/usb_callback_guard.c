#include "usb_callback_guard.h"
#include <furi.h>

void fw_usb_callbacks_set(CdcCallbacks* callbacks, void* context) {
    /* SDK 1.5.1 publishes callback and context in separate stores. A USB IRQ
     * between them could invoke the new callback with an old/NULL context. */
    FURI_CRITICAL_ENTER();
    furi_hal_cdc_set_callbacks(0, callbacks, context);
    FURI_CRITICAL_EXIT();
}
