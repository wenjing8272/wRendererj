# 渲染架构思路：全局布局 + Bindless

## 为什么

逐 shader / 逐材质反射生成 layout，需要合并、去重、缓存、按名写入，复杂度高。
改为**所有 shader 共用一个 pipeline layout + bindless 资源表**后，材质只是 buffer 里的数据，
反射不再必须（只留作可选校验）。

## 布局

| 位置 | 内容 | 更新时机 |
|---|---|---|
| set 0 | `gFrame`：相机矩阵、时间 | 每帧，每个在途帧一份 |
| set 1（bindless） | `gTextures[]`、`gSamplers[]` | 加载/卸载时、启动时 |
| | `gMaterials`、`gInstances` | 改材质时、每帧 |
| push constant | 实例索引等，≤128B | 每个 draw |

图形和计算 pipeline 共用一个 layout；descriptor set 每帧只绑一次。
每种资源一个数组，各自分配索引。

## 索引链

```
push constant.instanceIndex
  → gInstances[i].materialIndex
    → gMaterials[m].baseColorTex / samplerIdx
      → gTextures[t].Sample(gSamplers[s], uv)
```

descriptor 只决定「数组第 N 个是谁」，参数值走 UpdateBuffer / memcpy。两者靠索引连接。

## 分层

- **Scene**：Transform、MeshInstance、Material，用句柄，不碰 GPU
- **Renderer**：每帧转成 FrameData / InstanceData / MaterialData 上传
- **RHI**：句柄 + CreateXxx + UpdateBuffer + GetShaderIndex，不含 Vulkan 类型
- **Vulkan 后端**：VkImage/VMA、bindless 注册、全局 layout、descriptor pool、延迟销毁

句柄槽位 = shader 索引，无需映射表；高位存代数检测「用了已销毁资源」；
销毁延迟 `FRAMES_IN_FLIGHT` 帧（复用现有 DeferredDeleter）。

## C++ 与 shader 一致

