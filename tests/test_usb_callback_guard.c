#include "usb_callback_guard.h"
#include <furi.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition) do { \
    if(!(condition)) { \
        fprintf(stderr, "line %d: %s\n", __LINE__, #condition); \
        exit(1); \
    } \
} while(0)

typedef struct { unsigned identity; } Context;
static CdcCallbacks* installed;
static void* installed_context;
static unsigned irq_depth, inject_at, delivered, synchronous;
static bool pending;

static void check_context(void* context, unsigned identity) {
    CHECK(context && ((Context*)context)->identity == identity);
}
static void tx_a(void* context) { check_context(context, 1); ++delivered; }
static void tx_b(void* context) { check_context(context, 2); ++delivered; }
static void state_a(void* context, CdcState state) {
    (void)state; check_context(context, 1); ++synchronous;
}
static void state_b(void* context, CdcState state) {
    (void)state; check_context(context, 2); ++synchronous;
}
static CdcCallbacks callbacks_a = {.tx_ep_callback = tx_a, .state_callback = state_a};
static CdcCallbacks callbacks_b = {.tx_ep_callback = tx_b, .state_callback = state_b};

static void dispatch(void) {
    if(!irq_depth && pending) {
        pending = false;
        if(installed && installed->tx_ep_callback) installed->tx_ep_callback(installed_context);
    }
}
unsigned test_critical_enter(void) { return irq_depth++; }
void test_critical_exit(unsigned previous) {
    CHECK(irq_depth == previous + 1);
    irq_depth = previous;
    dispatch();
}
static void interrupt(unsigned point) {
    if(point == inject_at) { pending = true; dispatch(); }
}
void furi_hal_cdc_set_callbacks(uint8_t interface, CdcCallbacks* callbacks, void* context) {
    CHECK(interface == 0);
    /* SDK 1.5.1 stores these pointers separately, without a critical section,
     * and invokes state callbacks synchronously during handover. */
    interrupt(0);
    if(installed && installed->state_callback)
        installed->state_callback(installed_context, CdcStateDisconnected);
    installed = callbacks;
    interrupt(1);
    installed_context = context;
    interrupt(2);
    if(installed && installed->state_callback)
        installed->state_callback(installed_context, CdcStateConnected);
    interrupt(3);
}
int main(void) {
    for(unsigned cycle = 0; cycle < 10000; ++cycle) {
        Context* a = malloc(sizeof(*a));
        Context* b = malloc(sizeof(*b));
        CHECK(a && b);
        a->identity = 1; b->identity = 2;
        inject_at = cycle % 4;
        unsigned before = delivered;
        fw_usb_callbacks_set(&callbacks_a, a);
        fw_usb_callbacks_set(&callbacks_b, b);
        free(a);
        unsigned previous = test_critical_enter();
        fw_usb_callbacks_set(&callbacks_b, b);
        CHECK(irq_depth == previous + 1); /* Preserve a caller's existing mask. */
        test_critical_exit(previous);
        fw_usb_callbacks_set(NULL, NULL);
        free(b);
        CHECK(!irq_depth && !installed && !installed_context);
        CHECK(delivered > before);
        pending = true; dispatch(); /* No callback may use the freed context. */
    }
    CHECK(synchronous == 60000);
    puts("PASS: 10,000 USB callback handovers with injected interrupts and teardown");
    return 0;
}
