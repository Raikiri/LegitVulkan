namespace legit
{
  class StagedBuffer
  {
  public:
    StagedBuffer(vk::PhysicalDevice physical_device, vk::Device logical_device, vk::DeviceSize size, vk::BufferUsageFlags buffer_usage)
    {
      this->size = size;
      staging_buffer = std::unique_ptr<legit::Buffer>(new legit::Buffer(physical_device, logical_device, size, vk::BufferUsageFlagBits::eTransferSrc, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent));
      device_local_buffer = std::unique_ptr<legit::Buffer>(new legit::Buffer(physical_device, logical_device, size, buffer_usage | vk::BufferUsageFlagBits::eTransferDst, vk::MemoryPropertyFlagBits::eDeviceLocal));
    }
    void *Map()
    {
      return staging_buffer->Map();
    }
    void Unmap(vk::CommandBuffer command_buffer)
    {
      staging_buffer->Unmap();
      
      auto copy_region = vk::BufferCopy()
        .setSrcOffset(0)
        .setDstOffset(0)
        .setSize(size);
      command_buffer.copyBuffer(staging_buffer->GetHandle(), device_local_buffer->GetHandle(), { copy_region });
    }
    vk::Buffer GetBuffer()
    {
      return device_local_buffer->GetHandle();
    }
    legit::Buffer *GetDeviceLocalBuffer()
    {
      return device_local_buffer.get();
    }
  private:
    std::unique_ptr<legit::Buffer> staging_buffer;
    std::unique_ptr<legit::Buffer> device_local_buffer;
    vk::DeviceSize size;
  };

  static void LoadBufferData(legit::Core *core, const void *buffer_data, size_t buffer_size, legit::Buffer *dst_buffer)
  {
    auto staging_buffer = std::unique_ptr<legit::Buffer>(new legit::Buffer(core->GetPhysicalDevice(), core->GetLogicalDevice(), buffer_size, vk::BufferUsageFlagBits::eTransferSrc, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent));

    void *buffer_mapped_data = staging_buffer->Map();
    memcpy(buffer_mapped_data, buffer_data, buffer_size);
    staging_buffer->Unmap();

    auto copy_region = vk::BufferCopy()
      .setSrcOffset(0)
      .setDstOffset(0)
      .setSize(buffer_size);

    legit::ExecuteOnceQueue transfer_queue(core);
    auto transfer_command_buffer = transfer_queue.BeginCommandBuffer();
    {
      transfer_command_buffer.copyBuffer(staging_buffer->GetHandle(), dst_buffer->GetHandle(), { copy_region });
    }
    transfer_queue.EndCommandBuffer();
  }


  /*class StagedImage
  {
  public:
    StagedImage(vk::PhysicalDevice physicalDevice, vk::Device logicalDevice, glm::uvec2 size, uint32_t mipsCount, uint32_t arrayLayersCount)
    {
      this->core = core;
      this->memorySize = size.x * size.y * 4; //4bpp
      this->imageSize = size;

      stagingBuffer = std::unique_ptr<legit::Buffer>(new legit::Buffer(physicalDevice, logicalDevice, memorySize, vk::BufferUsageFlagBits::eTransferSrc, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent));
      deviceLocalImage = std::unique_ptr<legit::Image>(new legit::Image(physicalDevice, logicalDevice, vk::ImageType::e2D, glm::uvec3(size.x, size.y, 1), mipsCount, arrayLayersCount, vk::Format::eR8G8B8A8Unorm, vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled));
    }
    void *Map()
    {
      return stagingBuffer->Map();
    }
    void Unmap(vk::CommandBuffer commandBuffer)
    {
      stagingBuffer->Unmap();

      auto imageSubresource = vk::ImageSubresourceLayers()
        .setAspectMask(vk::ImageAspectFlagBits::eColor)
        .setMipLevel(0)
        .setBaseArrayLayer(0)
        .setLayerCount(1);

      auto copyRegion = vk::BufferImageCopy()
        .setBufferOffset(0)
        .setBufferRowLength(0)
        .setBufferImageHeight(0)
        .setImageSubresource(imageSubresource)
        .setImageOffset(vk::Offset3D(0, 0, 0))
        .setImageExtent(vk::Extent3D(imageSize.x, imageSize.y, 1));

      deviceLocalImage->GetData()->TransitionLayout(vk::ImageLayout::eTransferDstOptimal, commandBuffer);
      commandBuffer.copyBufferToImage(stagingBuffer->GetHandle(), deviceLocalImage->GetData()->GetHandle(), vk::ImageLayout::eTransferDstOptimal, { copyRegion });
      deviceLocalImage->GetData()->TransitionLayout(vk::ImageLayout::eShaderReadOnlyOptimal, commandBuffer);
    }
    vk::Image GetImage()
    {
      return deviceLocalImage->GetData()->GetHandle();
    }
  private:
    std::unique_ptr<legit::Buffer> stagingBuffer;
    std::unique_ptr<legit::Image> deviceLocalImage;
    glm::uvec2 imageSize;
    vk::DeviceSize memorySize;
    legit::Core *core;
  };*/
}