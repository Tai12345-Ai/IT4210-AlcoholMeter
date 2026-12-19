// GIẢ LẬP để biên dịch thử – dự án thật dùng file do TouchGFX Designer sinh.
#ifndef FRONTENDAPPLICATION_HPP
#define FRONTENDAPPLICATION_HPP
#include <mvp/MVPApplication.hpp>
class FrontendApplication : public touchgfx::MVPApplication
{
public:
    void gotoMainScreenNoTransition();
    void gotoHistoryScreenNoTransition();   // sinh ra nhờ Interaction "Change screen -> History"
};
#endif
