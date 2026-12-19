// GIẢ LẬP MainViewBase với đúng tên widget/buffer như KE_HOACH_BTL.md mục 6.2.2.
#ifndef MAINVIEWBASE_HPP
#define MAINVIEWBASE_HPP
#include <gui/common/FrontendApplication.hpp>
#include <mvp/View.hpp>
#include <gui/main_screen/MainPresenter.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/TextAreaWithWildcard.hpp>
#include <touchgfx/containers/Container.hpp>
class MainViewBase : public touchgfx::View<MainPresenter>
{
public:
    MainViewBase() {}
    virtual ~MainViewBase() {}
    virtual void setupScreen() {}
protected:
    FrontendApplication& application() {
        return *static_cast<FrontendApplication*>(touchgfx::Application::getInstance());
    }
    touchgfx::Box bg, barBg, bar;
    touchgfx::TextAreaWithOneWildcard txtClock, txtStatus, txtUid, txtName, txtRaw, txtMgL, txtBlood, txtLevel, txtPopup;
    touchgfx::Container popup;
    static const uint16_t TXTCLOCK_SIZE = 24;   touchgfx::Unicode::UnicodeChar txtClockBuffer[TXTCLOCK_SIZE];
    static const uint16_t TXTSTATUS_SIZE = 64;  touchgfx::Unicode::UnicodeChar txtStatusBuffer[TXTSTATUS_SIZE];
    static const uint16_t TXTUID_SIZE = 12;     touchgfx::Unicode::UnicodeChar txtUidBuffer[TXTUID_SIZE];
    static const uint16_t TXTNAME_SIZE = 40;    touchgfx::Unicode::UnicodeChar txtNameBuffer[TXTNAME_SIZE];
    static const uint16_t TXTRAW_SIZE = 12;     touchgfx::Unicode::UnicodeChar txtRawBuffer[TXTRAW_SIZE];
    static const uint16_t TXTMGL_SIZE = 12;     touchgfx::Unicode::UnicodeChar txtMgLBuffer[TXTMGL_SIZE];
    static const uint16_t TXTBLOOD_SIZE = 12;   touchgfx::Unicode::UnicodeChar txtBloodBuffer[TXTBLOOD_SIZE];
    static const uint16_t TXTLEVEL_SIZE = 32;   touchgfx::Unicode::UnicodeChar txtLevelBuffer[TXTLEVEL_SIZE];
    static const uint16_t TXTPOPUP_SIZE = 100;  touchgfx::Unicode::UnicodeChar txtPopupBuffer[TXTPOPUP_SIZE];
};
#endif
