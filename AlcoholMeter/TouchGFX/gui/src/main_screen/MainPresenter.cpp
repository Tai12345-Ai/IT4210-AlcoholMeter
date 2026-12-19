#include <gui/main_screen/MainView.hpp>
#include <gui/main_screen/MainPresenter.hpp>

MainPresenter::MainPresenter(MainView& v)
    : view(v)
{
}

void MainPresenter::activate()
{
    view.show(model->getLast());
    view.setClock(model->getClock());
}

void MainPresenter::deactivate()
{
}

void MainPresenter::onUiMsg(const UiMsg_t& m)
{
    view.show(m);
}

void MainPresenter::onClock(const char* s)
{
    view.setClock(s);
}
