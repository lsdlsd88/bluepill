/* STM32F103C8T6 Startup Code for ARM GCC */
/* Vector table */

.syntax unified
.cpu cortex-m3
.fpu softvfp
.thumb

/* Vector table */
.section .isr_vector, "a", %progbits
.word _estack
.word _reset_handler
.word _nmi_handler
.word _hardfault_handler
.word _mpu_fault_handler
.word _bus_fault_handler
.word _usage_fault_handler
.word 0
.word 0
.word 0
.word 0
.word _svcall_handler
.word _debug_monitor_handler
.word 0
.word _pendSV_handler
.word _systick_handler

/* External interrupts */
.word _default_handler              /* WWDG */
.word _default_handler              /* PVD */
.word _default_handler              /* TAMPER */
.word _default_handler              /* RTC */
.word _default_handler              /* FLASH */
.word _default_handler              /* RCC */
.word _default_handler              /* EXTI0 */
.word _default_handler              /* EXTI1 */
.word _default_handler              /* EXTI2 */
.word _default_handler              /* EXTI3 */
.word _default_handler              /* EXTI4 */
.word _default_handler              /* DMA1_Channel1 */
.word _default_handler              /* DMA1_Channel2 */
.word _default_handler              /* DMA1_Channel3 */
.word _default_handler              /* DMA1_Channel4 */
.word _default_handler              /* DMA1_Channel5 */
.word _default_handler              /* DMA1_Channel6 */
.word _default_handler              /* DMA1_Channel7 */
.word _default_handler              /* ADC1_2 */
.word _default_handler              /* USB_HP_CAN1_TX */
.word USB_LP_CAN1_RX0_IRQHandler    /* USB_LP_CAN1_RX0 */
.space 88, 0

/* Reset handler */
.text
.globl _reset_handler
.thumb_func
_reset_handler:
    ldr r0, =_estack
    msr msp, r0

    ldr r0, =_sidata
    ldr r1, =_sdata
    ldr r2, =_edata
copy_data:
    cmp r1, r2
    bcc copy_data_word
    b zero_bss_start
copy_data_word:
    ldr r3, [r0], #4
    str r3, [r1], #4
    b copy_data

zero_bss_start:
    ldr r1, =_sbss
    ldr r2, =_ebss
zero_bss:
    cmp r1, r2
    bcc zero_bss_word
    b main
zero_bss_word:
    movs r3, #0
    str r3, [r1], #4
    b zero_bss

    .size _reset_handler, . - _reset_handler

/* Default handlers */
.globl _nmi_handler
.thumb_func
_nmi_handler:
    b .

.globl _hardfault_handler
.thumb_func
_hardfault_handler:
    b .

.globl _mpu_fault_handler
.thumb_func
_mpu_fault_handler:
    b .

.globl _bus_fault_handler
.thumb_func
_bus_fault_handler:
    b .

.globl _usage_fault_handler
.thumb_func
_usage_fault_handler:
    b .

.globl _svcall_handler
.thumb_func
_svcall_handler:
    b .

.globl _debug_monitor_handler
.thumb_func
_debug_monitor_handler:
    b .

.globl _pendSV_handler
.thumb_func
_pendSV_handler:
    b .

.weak _systick_handler
.thumb_func
_systick_handler:
    b .

.weak USB_LP_CAN1_RX0_IRQHandler
.thumb_set USB_LP_CAN1_RX0_IRQHandler,_default_handler

.globl _default_handler
.thumb_func
_default_handler:
    b .
