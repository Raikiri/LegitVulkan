namespace legit
{
  //This follows the sync pattern described in https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html
  //acquireToSubmitSemaphore == acquire_semaphore
  //submitToPresentSemaphore == submit_semaphore
  struct PresentQueue
  {
    PresentQueue(legit::Core *core, legit::WindowDesc window_desc, glm::uvec2 default_size, uint32_t desired_images_count, vk::PresentModeKHR preferred_mode)
    {
      this->core = core;
      this->swapchain = core->CreateSwapchain(window_desc, default_size, desired_images_count, preferred_mode);

      for (size_t image_index = 0; image_index < swapchain->GetImagesCount(); image_index++)
      {
        auto swapchain_image_view = swapchain->GetImageView(image_index);
        SwapchainImageResources res;
        res.submit_to_present_semaphore = core->CreateVulkanSemaphore();
        res.image_view_proxy = core->GetRenderGraph()->AddExternalImageView(swapchain_image_view);
        swapchain_image_resources.emplace_back(std::move(res));
      }
      this->swapchain_rect = vk::Rect2D(vk::Offset2D(), swapchain->GetSize());
    }
    struct AcquiredSwapchainImage
    {
      legit::RenderGraph::ImageViewProxyId image_view_proxy_id;
      legit::ImageView *image_view;
      vk::Semaphore submit_to_present_semaphore;
    };
    AcquiredSwapchainImage AcquireImage(vk::Semaphore acquire_to_submit_sempahores)
    {
      assert(acquired_image_index == uint32_t(-1));
      this->acquired_image_index = swapchain->AcquireNextImage(acquire_to_submit_sempahores).value;
      AcquiredSwapchainImage acquired_image;
      acquired_image.image_view_proxy_id = swapchain_image_resources[acquired_image_index].image_view_proxy->Id();
      acquired_image.image_view = swapchain->GetImageView(acquired_image_index);
      acquired_image.submit_to_present_semaphore = swapchain_image_resources[acquired_image_index].submit_to_present_semaphore.get();
      return acquired_image;
    }
    void PresentAcquiredImage()
    {
      assert(acquired_image_index != uint32_t(-1));
      vk::SwapchainKHR swapchains[] = { swapchain->GetHandle() };
      vk::Semaphore wait_semaphores[] = { swapchain_image_resources[acquired_image_index].submit_to_present_semaphore.get() };
      auto present_info = vk::PresentInfoKHR()
        .setSwapchainCount(1)
        .setPSwapchains(swapchains)
        .setPImageIndices(&acquired_image_index)
        .setPResults(nullptr)
        .setWaitSemaphoreCount(1)
        .setPWaitSemaphores(wait_semaphores);
      auto res = core->GetPresentQueue().presentKHR(present_info);
      acquired_image_index = uint32_t(-1);
    }
    vk::Extent2D GetImageSize()
    {
      return swapchain->GetSize();
    }
  private:
    uint32_t acquired_image_index = uint32_t (-1);
    legit::Core *core;
    vk::Rect2D swapchain_rect;
    
    std::unique_ptr<legit::Swapchain> swapchain;

    struct SwapchainImageResources
    {
      vk::UniqueSemaphore submit_to_present_semaphore;
      RenderGraph::ImageViewProxyUnique image_view_proxy;
    };
    std::vector<SwapchainImageResources> swapchain_image_resources;
  };
  
  struct InFlightQueue
  {
    InFlightQueue(legit::Core *core, legit::WindowDesc window_desc, glm::uvec2 default_size, uint32_t in_flight_count, uint32_t desired_swapchain_image_count, vk::PresentModeKHR preferred_mode, bool wait_for_previous_frame = false)
    {
      this->core = core;
      this->memory_pool = std::make_unique<legit::ShaderMemoryPool>(core->GetDynamicMemoryAlignment());
      this->wait_for_previous_frame = wait_for_previous_frame;
      present_queue.reset(new PresentQueue(core, window_desc, default_size, desired_swapchain_image_count, preferred_mode));

      for (size_t frame_index = 0; frame_index < in_flight_count; frame_index++)
      {
        FrameResources frame;
        frame.submit_to_record_fence = core->CreateFence(true);
        frame.acquire_to_submit_semaphore = core->CreateVulkanSemaphore();
        if(wait_for_previous_frame)
          frame.this_to_next_frame_semaphore = core->CreateVulkanSemaphore();

        frame.command_buffer = std::move(core->AllocateCommandBuffers(1)[0]);
        core->SetObjectDebugName(frame.command_buffer.get(), std::string("Frame") + std::to_string(frame_index) + " command buffer");
        frame.shader_memory_buffer = std::unique_ptr<legit::Buffer>(new legit::Buffer(core->GetPhysicalDevice(), core->GetLogicalDevice(), 100000000, vk::BufferUsageFlagBits::eUniformBuffer, vk::MemoryPropertyFlagBits::eHostCoherent));
        frame.gpu_profiler = std::unique_ptr<legit::GpuProfiler>(new legit::GpuProfiler(core->GetPhysicalDevice(), core->GetLogicalDevice(), 4096));
        frames.push_back(std::move(frame));
      }

      frame_index = 0;
    }
    vk::Extent2D GetImageSize()
    {
      return present_queue->GetImageSize();
    }
    size_t GetInFlightFramesCount()
    {
      return frames.size();
    }
    struct FrameInfo
    {
      legit::ShaderMemoryPool *memory_pool;
      size_t frame_index;
      legit::RenderGraph::ImageViewProxyId swapchain_image_view_proxy_id;
      legit::ImageView *swapchain_image_view;
    };

    FrameInfo BeginFrame()
    {
      this->profiler_frame_id = cpu_profiler.StartFrame();

      auto &curr_frame = frames[frame_index];
      {
        auto fence_task = cpu_profiler.StartScopedTask("WaitForFence", legit::Colors::pomegranate);
        core->WaitForFence(curr_frame.submit_to_record_fence.get());
        core->ResetFence(curr_frame.submit_to_record_fence.get());
      }

      {
        auto image_acquire_task = cpu_profiler.StartScopedTask("ImageAcquire", legit::Colors::emerald);
        this->acquired_swapchain_image = present_queue->AcquireImage(curr_frame.acquire_to_submit_semaphore.get());
      }

      {
        auto gpu_gathering_task = cpu_profiler.StartScopedTask("GpuPrfGathering", legit::Colors::amethyst);
        curr_frame.gpu_profiler->GatherTimestamps();
      }

      curr_frame.transient_command_pool.reset();
      auto command_pool_info = vk::CommandPoolCreateInfo()
        .setFlags(vk::CommandPoolCreateFlagBits::eResetCommandBuffer | vk::CommandPoolCreateFlagBits::eTransient)
        .setQueueFamilyIndex(core->GetQueueFamilyIndices().graphics_family_index);
      curr_frame.transient_command_pool = core->GetLogicalDevice().createCommandPoolUnique(command_pool_info);
      
      core->GetRenderGraph()->AddPass(legit::RenderGraph::FrameSyncBeginPassDesc());

      memory_pool->MapBuffer(curr_frame.shader_memory_buffer.get());

      FrameInfo frame_info;
      frame_info.memory_pool = memory_pool.get();
      frame_info.frame_index = frame_index;
      frame_info.swapchain_image_view_proxy_id = acquired_swapchain_image.image_view_proxy_id;
      frame_info.swapchain_image_view = acquired_swapchain_image.image_view;

      return frame_info;
    }
    void EndFrame()
    {
      const auto &curr_frame = frames[frame_index];

      core->GetRenderGraph()->AddImagePresent(acquired_swapchain_image.image_view_proxy_id);
      core->GetRenderGraph()->AddPass(legit::RenderGraph::FrameSyncEndPassDesc());

      auto buffer_begin_info = vk::CommandBufferBeginInfo()
        .setFlags(vk::CommandBufferUsageFlagBits::eSimultaneousUse);
      curr_frame.command_buffer->begin(buffer_begin_info);
      {
        auto gpu_frame = curr_frame.gpu_profiler->StartScopedFrame(curr_frame.command_buffer.get());
        core->GetRenderGraph()->Execute(core->GetLogicalDevice(), curr_frame.transient_command_pool.get(), core->GetDescriptorSetCache(), memory_pool.get(), curr_frame.command_buffer.get(), &cpu_profiler, curr_frame.gpu_profiler.get());
      }
      curr_frame.command_buffer->end();

      memory_pool->UnmapBuffer();

      {
        auto present_task = cpu_profiler.StartScopedTask("Submit", legit::Colors::amethyst);
        std::vector<vk::Semaphore> wait_semaphores = { curr_frame.acquire_to_submit_semaphore.get() };
        std::vector<vk::PipelineStageFlags> wait_stages = { vk::PipelineStageFlagBits::eColorAttachmentOutput };
        std::vector<vk::Semaphore> signal_semaphores = { acquired_swapchain_image.submit_to_present_semaphore };

        if (this->wait_for_previous_frame)
        {
          if (previous_frame_index != size_t(-1))
          {
            const auto& prev_frame = frames[previous_frame_index];
            wait_semaphores.push_back(prev_frame.this_to_next_frame_semaphore.get());
            wait_stages.push_back(vk::PipelineStageFlagBits::eAllCommands);
          }
          signal_semaphores.push_back(curr_frame.this_to_next_frame_semaphore.get());
        }


        auto submit_info = vk::SubmitInfo()
          .setWaitSemaphores(wait_semaphores)
          .setWaitDstStageMask(wait_stages)
          .setCommandBuffers({ curr_frame.command_buffer.get() })
          .setSignalSemaphores(signal_semaphores);

        core->GetGraphicsQueue().submit({ submit_info }, curr_frame.submit_to_record_fence.get());
      }

      {
        auto present_task = cpu_profiler.StartScopedTask("Present", legit::Colors::alizarin);
        present_queue->PresentAcquiredImage();
      }
      previous_frame_index = frame_index;
      frame_index = (frame_index + 1) % frames.size();

      cpu_profiler.EndFrame(profiler_frame_id);
      last_frame_cpu_profiler_tasks = cpu_profiler.GetProfilerTasks();
    }
    const std::vector<legit::ProfilerTask> &GetLastFrameCpuProfilerData()
    {
      return last_frame_cpu_profiler_tasks;
    }
    const std::vector<legit::ProfilerTask> &GetLastFrameGpuProfilerData()
    {
      return frames[frame_index].gpu_profiler->GetProfilerTasks();
    }
    CpuProfiler &GetCpuProfiler()
    {
      return cpu_profiler;
    }
  private:
    std::unique_ptr<legit::ShaderMemoryPool> memory_pool;
    std::unique_ptr<PresentQueue> present_queue;
    bool wait_for_previous_frame = false;

    std::map<legit::ImageView *, legit::RenderGraph::ImageViewProxyUnique> swapchain_image_view_proxies;

    struct FrameResources
    {
      vk::UniqueSemaphore this_to_next_frame_semaphore;
      vk::UniqueSemaphore acquire_to_submit_semaphore;
      vk::UniqueFence submit_to_record_fence;

      vk::UniqueCommandBuffer command_buffer;
      vk::UniqueCommandPool transient_command_pool;
      std::unique_ptr<legit::Buffer> shader_memory_buffer;
      std::unique_ptr<legit::GpuProfiler> gpu_profiler;
    };
    std::vector<FrameResources> frames;
    size_t frame_index = 0;
    size_t previous_frame_index = size_t(-1);

    legit::Core *core;
    PresentQueue::AcquiredSwapchainImage acquired_swapchain_image;
    legit::CpuProfiler cpu_profiler;
    std::vector<legit::ProfilerTask> last_frame_cpu_profiler_tasks;

    size_t profiler_frame_id;
  };
}