#include <gui/history_screen/HistoryView.hpp>
#include <gui/history_screen/HistoryPresenter.hpp>

HistoryPresenter::HistoryPresenter(HistoryView& v)
    : view(v)
{
}

void HistoryPresenter::activate()
{
    view.show(model->getLast());
}

void HistoryPresenter::deactivate()
{
}

void HistoryPresenter::onUiMsg(const UiMsg_t& m)
{
    view.show(m);
}
