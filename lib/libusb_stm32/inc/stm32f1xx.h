#ifndef STM32F1XX_H
#define STM32F1XX_H

#include <stdint.h>

#define __IO volatile

typedef struct {
    __IO uint32_t CRL;
    __IO uint32_t CRH;
    __IO uint32_t IDR;
    __IO uint32_t ODR;
    __IO uint32_t BSRR;
    __IO uint32_t BRR;
    __IO uint32_t LCKR;
} GPIO_TypeDef;

typedef struct {
    __IO uint32_t CR;
    __IO uint32_t CFGR;
    __IO uint32_t CIR;
    __IO uint32_t APB2RSTR;
    __IO uint32_t APB1RSTR;
    __IO uint32_t AHBENR;
    __IO uint32_t APB2ENR;
    __IO uint32_t APB1ENR;
    __IO uint32_t BDCR;
    __IO uint32_t CSR;
} RCC_TypeDef;

typedef struct {
    __IO uint32_t ACR;
    __IO uint32_t KEYR;
    __IO uint32_t OPTKEYR;
    __IO uint32_t SR;
    __IO uint32_t CR;
    __IO uint32_t AR;
    __IO uint32_t RESERVED;
    __IO uint32_t OBR;
    __IO uint32_t WRPR;
} FLASH_TypeDef;

typedef struct {
    __IO uint16_t EP0R;
    uint16_t RESERVED0;
    __IO uint16_t EP1R;
    uint16_t RESERVED1;
    __IO uint16_t EP2R;
    uint16_t RESERVED2;
    __IO uint16_t EP3R;
    uint16_t RESERVED3;
    __IO uint16_t EP4R;
    uint16_t RESERVED4;
    __IO uint16_t EP5R;
    uint16_t RESERVED5;
    __IO uint16_t EP6R;
    uint16_t RESERVED6;
    __IO uint16_t EP7R;
    uint16_t RESERVED7[17];
    __IO uint16_t CNTR;
    uint16_t RESERVED8;
    __IO uint16_t ISTR;
    uint16_t RESERVED9;
    __IO uint16_t FNR;
    uint16_t RESERVED10;
    __IO uint16_t DADDR;
    uint16_t RESERVED11;
    __IO uint16_t BTABLE;
} USB_TypeDef;

#define PERIPH_BASE             0x40000000u
#define APB1PERIPH_BASE         PERIPH_BASE
#define APB2PERIPH_BASE         (PERIPH_BASE + 0x00010000u)
#define AHBPERIPH_BASE          (PERIPH_BASE + 0x00020000u)

#define GPIOA_BASE              (APB2PERIPH_BASE + 0x00000800u)
#define GPIOB_BASE              (APB2PERIPH_BASE + 0x00000C00u)
#define GPIOC_BASE              (APB2PERIPH_BASE + 0x00001000u)
#define GPIOD_BASE              (APB2PERIPH_BASE + 0x00001400u)
#define RCC_BASE                (AHBPERIPH_BASE + 0x00001000u)
#define FLASH_R_BASE            (AHBPERIPH_BASE + 0x00002000u)
#define USB_BASE                (APB1PERIPH_BASE + 0x00005C00u)
#define USB_PMAADDR             (APB1PERIPH_BASE + 0x00006000u)
#define UID_BASE                0x1FFFF7E8u

#define GPIOA                   ((GPIO_TypeDef *)GPIOA_BASE)
#define GPIOB                   ((GPIO_TypeDef *)GPIOB_BASE)
#define GPIOC                   ((GPIO_TypeDef *)GPIOC_BASE)
#define GPIOD                   ((GPIO_TypeDef *)GPIOD_BASE)
#define RCC                     ((RCC_TypeDef *)RCC_BASE)
#define FLASH                   ((FLASH_TypeDef *)FLASH_R_BASE)
#define USB                     ((USB_TypeDef *)USB_BASE)

#define RCC_APB1ENR_USBEN       (1u << 23)
#define RCC_APB1RSTR_USBRST     (1u << 23)
#define RCC_APB2ENR_IOPAEN      (1u << 2)
#define RCC_APB2ENR_IOPBEN      (1u << 3)
#define RCC_APB2ENR_IOPCEN      (1u << 4)
#define RCC_APB2ENR_IOPDEN      (1u << 5)

#define FLASH_ACR_LATENCY       (7u << 0)
#define FLASH_ACR_LATENCY_1     (1u << 0)

#define USB_EP_CTR_RX           0x8000u
#define USB_EP_DTOG_RX          0x4000u
#define USB_EPRX_STAT           0x3000u
#define USB_EP_SETUP            0x0800u
#define USB_EP_T_FIELD          0x0600u
#define USB_EP_KIND             0x0100u
#define USB_EP_CTR_TX           0x0080u
#define USB_EP_DTOG_TX          0x0040u
#define USB_EPTX_STAT           0x0030u
#define USB_EPADDR_FIELD        0x000Fu
#define USB_EPREG_MASK          (USB_EP_CTR_RX | USB_EP_SETUP | USB_EP_T_FIELD | \
                                 USB_EP_KIND | USB_EP_CTR_TX | USB_EPADDR_FIELD)

#define USB_EP_CONTROL          0x0200u
#define USB_EP_ISOCHRONOUS      0x0400u
#define USB_EP_BULK             0x0000u
#define USB_EP_INTERRUPT        0x0600u

#define USB_EP_TX_DIS           0x0000u
#define USB_EP_TX_STALL         0x0010u
#define USB_EP_TX_NAK           0x0020u
#define USB_EP_TX_VALID         0x0030u
#define USB_EP_RX_DIS           0x0000u
#define USB_EP_RX_STALL         0x1000u
#define USB_EP_RX_NAK           0x2000u
#define USB_EP_RX_VALID         0x3000u

#define USB_CNTR_FRES           0x0001u
#define USB_CNTR_PDWN           0x0002u
#define USB_CNTR_LPMODE         0x0004u
#define USB_CNTR_FSUSP          0x0008u
#define USB_CNTR_RESUME         0x0010u
#define USB_CNTR_ESOFM          0x0100u
#define USB_CNTR_SOFM           0x0200u
#define USB_CNTR_RESETM         0x0400u
#define USB_CNTR_SUSPM          0x0800u
#define USB_CNTR_WKUPM          0x1000u
#define USB_CNTR_ERRM           0x2000u
#define USB_CNTR_PMAOVRM        0x4000u
#define USB_CNTR_CTRM           0x8000u

#define USB_ISTR_EP_ID          0x000Fu
#define USB_ISTR_CTR            0x8000u
#define USB_ISTR_RESET          0x0400u
#define USB_ISTR_SOF            0x0200u
#define USB_ISTR_WKUP           0x1000u
#define USB_ISTR_SUSP           0x0800u
#define USB_ISTR_ERR            0x2000u

#define USB_DADDR_EF            0x0080u
#define USB_FNR_FN              0x07FFu

#endif
