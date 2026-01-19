################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../SEGGER_SystemView/OS/SEGGER_SYSVIEW_FreeRTOS.c 

OBJS += \
./SEGGER_SystemView/OS/SEGGER_SYSVIEW_FreeRTOS.o 

C_DEPS += \
./SEGGER_SystemView/OS/SEGGER_SYSVIEW_FreeRTOS.d 


# Each subdirectory must supply rules for building sources it contributes
SEGGER_SystemView/OS/%.o SEGGER_SystemView/OS/%.su SEGGER_SystemView/OS/%.cyclo: ../SEGGER_SystemView/OS/%.c SEGGER_SystemView/OS/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F401xE -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I"/Users/louiskwok/STM32CubeIDE/workspace_1.19.0/tetris/SEGGER_SystemView/OS" -I"/Users/louiskwok/STM32CubeIDE/workspace_1.19.0/tetris/SEGGER_SystemView/Config" -I"/Users/louiskwok/STM32CubeIDE/workspace_1.19.0/tetris/SEGGER_SystemView/Rec" -I"/Users/louiskwok/STM32CubeIDE/workspace_1.19.0/tetris/SEGGER_SystemView/SEGGER" -I"/Users/louiskwok/STM32CubeIDE/workspace_1.19.0/tetris/SEGGER_SystemView/SEGGER/Syscalls" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-SEGGER_SystemView-2f-OS

clean-SEGGER_SystemView-2f-OS:
	-$(RM) ./SEGGER_SystemView/OS/SEGGER_SYSVIEW_FreeRTOS.cyclo ./SEGGER_SystemView/OS/SEGGER_SYSVIEW_FreeRTOS.d ./SEGGER_SystemView/OS/SEGGER_SYSVIEW_FreeRTOS.o ./SEGGER_SystemView/OS/SEGGER_SYSVIEW_FreeRTOS.su

.PHONY: clean-SEGGER_SystemView-2f-OS

