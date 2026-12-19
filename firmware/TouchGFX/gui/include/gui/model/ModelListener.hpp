#ifndef MODELLISTENER_HPP
#define MODELLISTENER_HPP

#include <gui/model/Model.hpp>

/**
 * Giao diện mà mọi Presenter kế thừa. Model gọi các hàm ảo này;
 * Presenter của màn hình nào đang hiện thì override để chuyển dữ liệu cho View.
 */
class ModelListener
{
public:
    ModelListener() : model(0) {}

    virtual ~ModelListener() {}

    void bind(Model* m)
    {
        model = m;
    }

    /** Có bản tin mới từ AppTask (uiQueue). */
    virtual void onUiMsg(const UiMsg_t& m) { (void)m; }

    /** Giờ mới đọc từ DS1307, dạng "HH:MM:SS DD/MM/YYYY". */
    virtual void onClock(const char* s) { (void)s; }

protected:
    Model* model;
};

#endif // MODELLISTENER_HPP
