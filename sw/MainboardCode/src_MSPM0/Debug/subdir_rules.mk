################################################################################
# Automatically-generated file. Do not edit!
################################################################################

SHELL = cmd.exe

# Each subdirectory must supply rules for building sources it contributes
Clock.o: C:/Users/eliot/OneDrive/Documents/Homework/ECE\ 445L/Labs/UTendoSwitch/sw/MainboardCode/inc/Clock.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"C:/ti/ccs2100/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang.exe" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"C:/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"C:/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"Clock.d_raw" -MT"Clock.o" -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$<"
	@echo 'Finished building: "$<"'
	@echo ' '

%.o: ../%.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"C:/ti/ccs2100/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang.exe" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"C:/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"C:/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"$(basename $(<F)).d_raw" -MT"$(@)" -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$<"
	@echo 'Finished building: "$<"'
	@echo ' '

LaunchPad.o: C:/Users/eliot/OneDrive/Documents/Homework/ECE\ 445L/Labs/UTendoSwitch/sw/MainboardCode/inc/LaunchPad.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"C:/ti/ccs2100/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang.exe" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"C:/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"C:/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"LaunchPad.d_raw" -MT"LaunchPad.o" -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$<"
	@echo 'Finished building: "$<"'
	@echo ' '

Timer.o: C:/Users/eliot/OneDrive/Documents/Homework/ECE\ 445L/Labs/UTendoSwitch/sw/MainboardCode/inc/Timer.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"C:/ti/ccs2100/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang.exe" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"C:/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"C:/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"Timer.d_raw" -MT"Timer.o" -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$<"
	@echo 'Finished building: "$<"'
	@echo ' '

UART.o: C:/Users/eliot/OneDrive/Documents/Homework/ECE\ 445L/Labs/UTendoSwitch/sw/MainboardCode/inc/UART.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"C:/ti/ccs2100/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang.exe" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"C:/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"C:/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"UART.d_raw" -MT"UART.o" -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$<"
	@echo 'Finished building: "$<"'
	@echo ' '

UARTbusywait.o: C:/Users/eliot/OneDrive/Documents/Homework/ECE\ 445L/Labs/UTendoSwitch/sw/MainboardCode/inc/UARTbusywait.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"C:/ti/ccs2100/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang.exe" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"C:/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"C:/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"UARTbusywait.d_raw" -MT"UARTbusywait.o" -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$<"
	@echo 'Finished building: "$<"'
	@echo ' '


