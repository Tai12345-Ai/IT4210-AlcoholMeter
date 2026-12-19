#!/usr/bin/env bash
# Biên dịch thử code giao diện (firmware/TouchGFX/gui) với header framework TouchGFX 4.26.1
# lấy từ gói X-CUBE-TOUCHGFX, dùng ViewBase GIẢ LẬP (tests/arm_check/gui_stub).
# Chạy 2 lần: bản trên kit (arm-none-eabi-g++) và bản Simulator (-DSIMULATOR).
set -euo pipefail
cd "$(dirname "$0")/../.."
FW="${FW:-$HOME/STM32Cube/Repository/STM32Cube_FW_F4_V1.28.3}"
TGFX="${TGFX:-$HOME/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-TOUCHGFX/4.26.1/Projects/STM32F746G-DISCO/Applications/DynamicGraph/Middlewares/ST/touchgfx/framework/include}"
if [[ -z "${BIN:-}" ]]; then
  BIN="$(ls -d "/c/ST/STM32CubeIDE"*"/STM32CubeIDE/plugins/"*gnu-tools-for-stm32*/tools/bin \
              "/d/My User/STM32CubeIDE_2.0.0/STM32CubeIDE/plugins/"*gnu-tools-for-stm32*/tools/bin 2>/dev/null | head -1 || true)"
fi
CXX="${CXX_ARM:-${BIN:+$BIN/}arm-none-eabi-g++}"
RTOS="$FW/Middlewares/Third_Party/FreeRTOS/Source"
COMMON=(-std=c++14 -Wall -Wextra -Werror -fno-exceptions -fno-rtti
        -Ifirmware/TouchGFX/gui/include -Itests/arm_check/gui_stub -isystem "$TGFX")
TARGET_INC=(-Itests/arm_check/stub -Ifirmware/Core/Inc -I"$FW/Drivers/STM32F4xx_HAL_Driver/Inc"
            -I"$FW/Drivers/CMSIS/Device/ST/STM32F4xx/Include" -I"$FW/Drivers/CMSIS/Include"
            -I"$RTOS/include" -I"$RTOS/CMSIS_RTOS_V2" -I"$RTOS/portable/GCC/ARM_CM4F")
for f in $(find firmware/TouchGFX/gui/src -name "*.cpp"); do
  echo "[kit]       $f"
  "$CXX" -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard \
      -DSTM32F429xx -DUSE_HAL_DRIVER "${COMMON[@]}" "${TARGET_INC[@]}" -fsyntax-only "$f"
  echo "[simulator] $f"
  "$CXX" -mcpu=cortex-m4 -mthumb -DSIMULATOR "${COMMON[@]}" -fsyntax-only "$f"
done
echo "GUI build check: OK"
