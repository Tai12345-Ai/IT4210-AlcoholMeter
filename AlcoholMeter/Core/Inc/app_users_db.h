/**
 * @file    app_users_db.h
 * @brief   Danh sách thẻ -> họ tên. Dữ liệu (app_users_db.c) do tools/gen_users.py
 *          SINH TỰ ĐỘNG từ data/users.txt – không sửa tay file .c đó.
 */
#ifndef APP_USERS_DB_H
#define APP_USERS_DB_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  uint8_t     uid[4];
  const char *name;   /* UTF-8 */
} UserEntry;

extern const UserEntry g_users[];
extern const int       g_userCount;

/** @brief Tìm họ tên theo UID 4 byte. Trả về NULL nếu thẻ không có trong danh sách. */
const char *Users_Lookup(const uint8_t uid[4]);

#ifdef __cplusplus
}
#endif
#endif /* APP_USERS_DB_H */
