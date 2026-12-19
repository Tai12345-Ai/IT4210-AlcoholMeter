#ifndef MODEL_HPP
#define MODEL_HPP

/* Đường dẫn tương đối để cả bản chạy trên kit lẫn Simulator (không có Core/Inc
 * trong include path) đều tìm thấy app_types.h:
 * TouchGFX/gui/include/gui/model -> ../../../../../Core/Inc */
#include "../../../../../Core/Inc/app_types.h"

class ModelListener;

/**
 * Model: cầu nối giữa FreeRTOS và TouchGFX.
 *  - tick() được TouchGFX gọi mỗi khung hình (~60 Hz) trong GUI_Task.
 *  - Đọc uiQueue (AppTask gửi), chuyển cho Presenter đang hiển thị.
 *  - Đọc DS1307 mỗi ~1 s (I2C3 chỉ được dùng trong GUI_Task).
 *  - Giữ bản tin gần nhất để màn hình mới mở (activate) hiển thị ngay.
 */
class Model
{
public:
    Model();

    void bind(ModelListener* listener)
    {
        modelListener = listener;
    }

    void tick();

    const UiMsg_t& getLast() const { return last; }
    const char* getClock() const { return clock; }

protected:
    ModelListener* modelListener;
    UiMsg_t last;
    char clock[24];
    int tickCnt;
#ifdef SIMULATOR
    int demoStep;
    void makeDemo();
#endif
};

#endif // MODEL_HPP
