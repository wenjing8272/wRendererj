## 渲染系统
    using PassID = std::uint32_t;    

    class RenderPass {
    public:
        virtual ~RenderPass() = default;
        PassID id() const { return m_id; }
        const std::vector<PassID>& dependsOn() const { return m_deps; }
        virtual void execute(FrameContext& ctx) = 0;   // 只 record
    protected:
        PassID m_id;
        std::vector<PassID> m_deps; // 记录依赖的Pass
    };

    struct FrameContext {             // 每一帧的上下文，CommandList，帧号，以及渲染数据引用，相机数据引用，遍历得到的drawList
        RHI::RHICommandList& cmd;
        std::uint32_t frameIndex;
        const RenderScene& scene;
        const CameraDesc& camera;
        const DrawList& draws;
    };

## 帧图
    Pass DAG
    - 拓扑排序，同层按声明顺序，检测是否存在环（存在就报错）
    - 结果缓存，拓扑变化才重编译
    - 末尾加虚拟 Present/BackBuffer 终点节点

    资源驱动
    enum class Usage { Read, Write, ReadWrite };
    struct PassIO { RHI::TextureHandle tex; Usage usage; };
    - Pass 声明输入输出，图从读写推导依赖边
    - 每个资源记录 currentState（layout + last writer/readers）
    - 编译产物：执行顺序列表 + barrier 列表

## 资源状态与 barrier
    - 图负责所有 layout transition
    - 交换链首 Pass：PRESENT_SRC → COLOR_ATTACHMENT
    - 共享深度：首 Pass UNDEFINED → DEPTH；后续 DEPTH → DEPTH
    - 帧末：COLOR → PRESENT_SRC

## 剔除
    - 位置：渲染，按 CameraDesc 逐视图
    - 输入：RenderScene 的 AABB + 世界矩阵
    - 输出：DrawList；不写回场景

## 管线与描述符

    - 管线格式从 RHIDevice::getBackBufferFormat() 取
    - 固定frame，bindless

## RHI的后端实现会暴露Vulkan的一些字段给UI层
    - Render里面每帧在调用每个Pass之后在endRendering之前调用renderImgui，将UI界面渲染在场景之前（在初始化Imgui的的时候需要配置深度格式）
    - RHI在底层初始化Imgui需要的Vulkan参数，并且提供销毁接口，
      提供newFrameImgui去，配置这一帧需要渲染的UI状态，以及渲染接口（传入frame index）