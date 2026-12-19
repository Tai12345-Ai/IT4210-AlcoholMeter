#ifndef MAINVIEW_HPP
#define MAINVIEW_HPP

#include <gui_generated/main_screen/MainViewBase.hpp>
#include <gui/main_screen/MainPresenter.hpp>

/**
 * Màn hình chính. Các widget (txtStatus, txtUid, ...) được kéo thả trong
 * TouchGFX Designer và sinh ra trong MainViewBase – tên phải khớp KE_HOACH_BTL.md mục 6.2.2.
 */
class MainView : public MainViewBase
{
public:
    MainView();
    virtual ~MainView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    /** Hiển thị nội dung từ AppTask; UI_GOTO_HISTORY thì chuyển sang màn lịch sử. */
    void show(const UiMsg_t& m);

    void setClock(const char* s);

protected:
};

#endif // MAINVIEW_HPP
