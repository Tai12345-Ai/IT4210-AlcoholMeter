#ifndef HISTORYPRESENTER_HPP
#define HISTORYPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class HistoryView;

class HistoryPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    HistoryPresenter(HistoryView& v);

    virtual void activate();

    virtual void deactivate();

    virtual ~HistoryPresenter() {}

    virtual void onUiMsg(const UiMsg_t& m);

private:
    HistoryPresenter();

    HistoryView& view;
};

#endif // HISTORYPRESENTER_HPP
