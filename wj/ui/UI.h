#include<memory>
#include<cstdint>

namespace RHI{
    class RHIDevice;
}

namespace Platform{
    class WindowManager;
}

namespace UI{
    class UI{
    public:
        explicit UI();
        ~UI();
        UI(const UI& otherUI) = delete;
        UI& operator=(const UI& otherUI) = delete;

        void init(RHI::RHIDevice& device, const Platform::WindowManager& window);
        void newFrame();
        void draw(float deltaT);
        void renderUI(std::uint32_t framIndex);
    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl = nullptr;
    };
}
