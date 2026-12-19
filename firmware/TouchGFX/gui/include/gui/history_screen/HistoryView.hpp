#ifndef HISTORYVIEW_HPP
#define HISTORYVIEW_HPP

#include <gui_generated/history_screen/HistoryViewBase.hpp>
#include <gui/history_screen/HistoryPresenter.hpp>

/** Màn hình lịch sử 3 lượt đo gần nhất (widget txtH1, txtH2, txtH3 kéo thả trong Designer). */
class HistoryView : public HistoryViewBase
{
public:
    HistoryView();
    virtual ~HistoryView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    /** Hiển thị lịch sử; UI_GOTO_MAIN thì quay về màn chính. */
    void show(const UiMsg_t& m);

protected:
};

#endif // HISTORYVIEW_HPP
