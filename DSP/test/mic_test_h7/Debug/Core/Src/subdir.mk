################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Src/arm_bitreversal2.c \
../Core/Src/arm_cfft_f32.c \
../Core/Src/arm_cfft_init_f32.c \
../Core/Src/arm_cfft_radix8_f32.c \
../Core/Src/arm_cmplx_mag_f32.c \
../Core/Src/arm_common_tables.c \
../Core/Src/arm_const_structs.c \
../Core/Src/arm_rfft_fast_f32.c \
../Core/Src/arm_rfft_fast_init_f32.c \
../Core/Src/dma.c \
../Core/Src/dsp_functions.c \
../Core/Src/gpio.c \
../Core/Src/main.c \
../Core/Src/sai.c \
../Core/Src/speaker_test.c \
../Core/Src/stm32h7xx_hal_msp.c \
../Core/Src/stm32h7xx_it.c \
../Core/Src/syscalls.c \
../Core/Src/sysmem.c \
../Core/Src/system_stm32h7xx.c \
../Core/Src/usart.c 

OBJS += \
./Core/Src/arm_bitreversal2.o \
./Core/Src/arm_cfft_f32.o \
./Core/Src/arm_cfft_init_f32.o \
./Core/Src/arm_cfft_radix8_f32.o \
./Core/Src/arm_cmplx_mag_f32.o \
./Core/Src/arm_common_tables.o \
./Core/Src/arm_const_structs.o \
./Core/Src/arm_rfft_fast_f32.o \
./Core/Src/arm_rfft_fast_init_f32.o \
./Core/Src/dma.o \
./Core/Src/dsp_functions.o \
./Core/Src/gpio.o \
./Core/Src/main.o \
./Core/Src/sai.o \
./Core/Src/speaker_test.o \
./Core/Src/stm32h7xx_hal_msp.o \
./Core/Src/stm32h7xx_it.o \
./Core/Src/syscalls.o \
./Core/Src/sysmem.o \
./Core/Src/system_stm32h7xx.o \
./Core/Src/usart.o 

C_DEPS += \
./Core/Src/arm_bitreversal2.d \
./Core/Src/arm_cfft_f32.d \
./Core/Src/arm_cfft_init_f32.d \
./Core/Src/arm_cfft_radix8_f32.d \
./Core/Src/arm_cmplx_mag_f32.d \
./Core/Src/arm_common_tables.d \
./Core/Src/arm_const_structs.d \
./Core/Src/arm_rfft_fast_f32.d \
./Core/Src/arm_rfft_fast_init_f32.d \
./Core/Src/dma.d \
./Core/Src/dsp_functions.d \
./Core/Src/gpio.d \
./Core/Src/main.d \
./Core/Src/sai.d \
./Core/Src/speaker_test.d \
./Core/Src/stm32h7xx_hal_msp.d \
./Core/Src/stm32h7xx_it.d \
./Core/Src/syscalls.d \
./Core/Src/sysmem.d \
./Core/Src/system_stm32h7xx.d \
./Core/Src/usart.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Src/%.o Core/Src/%.su Core/Src/%.cyclo: ../Core/Src/%.c Core/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m7 -std=gnu11 -g3 -DDEBUG -DARM_MATH_CM7 -DUSE_PWR_LDO_SUPPLY -DUSE_HAL_DRIVER -DSTM32H723xx -c -I../Core/Inc -I"C:/Users/deyon/OneDrive - McMaster University/4OI6 AB - Engineering Design/Learning-Oriented-Arm/DSP/test/mic_test_h7/Drivers/CMSIS/Include/dsp" -I"C:/Users/deyon/OneDrive - McMaster University/4OI6 AB - Engineering Design/Learning-Oriented-Arm/DSP/test/mic_test_h7/Drivers/CMSIS/Include" -I"C:/Users/deyon/OneDrive - McMaster University/4OI6 AB - Engineering Design/Learning-Oriented-Arm/DSP/test/mic_test_h7/Core/Inc" -I"C:/Users/deyon/OneDrive - McMaster University/4OI6 AB - Engineering Design/Learning-Oriented-Arm/DSP/test/mic_test_h7/Drivers/CMSIS/Include" -I../Drivers/STM32H7xx_HAL_Driver/Inc -I../Drivers/STM32H7xx_HAL_Driver/Inc/Legacy -I../Drivers/BSP/STM32H7xx_Nucleo -I../Drivers/CMSIS/Device/ST/STM32H7xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -ftls-model=local-exec -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Src

clean-Core-2f-Src:
	-$(RM) ./Core/Src/arm_bitreversal2.cyclo ./Core/Src/arm_bitreversal2.d ./Core/Src/arm_bitreversal2.o ./Core/Src/arm_bitreversal2.su ./Core/Src/arm_cfft_f32.cyclo ./Core/Src/arm_cfft_f32.d ./Core/Src/arm_cfft_f32.o ./Core/Src/arm_cfft_f32.su ./Core/Src/arm_cfft_init_f32.cyclo ./Core/Src/arm_cfft_init_f32.d ./Core/Src/arm_cfft_init_f32.o ./Core/Src/arm_cfft_init_f32.su ./Core/Src/arm_cfft_radix8_f32.cyclo ./Core/Src/arm_cfft_radix8_f32.d ./Core/Src/arm_cfft_radix8_f32.o ./Core/Src/arm_cfft_radix8_f32.su ./Core/Src/arm_cmplx_mag_f32.cyclo ./Core/Src/arm_cmplx_mag_f32.d ./Core/Src/arm_cmplx_mag_f32.o ./Core/Src/arm_cmplx_mag_f32.su ./Core/Src/arm_common_tables.cyclo ./Core/Src/arm_common_tables.d ./Core/Src/arm_common_tables.o ./Core/Src/arm_common_tables.su ./Core/Src/arm_const_structs.cyclo ./Core/Src/arm_const_structs.d ./Core/Src/arm_const_structs.o ./Core/Src/arm_const_structs.su ./Core/Src/arm_rfft_fast_f32.cyclo ./Core/Src/arm_rfft_fast_f32.d ./Core/Src/arm_rfft_fast_f32.o ./Core/Src/arm_rfft_fast_f32.su ./Core/Src/arm_rfft_fast_init_f32.cyclo ./Core/Src/arm_rfft_fast_init_f32.d ./Core/Src/arm_rfft_fast_init_f32.o ./Core/Src/arm_rfft_fast_init_f32.su ./Core/Src/dma.cyclo ./Core/Src/dma.d ./Core/Src/dma.o ./Core/Src/dma.su ./Core/Src/dsp_functions.cyclo ./Core/Src/dsp_functions.d ./Core/Src/dsp_functions.o ./Core/Src/dsp_functions.su ./Core/Src/gpio.cyclo ./Core/Src/gpio.d ./Core/Src/gpio.o ./Core/Src/gpio.su ./Core/Src/main.cyclo ./Core/Src/main.d ./Core/Src/main.o ./Core/Src/main.su ./Core/Src/sai.cyclo ./Core/Src/sai.d ./Core/Src/sai.o ./Core/Src/sai.su ./Core/Src/speaker_test.cyclo ./Core/Src/speaker_test.d ./Core/Src/speaker_test.o ./Core/Src/speaker_test.su ./Core/Src/stm32h7xx_hal_msp.cyclo ./Core/Src/stm32h7xx_hal_msp.d ./Core/Src/stm32h7xx_hal_msp.o ./Core/Src/stm32h7xx_hal_msp.su ./Core/Src/stm32h7xx_it.cyclo ./Core/Src/stm32h7xx_it.d ./Core/Src/stm32h7xx_it.o ./Core/Src/stm32h7xx_it.su ./Core/Src/syscalls.cyclo ./Core/Src/syscalls.d ./Core/Src/syscalls.o ./Core/Src/syscalls.su ./Core/Src/sysmem.cyclo ./Core/Src/sysmem.d ./Core/Src/sysmem.o ./Core/Src/sysmem.su ./Core/Src/system_stm32h7xx.cyclo ./Core/Src/system_stm32h7xx.d ./Core/Src/system_stm32h7xx.o ./Core/Src/system_stm32h7xx.su ./Core/Src/usart.cyclo ./Core/Src/usart.d ./Core/Src/usart.o ./Core/Src/usart.su

.PHONY: clean-Core-2f-Src

