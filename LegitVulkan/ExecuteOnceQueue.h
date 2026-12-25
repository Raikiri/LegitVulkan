namespace legit
{
  struct ExecuteOnceQueue
  {
    ExecuteOnceQueue(legit::Core *core)
    {
      this->core = core;
      command_buffer = std::move(core->AllocateCommandBuffers(1)[0]);
    }

    vk::CommandBuffer BeginCommandBuffer() const
    {
      auto buffer_begin_info = vk::CommandBufferBeginInfo()
        .setFlags(vk::CommandBufferUsageFlagBits::eOneTimeSubmit);
      command_buffer->begin(buffer_begin_info);
      return command_buffer.get();
    }

    void EndCommandBuffer() const
    {
      command_buffer->end();
      vk::PipelineStageFlags wait_stages[] = { vk::PipelineStageFlagBits::eAllCommands };

      auto submit_info = vk::SubmitInfo()
        .setWaitSemaphoreCount(0)
        .setPWaitDstStageMask(wait_stages)
        .setCommandBufferCount(1)
        .setPCommandBuffers(&command_buffer.get())
        .setSignalSemaphoreCount(0);

      core->GetGraphicsQueue().submit({ submit_info }, nullptr);
      core->GetGraphicsQueue().waitIdle();
    }
  private:
    legit::Core * core;
    vk::UniqueCommandBuffer command_buffer;
  };
}