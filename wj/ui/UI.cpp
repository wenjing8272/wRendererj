#include"UI.h"
#include"RHIDevice.h"
#include"RHIDebugUI.h"
#include"imgui.h"
#include"imgui_impl_glfw.h"
#include"WindowManager.h"
#include"Logger.h"

#include<array>

namespace UI{
    struct UI::Impl
    {
        explicit Impl() = default;
        ~Impl();

        bool isInitImgui = false;

        RHI::RHIDevice* device = nullptr;
        const Platform::WindowManager* window = nullptr;

        bool showStats = true;
        bool showInspector = true;
        bool showStatusBar = true;

        float smoothDt = 0.0f;
        std::array<float, 120> frameHistory{};
        int historyCount = 0;
        int historyOffset = 0;
    };
    UI::Impl::~Impl()
    {

    }

    UI::UI():m_impl(std::make_unique<Impl>())
    {
        WJ_LOG_INFO("create UI");

    }   
    void UI::init(RHI::RHIDevice& device, const Platform::WindowManager& window)
    {
        if (m_impl->isInitImgui)return;
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.Fonts->AddFontFromFileTTF("C:/Windows/Fonts/msyh.ttc", 26.0f);
        ImGuiStyle& s = ImGui::GetStyle();
        s.WindowRounding = 2.0f;
        s.FrameRounding = 2.0f;
        s.GrabRounding = 2.0f;
        s.TabRounding = 2.0f;
        s.ScrollbarRounding = 2.0f;
        s.WindowBorderSize = 1.0f;
        s.FrameBorderSize = 1.0f;
        s.WindowPadding = ImVec2(10, 8);
        s.FramePadding = ImVec2(8, 4);
        s.ItemSpacing = ImVec2(8, 6);

        auto C = [](int r, int g, int b, float a = 1.0f) { return ImVec4(r / 255.f, g / 255.f, b / 255.f, a); };
        ImVec4* c = s.Colors;
        c[ImGuiCol_WindowBg] = C(0x0C, 0x0C, 0x0C, 0.70f);
        c[ImGuiCol_ChildBg] = C(0x12, 0x12, 0x12);
        c[ImGuiCol_PopupBg] = C(0x10, 0x10, 0x10, 0.96f);
        c[ImGuiCol_Border] = C(0x2A, 0x2A, 0x2A);
        c[ImGuiCol_FrameBg] = C(0x1A, 0x1A, 0x1A);
        c[ImGuiCol_FrameBgHovered] = C(0x24, 0x24, 0x24);
        c[ImGuiCol_FrameBgActive] = C(0x2E, 0x2E, 0x2E);
        c[ImGuiCol_TitleBg] = C(0x0C, 0x0C, 0x0C);
        c[ImGuiCol_TitleBgActive] = C(0x16, 0x16, 0x16);
        c[ImGuiCol_Text] = C(0xE6, 0xE6, 0xE6);
        c[ImGuiCol_TextDisabled] = C(0x6E, 0x6E, 0x6E);
        c[ImGuiCol_Button] = C(0x1E, 0x1E, 0x1E);
        c[ImGuiCol_ButtonHovered] = C(0x6C, 0xB6, 0xFF, 0.35f);
        c[ImGuiCol_ButtonActive] = C(0x6C, 0xB6, 0xFF, 0.60f);
        c[ImGuiCol_Header] = C(0x6C, 0xB6, 0xFF, 0.25f);
        c[ImGuiCol_HeaderHovered] = C(0x6C, 0xB6, 0xFF, 0.35f);
        c[ImGuiCol_HeaderActive] = C(0x6C, 0xB6, 0xFF, 0.50f);
        c[ImGuiCol_CheckMark] = C(0x7E, 0xE7, 0x87);
        c[ImGuiCol_SliderGrab] = C(0x6C, 0xB6, 0xFF);
        c[ImGuiCol_SliderGrabActive] = C(0xD2, 0xA8, 0xFF);
        c[ImGuiCol_Separator] = C(0x2A, 0x2A, 0x2A);
        c[ImGuiCol_ScrollbarBg] = C(0x0C, 0x0C, 0x0C, 0.0f);
        c[ImGuiCol_ScrollbarGrab] = C(0x33, 0x33, 0x33);
        c[ImGuiCol_Tab] = C(0x14, 0x14, 0x14);
        c[ImGuiCol_TabHovered] = C(0x6C, 0xB6, 0xFF, 0.30f);
        c[ImGuiCol_TabSelected] = C(0x1E, 0x1E, 0x1E);
        c[ImGuiCol_PlotLines] = C(0x7E, 0xE7, 0x87);
        c[ImGuiCol_PlotHistogram] = C(0x6C, 0xB6, 0xFF);
        c[ImGuiCol_TextSelectedBg] = C(0x6C, 0xB6, 0xFF, 0.35f);

        // The swapchain view is _SRGB, so the hardware encodes our output to sRGB.
        // ImGui's palette is already authored in sRGB -> linearize it to avoid a
        // double encode (which would wash the UI out).
        for (ImVec4& color : ImGui::GetStyle().Colors)
        {
            color.x = std::pow(color.x, 2.2f);
            color.y = std::pow(color.y, 2.2f);
            color.z = std::pow(color.z, 2.2f);
        }

        if (!ImGui_ImplGlfw_InitForVulkan(window.getGLFWWindow(), true))
            WJ_LOG_FATAL("ImGui_ImplGlfw_InitForVulkan failed");

        m_impl->device = &device;
        m_impl->window = &window;
        device.getDebugUI().initImgui();

        m_impl->isInitImgui = true;
    }

    void UI::newFrame()
    {
        m_impl->device->getDebugUI().newFrameImgui();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
    }

    void UI::draw(float deltaT)
    {
        if (!m_impl->isInitImgui)return;
        auto& impl = *m_impl;
        impl.smoothDt = impl.smoothDt <= 0.0f ? deltaT : impl.smoothDt * 0.9f + deltaT * 0.1f;
        const float fps = 1.0f / impl.smoothDt;
        const float frameMs = impl.smoothDt * 1000.0f;

        const int historySize = static_cast<int>(impl.frameHistory.size());
        impl.frameHistory[impl.historyOffset] = frameMs;
        impl.historyOffset = (impl.historyOffset + 1) % historySize;
        if (impl.historyCount < historySize)
        {
            ++impl.historyCount;
        }
        const int oldest = (impl.historyOffset - impl.historyCount + historySize) % historySize;

        if (ImGui::BeginMainMenuBar())
        {
            if (ImGui::BeginMenu("View"))
            {
                ImGui::MenuItem("Stats HUD", nullptr, &impl.showStats);
                ImGui::MenuItem("Inspector", nullptr, &impl.showInspector);
                ImGui::MenuItem("Status Bar", nullptr, &impl.showStatusBar);
                ImGui::EndMenu();
            }
            ImGui::EndMainMenuBar();
        }

        const ImGuiViewport* vp = ImGui::GetMainViewport();
        const float statusHeight = 26.0f;

        if (impl.showStats)
        {
            ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + 12.0f, vp->WorkPos.y + 12.0f), ImGuiCond_Always);
            ImGui::Begin("##stats", nullptr,
                ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs |
                ImGuiWindowFlags_NoSavedSettings);
            ImGui::Text("FPS %.1f  |  %.2f ms", fps, frameMs);
            ImGui::End();
        }

        if (impl.showInspector)
        {
            const float inspectorWidth = 320.0f;
            const float height = vp->WorkSize.y - (impl.showStatusBar ? statusHeight : 0.0f);
            ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + vp->WorkSize.x - inspectorWidth, vp->WorkPos.y), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(inspectorWidth, height), ImGuiCond_Always);
            ImGui::Begin("Inspector", nullptr,
                ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);

            if (ImGui::CollapsingHeader("Frame", ImGuiTreeNodeFlags_DefaultOpen))
            {
                ImGui::PlotLines("Frame ms", impl.frameHistory.data(), impl.historyCount, oldest,
                    nullptr, 0.0f, 33.0f, ImVec2(0, 60));
                ImGui::Text("FPS    %.1f", fps);
                ImGui::Text("Frame  %.2f ms", frameMs);
            }
            if (ImGui::CollapsingHeader("Window", ImGuiTreeNodeFlags_DefaultOpen))
            {
                const auto size = impl.window->getFramebufferSize();
                ImGui::Text("Framebuffer  %u x %u",
                    static_cast<unsigned>(size.width), static_cast<unsigned>(size.height));
            }
            ImGui::End();
        }

        if (impl.showStatusBar)
        {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 4.0f));
            ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x, vp->WorkPos.y + vp->WorkSize.y - statusHeight), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(vp->WorkSize.x, statusHeight), ImGuiCond_Always);
            ImGui::Begin("##statusbar", nullptr,
                ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings |
                ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollbar);
            ImGui::Text("wRendererj  |  Vulkan 1.3  |  FPS %.1f  |  %.2f ms", fps, frameMs);
            ImGui::End();
            ImGui::PopStyleVar();
        }
    }
    void UI::renderUI(std::uint32_t frameIndex)
    {
        if (!m_impl->isInitImgui)return;
        m_impl->device->getDebugUI().renderImgui(frameIndex);
    }
    UI::~UI()
    {
        WJ_LOG_INFO("dwstroy UI");
        if (!m_impl->isInitImgui)return;
        m_impl->device->getDebugUI().shutDownImgui();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        m_impl->isInitImgui = false;
    }
}
