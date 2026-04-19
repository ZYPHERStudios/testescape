#include <stdio.h>
#include <stdint.h>
#include <libusb.h>

static libusb_context *ctx;
static libusb_device_handle *dev;
static uint8_t buf[4096];
static int len;

static void usb_send(const uint8_t *b, int l) {
  int t;
  libusb_bulk_transfer(dev, 0x02, (uint8_t *)b, l, &t, 10000);
  printf("send %d: [", l);

  for (int i = 0; i < l && i < 80; i++) {
    printf("%02x ", b[i]);
  }

  printf("]\n");
}

static void usb_recv(void) {
  libusb_bulk_transfer(dev, 0x81, buf, 4096, &len, 10000);
  printf("recv %d: [", len);

  for (int i = 0; i < len && i < 80; i++) {
    printf("%02x ", buf[i]);
  }

  printf("]\n");
}

static void ack(void) {
  static const uint8_t a[] = { 0x00, 0x00, 0x00, 0x02, 0x05, 0xe0, 0x00 };
  usb_send(a, sizeof(a));
}

int main(void) {
  libusb_init(&ctx);
  libusb_set_option(ctx, LIBUSB_OPTION_LOG_LEVEL, LIBUSB_LOG_LEVEL_NONE);
  dev = libusb_open_device_with_vid_pid(ctx, 0x0451, 0xE008);

  if (dev) {
    if (libusb_kernel_driver_active(dev, 0)) {
      libusb_detach_kernel_driver(dev, 0);
    }

    libusb_claim_interface(dev, 0);

    printf("starting...\n");

    static const uint8_t size_req[] = { 0x00, 0x00, 0x00, 0x04, 0x01, 0x00, 0x00, 0x04, 0x00 };

    usb_send(size_req, sizeof(size_req));
    usb_recv();

    static const uint8_t ping[] = { 0x00, 0x00, 0x00, 0x10, 0x04, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x01, 0x00, 0x03, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x07, 0xd0 };

    usb_send(ping, sizeof(ping));
    usb_recv();
    usb_recv();
    ack();

    static const uint8_t hdr[] = { 0x00, 0x00, 0x00, 0x13, 0x04, 0x00, 0x00, 0x00, 0x0f, 0x00, 0x07, 0x00, 0x04, 0x05, 0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01 };

    usb_send(hdr, sizeof(hdr));
    usb_recv();
    usb_recv();
    ack();

    static const uint8_t content[] = { 0x00, 0x00, 0x00, 0x0a, 0x04, 0x00, 0x00, 0x00, 0x06, 0x00, 0x0d, 0x00, 0x02, 0x00, 0x00 };

    usb_send(content, sizeof(content));
    usb_recv();
    usb_recv();
    ack();

    while (buf[9] == 0xBB) {
      usb_recv();
      ack();
    }

    static const uint8_t eot[] = { 0x00, 0x00, 0x00, 0x06, 0x04, 0x00, 0x00, 0x00, 0x02, 0xDD, 0x00 };

    usb_send(eot, sizeof(eot));
    usb_recv();

    printf("done.\n");

    libusb_release_interface(dev, 0);
    libusb_close(dev);
  } else {
    printf("device not found.\n");
  }

  libusb_exit(ctx);

  return 0;
}