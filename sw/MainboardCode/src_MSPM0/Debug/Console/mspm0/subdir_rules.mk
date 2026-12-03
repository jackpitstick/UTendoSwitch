################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Each subdirectory must supply rules for building sources it contributes
Console/mspm0/console_main.o: /home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/Console/platform/mspm0/console_main.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"/home/summerpear/ti/ccs2101/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"Console/mspm0/$(basename $(<F)).d_raw" -MT"$(@)" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

Console/mspm0/display_test.o: /home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/Console/platform/mspm0/display_test.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"/home/summerpear/ti/ccs2101/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"Console/mspm0/$(basename $(<F)).d_raw" -MT"$(@)" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

Console/mspm0/hal_ra8875.o: /home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/Console/platform/mspm0/hal_ra8875.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"/home/summerpear/ti/ccs2101/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"Console/mspm0/$(basename $(<F)).d_raw" -MT"$(@)" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

Console/mspm0/pong_main.o: /home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/Console/platform/mspm0/pong_main.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"/home/summerpear/ti/ccs2101/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"Console/mspm0/$(basename $(<F)).d_raw" -MT"$(@)" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '

Console/mspm0/racer_main.o: /home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/Console/platform/mspm0/racer_main.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"/home/summerpear/ti/ccs2101/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"/home/summerpear/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"Console/mspm0/$(basename $(<F)).d_raw" -MT"$(@)" -I"/home/summerpear/Documents/UT/Fall2026/ECE445L/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$(shell echo $<)"
	@echo 'Finished building: "$<"'
	@echo ' '


