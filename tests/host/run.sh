#!/usr/bin/env bash
# Kiểm thử logic trên PC bằng gcc (không cần kit).  Chạy từ thư mục gốc repo:
#   bash tests/host/run.sh
set -euo pipefail
cd "$(dirname "$0")/../.."

python tools/gen_users.py
mkdir -p build/host
SRC=firmware/Core/Src
gcc -std=c11 -Wall -Wextra -Werror -O1 \
    -Ifirmware/Core/Inc \
    tests/host/test_logic.c \
    $SRC/app_fmt.c $SRC/app_mq3.c $SRC/app_datetime.c $SRC/app_history.c \
    $SRC/app_users.c $SRC/app_users_db.c $SRC/app_fsm.c \
    -lm -o build/host/test_logic
./build/host/test_logic
