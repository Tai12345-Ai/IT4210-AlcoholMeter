#ifndef MAINPRESENTER_HPP
#define MAINPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class MainView;

class MainPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    MainPresenter(MainView& v);

    /** Gọi khi màn hình Main được mở: hiển thị ngay dữ liệu gần nhất của Model. */
    virtual void activate();

    virtual void deactivate();

    virtual ~MainPresenter() {}

    virtual void onUiMsg(const UiMsg_t& m);
    virtual void onClock(const char* s);

private:
    MainPresenter();

    MainView& view;
};

#endif // MAINPRESENTER_HPP
