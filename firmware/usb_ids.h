#ifndef ARGUS_USB_IDS_H
#define ARGUS_USB_IDS_H

enum { ARGUS_EP_OUT = 0x01, ARGUS_EP_IN = 0x81, ARGUS_DAP_INTERFACE = 0 };

void usb_poll(void);

#endif
