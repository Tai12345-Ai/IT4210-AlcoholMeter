/**
 * @file    app_history.c
 * @brief   Lịch sử 3 lượt đo gần nhất (xem app_history.h).
 */
#include "app_history.h"
#include "app_datetime.h"
#include "app_fmt.h"
#include <stdio.h>
#include <string.h>

static Record_t s_buf[HISTORY_SIZE];
static int s_head;    /* vị trí sẽ ghi tiếp theo */
static int s_count;

void History_Clear(void)
{
  memset(s_buf, 0, sizeof(s_buf));
  s_head = 0;
  s_count = 0;
}

void History_Push(const Record_t *r)
{
  s_buf[s_head] = *r;
  s_head = (s_head + 1) % HISTORY_SIZE;
  if (s_count < HISTORY_SIZE) s_count++;
}

int History_Count(void) { return s_count; }

const Record_t *History_Get(int i)
{
  if (i < 0 || i >= s_count) return NULL;
  int idx = (s_head - 1 - i + HISTORY_SIZE) % HISTORY_SIZE;
  return &s_buf[idx];
}

void History_FormatLine(char *buf, size_t n, const Record_t *r)
{
  char t[16], name[24], mg[12];
  DateTime_FormatShort(t, sizeof t, &r->time);
  Fmt_Utf8Copy(name, sizeof name, r->name);   /* cắt tên dài, không vỡ ký tự có dấu */
  Fmt_Fixed(mg, sizeof mg, r->mgL, 3);
  snprintf(buf, n, "%s  %s  %s mg/L  M%u", t, name, mg, r->level);
}
