################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Each subdirectory must supply rules for building sources it contributes
Clock.o: /home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/inc/Clock.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"/home/summerpear/ti/ccs2101/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"$(basename $(<F)).d_raw" -MT"$(@)" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

%.o: ../%.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"/home/summerpear/ti/ccs2101/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"$(basename $(<F)).d_raw" -MT"$(@)" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

LaunchPad.o: /home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/inc/LaunchPad.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"/home/summerpear/ti/ccs2101/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"$(basename $(<F)).d_raw" -MT"$(@)" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

SPI.o: /home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/inc/SPI.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"/home/summerpear/ti/ccs2101/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"$(basename $(<F)).d_raw" -MT"$(@)" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

ST7735_SDC.o: /home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/inc/ST7735_SDC.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"/home/summerpear/ti/ccs2101/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"$(basename $(<F)).d_raw" -MT"$(@)" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

Timer.o: /home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/inc/Timer.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"/home/summerpear/ti/ccs2101/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"$(basename $(<F)).d_raw" -MT"$(@)" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

UART.o: /home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/inc/UART.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"/home/summerpear/ti/ccs2101/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"$(basename $(<F)).d_raw" -MT"$(@)" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

UARTbusywait.o: /home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/inc/UARTbusywait.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"/home/summerpear/ti/ccs2101/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"$(basename $(<F)).d_raw" -MT"$(@)" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '


