#include "../../include/msp432_i2s.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "driverlib/ssi.h"
#include "driverlib/uart.h"
#include "inc/hw_memmap.h"

void msp432_i2s_init(uint32_t sysClockRate) {
    // Enable GPIO Port A and SSI2
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_SSI2);

    // Mux PA2 (CLK), PA3 (FSS/WS), PA4 (RX/SD)
    GPIOPinConfigure(GPIO_PA2_SSI2CLK);
    GPIOPinConfigure(GPIO_PA3_SSI2FSS);
    GPIOPinConfigure(GPIO_PA4_SSI2XDAT0);

    GPIOPinTypeSSI(GPIO_PORTA_BASE, GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4);

    // Set SSI2 to Master Mode, 1.024 MHz clock for 16 kHz 32-bit frame capture
    SSIConfigSetExpClk(SSI2_BASE, sysClockRate, SSI_FRF_MOTO_MODE_0,
                       SSI_MODE_MASTER, 1024000, 16);

    SSIEnable(SSI2_BASE);
}

void msp432_i2s_read_frame(float *output_buffer, uint16_t frame_size) {
    uint32_t raw_data;
    for (uint16_t i = 0; i < frame_size; i++) {
        // Read raw PCM words from SSI hardware FIFO
        SSIDataGet(SSI2_BASE, &raw_data);
        // Normalize 16/24-bit PCM word into floating point (-1.0f to 1.0f)
        int32_t sample = (int32_t)raw_data;
        output_buffer[i] = (float)sample / 32768.0f;
    }
}

void msp432_uart_init(uint32_t sysClockRate, uint32_t baudRate) {
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);

    GPIOPinConfigure(GPIO_PA0_U0RX);
    GPIOPinConfigure(GPIO_PA1_U0TX);
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);

    UARTConfigSetExpClk(UART0_BASE, sysClockRate, baudRate,
                        (UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE));
}