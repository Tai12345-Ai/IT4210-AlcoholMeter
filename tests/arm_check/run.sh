#!/usr/bin/env bash
# Biên dịch thử toàn bộ firmware/Core/Src bằng arm-none-eabi-gcc (của STM32CubeIDE)
# với HAL + FreeRTOS thật trong STM32Cube_FW_F4. Không link, chỉ kiểm tra lỗi biên dịch.
#   bash tests/arm_check/run.sh
set -euo pipefail
cd "$(dirname "$0")/../.."
FW="${FW:-$HOME/STM32Cube/Repository/STM32Cube_FW_F4_V1.28.3}"
if [[ -z "${BIN:-}" ]]; then
  BIN="$(ls -d "/c/ST/STM32CubeIDE"*"/STM32CubeIDE/plugins/"*gnu-tools-for-stm32*/tools/bin \
              "/d/My User/STM32CubeIDE_2.0.0/STM32CubeIDE/plugins/"*gnu-tools-for-stm32*/tools/bin 2>/dev/null | head -1 || true)"
fi
CC="${CC_ARM:-${BIN:+$BIN/}arm-none-eabi-gcc}"
RTOS="$FW/Middlewares/Third_Party/FreeRTOS/Source"
INC=(-Itests/arm_check/stub -Ifirmware/Core/Inc
     -I"$FW/Drivers/STM32F4xx_HAL_Driver/Inc" -I"$FW/Drivers/CMSIS/Device/ST/STM32F4xx/Include"
     -I"$FW/Drivers/CMSIS/Include" -I"$RTOS/include" -I"$RTOS/CMSIS_RTOS_V2" -I"$RTOS/portable/GCC/ARM_CM4F")
mkdir -p build/arm
python tools/gen_users.py >/dev/null
for f in firmware/Core/Src/*.c; do
  echo "CC $f"
  "$CC" -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -std=gnu11 -O2 \
        -Wall -Wextra -Werror -DSTM32F429xx -DUSE_HAL_DRIVER "${INC[@]}" \
        -c "$f" -o "build/arm/$(basename "${f%.c}").o"
done
"${CC%gcc}size" build/arm/*.o
echo "ARM build check: OK"
