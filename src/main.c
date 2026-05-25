/* STM32 Blue Pill blink + USB CDC debug console. */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "stm32_compat.h"
#include "usb.h"
#include "usb_cdc.h"

#define SCB_VTOR            (*(volatile uint32_t *)0xE000ED08u)
#define SYSTICK_CTRL        (*(volatile uint32_t *)0xE000E010u)
#define SYSTICK_LOAD        (*(volatile uint32_t *)0xE000E014u)
#define SYSTICK_VAL         (*(volatile uint32_t *)0xE000E018u)
#define NVIC_ISER0          (*(volatile uint32_t *)0xE000E100u)
#define SCB_AIRCR           (*(volatile uint32_t *)0xE000ED0Cu)

#define RCC_CR_HSEON        (1u << 16)
#define RCC_CR_HSERDY       (1u << 17)
#define RCC_CR_PLLON        (1u << 24)
#define RCC_CR_PLLRDY       (1u << 25)
#define RCC_CFGR_SW_MASK    (3u << 0)
#define RCC_CFGR_SW_PLL     (2u << 0)
#define RCC_CFGR_SWS_MASK   (3u << 2)
#define RCC_CFGR_SWS_PLL    (2u << 2)
#define RCC_CFGR_PPRE1_DIV2 (4u << 8)
#define RCC_CFGR_PLLSRC_HSE (1u << 16)
#define RCC_CFGR_PLLMUL9    (7u << 18)
#define RCC_CFGR_USBPRE     (1u << 22)
#define RCC_APB1ENR_BKPEN   (1u << 27)
#define RCC_APB1ENR_PWREN   (1u << 28)
#define PWR_CR_DBP          (1u << 8)
#define SCB_AIRCR_RESET     0x05FA0004u
#define FLASH_ACR_PRFTBE    (1u << 4)
#define FLASH_ACR_LATENCY_2 (2u << 0)

#define USB_LP_CAN1_RX0_IRQ 20u
#define BOOTLOADER_FLAG     0x424Cu

#define LED_PIN             13u
#define LED_ODR_BIT         (1u << LED_PIN)
#define BLINK_INTERVAL_MS   1000u
#define USB_DP_PIN          12u
#define USB_DP_CRH_SHIFT    16u
#define USB_DP_CRH_MASK     (0xFu << USB_DP_CRH_SHIFT)
#define GPIO_MODE_OUT_2MHZ  0x2u
#define GPIO_MODE_IN_FLOAT  0x4u

#define PWR_BASE            0x40007000u
#define BKP_BASE            0x40006C00u
#define PWR_CR              (*(volatile uint32_t *)(PWR_BASE + 0x00u))
#define BKP_DR10            (*(volatile uint32_t *)(BKP_BASE + 0x28u))

#define CDC_EP0_SIZE        0x08u
#define CDC_RXD_EP          0x01u
#define CDC_TXD_EP          0x81u
#define CDC_NTF_EP          0x82u
#define CDC_DATA_SZ         0x40u
#define CDC_NTF_SZ          0x08u

struct cdc_config {
    struct usb_config_descriptor config;
    struct usb_iad_descriptor comm_iad;
    struct usb_interface_descriptor comm;
    struct usb_cdc_header_desc cdc_hdr;
    struct usb_cdc_call_mgmt_desc cdc_mgmt;
    struct usb_cdc_acm_desc cdc_acm;
    struct usb_cdc_union_desc cdc_union;
    struct usb_endpoint_descriptor comm_ep;
    struct usb_interface_descriptor data;
    struct usb_endpoint_descriptor data_eprx;
    struct usb_endpoint_descriptor data_eptx;
} __attribute__((packed));

static const struct usb_device_descriptor device_desc = {
    .bLength = sizeof(struct usb_device_descriptor),
    .bDescriptorType = USB_DTYPE_DEVICE,
    .bcdUSB = VERSION_BCD(2, 0, 0),
    .bDeviceClass = USB_CLASS_IAD,
    .bDeviceSubClass = USB_SUBCLASS_IAD,
    .bDeviceProtocol = USB_PROTO_IAD,
    .bMaxPacketSize0 = CDC_EP0_SIZE,
    .idVendor = 0x1209,
    .idProduct = 0x0001,
    .bcdDevice = VERSION_BCD(1, 0, 0),
    .iManufacturer = 1,
    .iProduct = 2,
    .iSerialNumber = INTSERIALNO_DESCRIPTOR,
    .bNumConfigurations = 1,
};

static const struct cdc_config config_desc = {
    .config = {
        .bLength = sizeof(struct usb_config_descriptor),
        .bDescriptorType = USB_DTYPE_CONFIGURATION,
        .wTotalLength = sizeof(struct cdc_config),
        .bNumInterfaces = 2,
        .bConfigurationValue = 1,
        .iConfiguration = NO_DESCRIPTOR,
        .bmAttributes = USB_CFG_ATTR_RESERVED | USB_CFG_ATTR_SELFPOWERED,
        .bMaxPower = USB_CFG_POWER_MA(100),
    },
    .comm_iad = {
        .bLength = sizeof(struct usb_iad_descriptor),
        .bDescriptorType = USB_DTYPE_INTERFASEASSOC,
        .bFirstInterface = 0,
        .bInterfaceCount = 2,
        .bFunctionClass = USB_CLASS_CDC,
        .bFunctionSubClass = USB_CDC_SUBCLASS_ACM,
        .bFunctionProtocol = USB_PROTO_NONE,
        .iFunction = NO_DESCRIPTOR,
    },
    .comm = {
        .bLength = sizeof(struct usb_interface_descriptor),
        .bDescriptorType = USB_DTYPE_INTERFACE,
        .bInterfaceNumber = 0,
        .bAlternateSetting = 0,
        .bNumEndpoints = 1,
        .bInterfaceClass = USB_CLASS_CDC,
        .bInterfaceSubClass = USB_CDC_SUBCLASS_ACM,
        .bInterfaceProtocol = USB_PROTO_NONE,
        .iInterface = NO_DESCRIPTOR,
    },
    .cdc_hdr = {
        .bFunctionLength = sizeof(struct usb_cdc_header_desc),
        .bDescriptorType = USB_DTYPE_CS_INTERFACE,
        .bDescriptorSubType = USB_DTYPE_CDC_HEADER,
        .bcdCDC = VERSION_BCD(1, 1, 0),
    },
    .cdc_mgmt = {
        .bFunctionLength = sizeof(struct usb_cdc_call_mgmt_desc),
        .bDescriptorType = USB_DTYPE_CS_INTERFACE,
        .bDescriptorSubType = USB_DTYPE_CDC_CALL_MANAGEMENT,
        .bmCapabilities = 0,
        .bDataInterface = 1,
    },
    .cdc_acm = {
        .bFunctionLength = sizeof(struct usb_cdc_acm_desc),
        .bDescriptorType = USB_DTYPE_CS_INTERFACE,
        .bDescriptorSubType = USB_DTYPE_CDC_ACM,
        .bmCapabilities = 0,
    },
    .cdc_union = {
        .bFunctionLength = sizeof(struct usb_cdc_union_desc),
        .bDescriptorType = USB_DTYPE_CS_INTERFACE,
        .bDescriptorSubType = USB_DTYPE_CDC_UNION,
        .bMasterInterface0 = 0,
        .bSlaveInterface0 = 1,
    },
    .comm_ep = {
        .bLength = sizeof(struct usb_endpoint_descriptor),
        .bDescriptorType = USB_DTYPE_ENDPOINT,
        .bEndpointAddress = CDC_NTF_EP,
        .bmAttributes = USB_EPTYPE_INTERRUPT,
        .wMaxPacketSize = CDC_NTF_SZ,
        .bInterval = 0xFF,
    },
    .data = {
        .bLength = sizeof(struct usb_interface_descriptor),
        .bDescriptorType = USB_DTYPE_INTERFACE,
        .bInterfaceNumber = 1,
        .bAlternateSetting = 0,
        .bNumEndpoints = 2,
        .bInterfaceClass = USB_CLASS_CDC_DATA,
        .bInterfaceSubClass = USB_SUBCLASS_NONE,
        .bInterfaceProtocol = USB_PROTO_NONE,
        .iInterface = NO_DESCRIPTOR,
    },
    .data_eprx = {
        .bLength = sizeof(struct usb_endpoint_descriptor),
        .bDescriptorType = USB_DTYPE_ENDPOINT,
        .bEndpointAddress = CDC_RXD_EP,
        .bmAttributes = USB_EPTYPE_BULK,
        .wMaxPacketSize = CDC_DATA_SZ,
        .bInterval = 0x01,
    },
    .data_eptx = {
        .bLength = sizeof(struct usb_endpoint_descriptor),
        .bDescriptorType = USB_DTYPE_ENDPOINT,
        .bEndpointAddress = CDC_TXD_EP,
        .bmAttributes = USB_EPTYPE_BULK,
        .wMaxPacketSize = CDC_DATA_SZ,
        .bInterval = 0x01,
    },
};

static const struct usb_string_descriptor lang_desc = USB_ARRAY_DESC(USB_LANGID_ENG_US);
static const struct usb_string_descriptor manuf_desc = USB_STRING_DESC("Blue Pill");
static const struct usb_string_descriptor prod_desc = USB_STRING_DESC("Blink CDC Debug");
static const struct usb_string_descriptor *const string_descs[] = {
    &lang_desc,
    &manuf_desc,
    &prod_desc,
};

static usbd_device usb_dev;
static uint32_t usb_ep0_buf[0x20];
static uint8_t cdc_rx_buf[CDC_DATA_SZ];
static volatile uint32_t systick_ms;
static bool cdc_configured;
static bool cdc_dtr;

static struct usb_cdc_line_coding cdc_line = {
    .dwDTERate = 115200,
    .bCharFormat = USB_CDC_1_STOP_BITS,
    .bParityType = USB_CDC_NO_PARITY,
    .bDataBits = 8,
};

void _systick_handler(void)
{
    systick_ms++;
}

void USB_LP_CAN1_RX0_IRQHandler(void)
{
    usbd_poll(&usb_dev);
}

static void clock_init_72mhz(void)
{
    RCC->CR |= RCC_CR_HSEON;
    while ((RCC->CR & RCC_CR_HSERDY) == 0u) {
    }

    FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;
    RCC->CFGR &= ~((0xFu << 4) | (0x7u << 8) | (0x7u << 11) |
                   (1u << 16) | (0xFu << 18) | RCC_CFGR_USBPRE |
                   RCC_CFGR_SW_MASK);
    RCC->CFGR |= RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_PLLSRC_HSE | RCC_CFGR_PLLMUL9;

    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0u) {
    }

    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW_MASK) | RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS_MASK) != RCC_CFGR_SWS_PLL) {
    }
}

static void systick_init(void)
{
    SYSTICK_LOAD = 72000u - 1u;
    SYSTICK_VAL = 0u;
    SYSTICK_CTRL = (1u << 2) | (1u << 1) | (1u << 0);
}

static void led_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
    GPIOC->CRH = (GPIOC->CRH & ~(0xFu << 20)) | (0x2u << 20);
    GPIOC->ODR |= LED_ODR_BIT;
}

static void led_set(bool on)
{
    if (on) {
        GPIOC->ODR &= ~LED_ODR_BIT;
    } else {
        GPIOC->ODR |= LED_ODR_BIT;
    }
}

static void delay_ms(uint32_t ms)
{
    const uint32_t deadline = systick_ms + ms;

    while ((int32_t)(systick_ms - deadline) < 0) {
    }
}

static void usb_dp_soft_disconnect(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
    GPIOA->BRR = (1u << USB_DP_PIN);
    GPIOA->CRH = (GPIOA->CRH & ~USB_DP_CRH_MASK) |
                 (GPIO_MODE_OUT_2MHZ << USB_DP_CRH_SHIFT);
    delay_ms(50u);
    GPIOA->CRH = (GPIOA->CRH & ~USB_DP_CRH_MASK) |
                 (GPIO_MODE_IN_FLOAT << USB_DP_CRH_SHIFT);
    delay_ms(5u);
}

static void enter_dfu_bootloader(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_PWREN | RCC_APB1ENR_BKPEN;
    PWR_CR |= PWR_CR_DBP;
    BKP_DR10 = BOOTLOADER_FLAG;
    PWR_CR &= ~PWR_CR_DBP;
    SCB_AIRCR = SCB_AIRCR_RESET;

    while (1) {
    }
}

static usbd_respond cdc_getdesc(usbd_ctlreq *req, void **address, uint16_t *length)
{
    const uint8_t dtype = req->wValue >> 8;
    const uint8_t dnumber = req->wValue & 0xFF;
    const void *desc = NULL;
    uint16_t len = 0;

    switch (dtype) {
    case USB_DTYPE_DEVICE:
        desc = &device_desc;
        break;
    case USB_DTYPE_CONFIGURATION:
        desc = &config_desc;
        len = sizeof(config_desc);
        break;
    case USB_DTYPE_STRING:
        if (dnumber < 3) {
            desc = string_descs[dnumber];
        } else {
            return usbd_fail;
        }
        break;
    default:
        return usbd_fail;
    }

    if (len == 0) {
        len = ((const struct usb_header_descriptor *)desc)->bLength;
    }

    *address = (void *)desc;
    *length = len;
    return usbd_ack;
}

static usbd_respond cdc_control(usbd_device *dev, usbd_ctlreq *req, usbd_rqc_callback *callback)
{
    (void)callback;

    if (((USB_REQ_RECIPIENT | USB_REQ_TYPE) & req->bmRequestType) !=
        (USB_REQ_INTERFACE | USB_REQ_CLASS)) {
        return usbd_fail;
    }

    if (req->wIndex != 0) {
        return usbd_fail;
    }

    switch (req->bRequest) {
    case USB_CDC_SET_CONTROL_LINE_STATE:
        cdc_dtr = (req->wValue & 1u) != 0u;
        if (!cdc_dtr && cdc_line.dwDTERate == 1200u) {
            enter_dfu_bootloader();
        }
        return usbd_ack;
    case USB_CDC_SET_LINE_CODING:
        memcpy(&cdc_line, req->data, sizeof(cdc_line));
        if (!cdc_dtr && cdc_line.dwDTERate == 1200u) {
            enter_dfu_bootloader();
        }
        return usbd_ack;
    case USB_CDC_GET_LINE_CODING:
        dev->status.data_ptr = &cdc_line;
        dev->status.data_count = sizeof(cdc_line);
        return usbd_ack;
    default:
        return usbd_fail;
    }
}

static void cdc_data_rx(usbd_device *dev, uint8_t event, uint8_t ep)
{
    int len;
    int written;

    if (event != usbd_evt_eprx) {
        return;
    }

    len = usbd_ep_read(dev, ep, cdc_rx_buf, sizeof(cdc_rx_buf));
    if (len <= 0) {
        return;
    }

    written = usbd_ep_write(dev, CDC_TXD_EP, cdc_rx_buf, (uint16_t)len);
    (void)written;
}

static usbd_respond cdc_setconf(usbd_device *dev, uint8_t cfg)
{
    cdc_configured = false;

    if (cfg == 0) {
        usbd_ep_deconfig(dev, CDC_NTF_EP);
        usbd_ep_deconfig(dev, CDC_TXD_EP);
        usbd_ep_deconfig(dev, CDC_RXD_EP);
        usbd_reg_endpoint(dev, CDC_RXD_EP, 0);
        usbd_reg_endpoint(dev, CDC_TXD_EP, 0);
        return usbd_ack;
    }

    if (cfg != 1) {
        return usbd_fail;
    }

    usbd_ep_config(dev, CDC_RXD_EP, USB_EPTYPE_BULK, CDC_DATA_SZ);
    usbd_ep_config(dev, CDC_TXD_EP, USB_EPTYPE_BULK, CDC_DATA_SZ);
    usbd_ep_config(dev, CDC_NTF_EP, USB_EPTYPE_INTERRUPT, CDC_NTF_SZ);
    usbd_reg_endpoint(dev, CDC_RXD_EP, cdc_data_rx);
    usbd_ep_write(dev, CDC_TXD_EP, 0, 0);
    cdc_configured = true;
    return usbd_ack;
}

static void cdc_send(const char *s)
{
    uint16_t len;

    if (!cdc_configured) {
        return;
    }

    while (*s != '\0') {
        len = 0;
        while (s[len] != '\0' && len < CDC_DATA_SZ) {
            len++;
        }
        if (usbd_ep_write(&usb_dev, CDC_TXD_EP, s, len) < 0) {
            return;
        }
        s += len;
    }
}

static void usb_cdc_init(void)
{
    usb_dp_soft_disconnect();
    usbd_init(&usb_dev, &usbd_hw, CDC_EP0_SIZE, usb_ep0_buf, sizeof(usb_ep0_buf));
    usbd_reg_config(&usb_dev, cdc_setconf);
    usbd_reg_control(&usb_dev, cdc_control);
    usbd_reg_descr(&usb_dev, cdc_getdesc);
    usbd_enable(&usb_dev, true);
    usbd_connect(&usb_dev, false);
    for (volatile uint32_t i = 0; i < 720000u; i++) {
    }
    usbd_connect(&usb_dev, true);
    NVIC_ISER0 = (1u << USB_LP_CAN1_RX0_IRQ);
}

int main(void)
{
    uint32_t next_blink;
    bool led_on = false;

    SCB_VTOR = 0x08002000u;
    clock_init_72mhz();
    systick_init();
    led_init();
    usb_cdc_init();

    next_blink = systick_ms + BLINK_INTERVAL_MS;
    cdc_send("blink cdc debug ready\r\n");

    while (1) {
        usbd_poll(&usb_dev);

        if ((int32_t)(systick_ms - next_blink) >= 0) {
            led_on = !led_on;
            led_set(led_on);
            cdc_send(led_on ? "led on\r\n" : "led off\r\n");
            next_blink += BLINK_INTERVAL_MS;
        }
    }
}
