#include <gui/main_screen/MainView.hpp>
#include <touchgfx/Color.hpp>
#include <touchgfx/Unicode.hpp>

using namespace touchgfx;

/** Chép chuỗi UTF-8 (có dấu tiếng Việt) vào buffer wildcard, luôn kết thúc bằng 0. */
static void setUtf8(Unicode::UnicodeChar* dst, uint16_t size, const char* s)
{
    uint16_t n = Unicode::fromUTF8(reinterpret_cast<const uint8_t*>(s), dst, size - 1);
    dst[n] = 0;
}

/** Màu theo mức: xanh = không cồn, vàng = mức 1, cam = mức 2, đỏ = mức 3, xám = chưa đo. */
static colortype levelColor(uint8_t level)
{
    switch (level)
    {
    case 0:  return Color::getColorFromRGB(0x2E, 0xCC, 0x71);
    case 1:  return Color::getColorFromRGB(0xF1, 0xC4, 0x0F);
    case 2:  return Color::getColorFromRGB(0xE6, 0x7E, 0x22);
    case 3:  return Color::getColorFromRGB(0xE7, 0x4C, 0x3C);
    default: return Color::getColorFromRGB(0xBD, 0xC3, 0xC7);
    }
}

MainView::MainView()
{
}

void MainView::setupScreen()
{
    MainViewBase::setupScreen();
}

void MainView::tearDownScreen()
{
    MainViewBase::tearDownScreen();
}

void MainView::show(const UiMsg_t& m)
{
    if (m.type == UI_GOTO_HISTORY)
    {
        // Hàm này chỉ được sinh ra khi trong Designer có Interaction "Change screen" -> History
        application().gotoHistoryScreenNoTransition();
        return;
    }

    setUtf8(txtStatusBuffer, TXTSTATUS_SIZE, m.status);
    setUtf8(txtUidBuffer, TXTUID_SIZE, m.uid);
    setUtf8(txtNameBuffer, TXTNAME_SIZE, m.name);
    setUtf8(txtLevelBuffer, TXTLEVEL_SIZE, m.levelText);
    Unicode::snprintfFloat(txtRawBuffer, TXTRAW_SIZE, "%.2f", m.volt);
    Unicode::snprintfFloat(txtMgLBuffer, TXTMGL_SIZE, "%.3f", m.mgL);
    Unicode::snprintfFloat(txtBloodBuffer, TXTBLOOD_SIZE, "%.1f", m.mg100);

    txtLevel.setColor(levelColor(m.level));
    bar.setColor(levelColor(m.level == UI_LEVEL_NONE ? 1 : m.level));
    bar.setWidth(barBg.getWidth() * m.barPercent / 100);

    if (m.popup[0] != '\0')
    {
        setUtf8(txtPopupBuffer, TXTPOPUP_SIZE, m.popup);
        popup.setVisible(true);
    }
    else
    {
        popup.setVisible(false);
    }

    invalidate();   // vẽ lại cả màn hình (240x320, 5 lần/giây là nhẹ)
}

void MainView::setClock(const char* s)
{
    setUtf8(txtClockBuffer, TXTCLOCK_SIZE, s);
    txtClock.invalidate();
}
