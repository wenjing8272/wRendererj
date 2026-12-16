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

        // Scope the lock so it is released before running the destroy callbacks: destroying an object
        // may push its resources back into the deferred deletion queue from its destructor, causing deadlock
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

    // Flush all resources still in the queue at shutdown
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
