/* Adapted from felipearmat/OGX-Mini-improved, USBHost/PioUsbRelease.c (3fe3bb8).
 * C is required because Pico-PIO-USB's internal header is not C++ compatible.
 * Only call after host deinit and SOF shutdown, before restarting the same port. */
#include "Board/Config.h"
#if defined(CONFIG_EN_USB_HOST) && defined(PIO_USB_DP_PIN)

#include <hardware/dma.h>
#include <hardware/pio.h>

#include "pio_usb.h"
#include "pio_usb_ll.h"
#include "usb_rx.pio.h"

#include "USBHost/PioUsbRelease.h"

void pio_usb_release_hw(void)
{
    pio_port_t* pp = &pio_port[0];
    pio_sm_set_enabled(pp->pio_usb_tx, pp->sm_tx, false);
    pio_sm_set_enabled(pp->pio_usb_rx, pp->sm_rx, false);
    pio_sm_set_enabled(pp->pio_usb_rx, pp->sm_eop, false);
    dma_channel_abort(pp->tx_ch);
    pio_remove_program(pp->pio_usb_tx, pp->fs_tx_program, pp->offset_tx);
    pio_remove_program(pp->pio_usb_rx, pp->debug_pin_rx < 0 ? &usb_nrzi_decoder_program : &usb_nrzi_decoder_debug_program, pp->offset_rx);
    pio_remove_program(pp->pio_usb_rx, pp->debug_pin_eop < 0 ? &usb_edge_detector_program : &usb_edge_detector_debug_program, pp->offset_eop);
    pio_sm_unclaim(pp->pio_usb_tx, pp->sm_tx);
    pio_sm_unclaim(pp->pio_usb_rx, pp->sm_rx);
    pio_sm_unclaim(pp->pio_usb_rx, pp->sm_eop);
    dma_channel_unclaim(pp->tx_ch);
}

#endif
