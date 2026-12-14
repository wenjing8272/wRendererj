#include"UI.h"
#include"RHIDevice.h"
#include"imgui_impl_glfw.h"
#include"WindowManager.h"
#include"Logger.h"

namespace UI{

    UI::UI(const RHI::RHIDevice& device,const Platform::WindowManager& window)
    {
        WJ_LOG_INFO("create UI"); 
    }   
    UI::~UI()
    {
        WJ_LOG_INFO("dwstroy UI");
    }

}
