################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../MyLib/bluetooth.c \
../MyLib/bmp280.c \
../MyLib/buzzer.c \
../MyLib/ctrl_fan.c \
../MyLib/dustsensor.c \
../MyLib/ens160.c \
../MyLib/fall_detection.c \
../MyLib/mold_detection.c 

OBJS += \
./MyLib/bluetooth.o \
./MyLib/bmp280.o \
./MyLib/buzzer.o \
./MyLib/ctrl_fan.o \
./MyLib/dustsensor.o \
./MyLib/ens160.o \
./MyLib/fall_detection.o \
./MyLib/mold_detection.o 

C_DEPS += \
./MyLib/bluetooth.d \
./MyLib/bmp280.d \
./MyLib/buzzer.d \
./MyLib/ctrl_fan.d \
./MyLib/dustsensor.d \
./MyLib/ens160.d \
./MyLib/fall_detection.d \
./MyLib/mold_detection.d 


# Each subdirectory must supply rules for building sources it contributes
MyLib/%.o MyLib/%.su MyLib/%.cyclo: ../MyLib/%.c MyLib/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F411xE -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../MyLib -I../Middlewares/ST/AI/Inc -I../X-CUBE-AI/App -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-MyLib

clean-MyLib:
	-$(RM) ./MyLib/bluetooth.cyclo ./MyLib/bluetooth.d ./MyLib/bluetooth.o ./MyLib/bluetooth.su ./MyLib/bmp280.cyclo ./MyLib/bmp280.d ./MyLib/bmp280.o ./MyLib/bmp280.su ./MyLib/buzzer.cyclo ./MyLib/buzzer.d ./MyLib/buzzer.o ./MyLib/buzzer.su ./MyLib/ctrl_fan.cyclo ./MyLib/ctrl_fan.d ./MyLib/ctrl_fan.o ./MyLib/ctrl_fan.su ./MyLib/dustsensor.cyclo ./MyLib/dustsensor.d ./MyLib/dustsensor.o ./MyLib/dustsensor.su ./MyLib/ens160.cyclo ./MyLib/ens160.d ./MyLib/ens160.o ./MyLib/ens160.su ./MyLib/fall_detection.cyclo ./MyLib/fall_detection.d ./MyLib/fall_detection.o ./MyLib/fall_detection.su ./MyLib/mold_detection.cyclo ./MyLib/mold_detection.d ./MyLib/mold_detection.o ./MyLib/mold_detection.su

.PHONY: clean-MyLib

