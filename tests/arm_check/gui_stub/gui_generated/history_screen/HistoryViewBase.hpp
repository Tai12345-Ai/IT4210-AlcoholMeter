// GIẢ LẬP HistoryViewBase (KE_HOACH_BTL.md mục 6.2.3).
#ifndef HISTORYVIEWBASE_HPP
#define HISTORYVIEWBASE_HPP
#include <gui/common/FrontendApplication.hpp>
#include <mvp/View.hpp>
#include <gui/history_screen/HistoryPresenter.hpp>
#include <touchgfx/widgets/TextAreaWithWildcard.hpp>
class HistoryViewBase : public touchgfx::View<HistoryPresenter>
{
public:
    HistoryViewBase() {}
    virtual ~HistoryViewBase() {}
    virtual void setupScreen() {}
protected:
    FrontendApplication& application() {
        return *static_cast<FrontendApplication*>(touchgfx::Application::getInstance());
    }
    touchgfx::TextAreaWithOneWildcard txtH1, txtH2, txtH3;
    static const uint16_t TXTH1_SIZE = 72; touchgfx::Unicode::UnicodeChar txtH1Buffer[TXTH1_SIZE];
    static const uint16_t TXTH2_SIZE = 72; touchgfx::Unicode::UnicodeChar txtH2Buffer[TXTH2_SIZE];
    static const uint16_t TXTH3_SIZE = 72; touchgfx::Unicode::UnicodeChar txtH3Buffer[TXTH3_SIZE];
};
#endif
