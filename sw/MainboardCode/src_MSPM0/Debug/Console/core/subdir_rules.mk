################################################################################
# Automatically-generated file. Do not edit!
################################################################################

SHELL = cmd.exe

# Each subdirectory must supply rules for building sources it contributes
Console/core/fixmath.o: C:/Users/eliot/OneDrive/Documents/Homework/ECE\ 445L/Labs/UTendoSwitch/sw/Console/core/fixmath.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"C:/ti/ccs2100/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang.exe" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"C:/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"C:/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"Console/core/$(basename $(<F)).d_raw" -MT"$(@)" -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$<"
	@echo 'Finished building: "$<"'
	@echo ' '

Console/core/gfx.o: C:/Users/eliot/OneDrive/Documents/Homework/ECE\ 445L/Labs/UTendoSwitch/sw/Console/core/gfx.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"C:/ti/ccs2100/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang.exe" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"C:/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"C:/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"Console/core/$(basename $(<F)).d_raw" -MT"$(@)" -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$<"
	@echo 'Finished building: "$<"'
	@echo ' '

Console/core/sintab.o: C:/Users/eliot/OneDrive/Documents/Homework/ECE\ 445L/Labs/UTendoSwitch/sw/Console/core/sintab.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"C:/ti/ccs2100/ccs/tools/compiler/ti-cgt-armllvm_5.1.1.LTS/bin/tiarmclang.exe" -c -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O0 -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0" -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug" -I"C:/ti/mspm0_sdk_2_11_00_07/source/third_party/CMSIS/Core/Include" -I"C:/ti/mspm0_sdk_2_11_00_07/source" -D__MSPM0G3507__ -gdwarf-3 -MMD -MP -MF"Console/core/$(basename $(<F)).d_raw" -MT"$(@)" -I"C:/Users/eliot/OneDrive/Documents/Homework/ECE 445L/Labs/UTendoSwitch/sw/MainboardCode/src_MSPM0/Debug/syscfg"  $(GEN_OPTS__FLAG) -o"$@" "$<"
	@echo 'Finished building: "$<"'
	@echo ' '


