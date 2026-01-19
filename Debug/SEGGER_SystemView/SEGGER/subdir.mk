################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../SEGGER_SystemView/SEGGER/SEGGER_RTT.c \
../SEGGER_SystemView/SEGGER/SEGGER_RTT_printf.c \
../SEGGER_SystemView/SEGGER/SEGGER_SYSVIEW.c 

S_UPPER_SRCS += \
../SEGGER_SystemView/SEGGER/SEGGER_RTT_ASM_ARMv7M.S 

OBJS += \
./SEGGER_SystemView/SEGGER/SEGGER_RTT.o \
./SEGGER_SystemView/SEGGER/SEGGER_RTT_ASM_ARMv7M.o \
./SEGGER_SystemView/SEGGER/SEGGER_RTT_printf.o \
./SEGGER_SystemView/SEGGER/SEGGER_SYSVIEW.o 

S_UPPER_DEPS += \
./SEGGER_SystemView/SEGGER/SEGGER_RTT_ASM_ARMv7M.d 

C_DEPS += \
./SEGGER_SystemView/SEGGER/SEGGER_RTT.d \
./SEGGER_SystemView/SEGGER/SEGGER_RTT_printf.d \
./SEGGER_SystemView/SEGGER/SEGGER_SYSVIEW.d 


# Each subdirectory must supply rules for building sources it contributes
SEGGER_SystemView/SEGGER/%.o SEGGER_SystemView/SEGGER/%.su SEGGER_SystemView/SEGGER/%.cyclo: ../SEGGER_SystemView/SEGGER/%.c SEGGER_SystemView/SEGGER/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F401xE -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I"/Users/louiskwok/STM32CubeIDE/workspace_1.19.0/tetris/SEGGER_SystemView/OS" -I"/Users/louiskwok/STM32CubeIDE/workspace_1.19.0/tetris/SEGGER_SystemView/Config" -I"/Users/louiskwok/STM32CubeIDE/workspace_1.19.0/tetris/SEGGER_SystemView/Rec" -I"/Users/louiskwok/STM32CubeIDE/workspace_1.19.0/tetris/SEGGER_SystemView/SEGGER" -I"/Users/louiskwok/STM32CubeIDE/workspace_1.19.0/tetris/SEGGER_SystemView/SEGGER/Syscalls" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"
SEGGER_SystemView/SEGGER/%.o: ../SEGGER_SystemView/SEGGER/%.S SEGGER_SystemView/SEGGER/subdir.mk
	arm-none-eabi-gcc -mcpu=cortex-m4 -g3 -DDEBUG -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I"/Users/louiskwok/STM32CubeIDE/workspace_1.19.0/tetris/SEGGER_SystemView/Config" -I"/Users/louiskwok/STM32CubeIDE/workspace_1.19.0/tetris/SEGGER_SystemView/OS" -I"/Users/louiskwok/STM32CubeIDE/workspace_1.19.0/tetris/SEGGER_SystemView/SEGGER" -x assembler-with-cpp -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@" "$<"

clean: clean-SEGGER_SystemView-2f-SEGGER

clean-SEGGER_SystemView-2f-SEGGER:
	-$(RM) ./SEGGER_SystemView/SEGGER/SEGGER_RTT.cyclo ./SEGGER_SystemView/SEGGER/SEGGER_RTT.d ./SEGGER_SystemView/SEGGER/SEGGER_RTT.o ./SEGGER_SystemView/SEGGER/SEGGER_RTT.su ./SEGGER_SystemView/SEGGER/SEGGER_RTT_ASM_ARMv7M.d ./SEGGER_SystemView/SEGGER/SEGGER_RTT_ASM_ARMv7M.o ./SEGGER_SystemView/SEGGER/SEGGER_RTT_printf.cyclo ./SEGGER_SystemView/SEGGER/SEGGER_RTT_printf.d ./SEGGER_SystemView/SEGGER/SEGGER_RTT_printf.o ./SEGGER_SystemView/SEGGER/SEGGER_RTT_printf.su ./SEGGER_SystemView/SEGGER/SEGGER_SYSVIEW.cyclo ./SEGGER_SystemView/SEGGER/SEGGER_SYSVIEW.d ./SEGGER_SystemView/SEGGER/SEGGER_SYSVIEW.o ./SEGGER_SystemView/SEGGER/SEGGER_SYSVIEW.su

.PHONY: clean-SEGGER_SystemView-2f-SEGGER

