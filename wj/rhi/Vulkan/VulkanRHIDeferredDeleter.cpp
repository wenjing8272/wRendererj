#include"VulkanRHIDeferredDeleter.h"

namespace RHI::Vulkan{
    VulkanRHIDeferredDeleter::~VulkanRHIDeferredDeleter()
    {

    }
    void VulkanRHIDeferredDeleter::push(std::uint64_t waitValue,std::function<void()> deleter)
    {
        std::lock_guard<std::mutex> guard{m_mutex};
        m_deferredDeletions.push_back({waitValue,deleter});
    }
    void VulkanRHIDeferredDeleter::deferredDeletion(VkDevice device,VkSemaphore semaphore)
    {
        std::uint64_t finishedValue{0};
        vkGetSemaphoreCounterValue(device, semaphore, &finishedValue);
        {
        std::lock_guard<std::mutex> guard{m_mutex};
        while(!m_deferredDeletions.empty() && m_deferredDeletions.front().wait <= finishedValue)
        {
            m_ready.push_back(std::move(m_deferredDeletions.front()));
            m_deferredDeletions.pop_front();
        }
    }

    for(auto& i:m_ready)
    {
        i.deleter();
    }
    m_ready.clear();
    }
    void VulkanRHIDeferredDeleter::flushAll()
    {
        for(auto& i:m_deferredDeletions)
        {
            i.deleter();
        }
        m_deferredDeletions.clear();
        m_ready.clear();
    }
}
