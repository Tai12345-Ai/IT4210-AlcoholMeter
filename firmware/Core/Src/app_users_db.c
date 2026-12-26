/* FILE TỰ SINH bởi tools/gen_users.py từ data/users.txt – KHÔNG SỬA TAY. */
#include "app_users_db.h"

const UserEntry g_users[] = {
  { {0xA3, 0xCA, 0xEE, 0x0D}, "Trần Hoài Nam" },
  { {0x00, 0x00, 0x00, 0x02}, "Vũ Tuấn Minh" },
  { {0x00, 0x00, 0x00, 0x03}, "Ngô Vũ Minh" },
  { {0xA3, 0x56, 0x6A, 0x1A}, "Đỗ Văn Tài" },
};
const int g_userCount = (int)(sizeof(g_users) / sizeof(g_users[0]));
