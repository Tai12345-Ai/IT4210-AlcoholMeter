/**
 * @file    app_users.c
 * @brief   Tra cứu họ tên theo UID (dữ liệu nằm trong app_users_db.c tự sinh).
 */
#include "app_users_db.h"
#include <string.h>

const char *Users_Lookup(const uint8_t uid[4])
{
  for (int i = 0; i < g_userCount; i++) {
    if (memcmp(g_users[i].uid, uid, 4) == 0) return g_users[i].name;
  }
  return NULL;
}
