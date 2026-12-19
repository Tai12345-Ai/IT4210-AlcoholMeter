#ifndef HISTORYVIEW_HPP
#define HISTORYVIEW_HPP

#include <gui_generated/history_screen/HistoryViewBase.hpp>
#include <gui/history_screen/HistoryPresenter.hpp>

class HistoryView : public HistoryViewBase
{
public:
    HistoryView();
    virtual ~HistoryView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
protected:
};

#endif // HISTORYVIEW_HPP
