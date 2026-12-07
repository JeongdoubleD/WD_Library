#!/bin/bash
# =====================================================================================================
#  WD Library : MCU family table of the build check tools (sourced by wd_build_check.sh,
#  wd_config_matrix.sh, wd_module_check.sh) - WD Library 2.2.0
#
#  in  : WD_FAMILY (h7 | l4, default h7), WD_DEVICE (optional, CMSIS device define, e.g. STM32L476xx)
#  out : WD_CPU      compiler CPU / FPU options
#        WD_DEFS     defines (device, HAL, CMSIS-DSP core)
#        WD_SDK_DIRS SDK include directories relative to the reference CubeMX project
#        WD_BOARD    default board configuration (Boards/<WD_BOARD>) when -c is not given (3.0.0)
#
#  Adding a family : one case entry (CPU / FPU of the core, default device, HAL folder name).
# =====================================================================================================

WD_FAMILY="${WD_FAMILY:-h7}"
WD_DEVICE="${WD_DEVICE:-}"

case "$WD_FAMILY" in
    h7)
        WD_CPU="-mcpu=cortex-m7 -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb"
        WD_DEVICE="${WD_DEVICE:-STM32H743xx}"
        WD_DEFS="-DDEBUG -DARM_MATH_CM4 -DUSE_HAL_DRIVER -D$WD_DEVICE -DUSE_PWR_LDO_SUPPLY"
        WD_HAL="STM32H7xx"
        WD_BOARD="STM32H743XI_Ref"
        ;;
    l4)
        WD_CPU="-mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb"
        WD_DEVICE="${WD_DEVICE:-STM32L496xx}"
        WD_DEFS="-DDEBUG -DARM_MATH_CM4 -DUSE_HAL_DRIVER -D$WD_DEVICE"
        WD_HAL="STM32L4xx"
        WD_BOARD="STM32L496ZG_Generic"
        ;;
    *)
        echo "error : unknown family '$WD_FAMILY' (h7 | l4) - add it to _Tools/wd_family.sh"; exit 2 ;;
esac

WD_SDK_DIRS="Core/Inc Drivers/${WD_HAL}_HAL_Driver/Inc Drivers/${WD_HAL}_HAL_Driver/Inc/Legacy \
Middlewares/Third_Party/FreeRTOS/Source/include Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 \
Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F \
Drivers/CMSIS/Device/ST/${WD_HAL}/Include Drivers/CMSIS/Include Drivers/CMSIS/DSP/Include"
