#pragma once
#include<deque>
#include<mutex>
#include<functional>
#include<cstdint>
#include<vector>

#include<vulkan/vulkan.h>

namespace RHI::Vulkan{
    class VulkanRHIDeferredDeleter
    {
    public:
        VulkanRHIDeferredDeleter() = default;
        ~VulkanRHIDeferredDeleter();
        VulkanRHIDeferredDeleter(const VulkanRHIDeferredDeleter& otherDeleter) = delete;
        VulkanRHIDeferredDeleter& operator=(const VulkanRHIDeferredDeleter& otherDeleter) = delete;

        //Add the appropriate resource release timing and lambda deleters to the delayed deletion queue
        void push(std::uint64_t waitValue,std::function<void()> deleter);

        void deferredDeletion(VkDevice device,VkSemaphore semaphore);

        void flushAll();
    private:
        struct Entry{
            std::uint64_t wait{0};
            std::function<void()>deleter;
        };
        std::deque<Entry> m_deferredDeletions;
        std::mutex m_mutex{};
        std::vector<Entry> m_ready;
    };
}
