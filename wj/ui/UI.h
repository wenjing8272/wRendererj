
namespace RHI{
    class RHIDevice;
}

namespace Platform{
    class WindowManager;
}

namespace UI{
    class UI{
    public:
        UI(const RHI::RHIDevice& device,const Platform::WindowManager& window);
        ~UI();
        UI(const UI& otherUI) = delete;
        UI& operator=(const UI& otherUI) = delete;
    private:

        bool isInitImgui = false;
    };
}
