#include <gui/history_screen/HistoryView.hpp>
#include <touchgfx/Unicode.hpp>

using namespace touchgfx;

static void setUtf8(Unicode::UnicodeChar* dst, uint16_t size, const char* s)
{
    uint16_t n = Unicode::fromUTF8(reinterpret_cast<const uint8_t*>(s), dst, size - 1);
    dst[n] = 0;
}

HistoryView::HistoryView()
{
}

void HistoryView::setupScreen()
{
    HistoryViewBase::setupScreen();
}

void HistoryView::tearDownScreen()
{
    HistoryViewBase::tearDownScreen();
}

void HistoryView::show(const UiMsg_t& m)
{
    if (m.type == UI_GOTO_MAIN)
    {
        application().gotoMainScreenNoTransition();
        return;
    }
    setUtf8(txtH1Buffer, TXTH1_SIZE, m.hist[0]);
    setUtf8(txtH2Buffer, TXTH2_SIZE, m.hist[1]);
    setUtf8(txtH3Buffer, TXTH3_SIZE, m.hist[2]);
    invalidate();
}
