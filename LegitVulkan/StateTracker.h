namespace legit
{
  
  struct StateTracker
  {
    struct ImageSubresource
    {
      const legit::ImageData *image_data;
      uint32_t mip_level;
      uint32_t array_layer;
      bool operator < (const ImageSubresource &other) const
      {
        return std::tie(image_data, mip_level, array_layer) < std::tie(other.image_data, other.mip_level, other.array_layer);
      }
    };
    
    struct ImageBarrier
    {
      vk::ImageMemoryBarrier image_memory_barrier;
      vk::PipelineStageFlags src_stage;
      vk::PipelineStageFlags dst_stage;
    };
    static std::optional<ImageBarrier> CreateImageBarrierIfNeeded(
      const legit::ImageData *image_data,
      vk::ImageSubresourceRange range,
      ImageUsageTypes src_usage_type,
      ImageUsageTypes dst_usage_type)
    {
      if (
        IsImageBarrierNeeded(src_usage_type, dst_usage_type) &&
        //srcUsageType != ImageUsageTypes::ColorAttachment && //this is done automatically when constructing render pass
        //srcUsageType != ImageUsageTypes::DepthAttachment &&
        range.layerCount > 0 &&
        range.levelCount > 0) //this is done automatically when constructing render pass
      {
        auto src_image_access_pattern = GetSrcImageAccessPattern(src_usage_type);
        auto dst_image_access_pattern = GetDstImageAccessPattern(dst_usage_type);
        auto image_barrier = vk::ImageMemoryBarrier()
          .setSrcAccessMask(src_image_access_pattern.access_mask)
          .setOldLayout(src_image_access_pattern.layout)
          .setDstAccessMask(dst_image_access_pattern.access_mask)
          .setNewLayout(dst_image_access_pattern.layout)
          .setSubresourceRange(range)
          .setImage(image_data->GetHandle());

        if (src_image_access_pattern.queue_family_type == dst_image_access_pattern.queue_family_type)
        {
          image_barrier
            .setSrcQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
            .setDstQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED);
        }
        else
        {
          image_barrier
            .setSrcQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
            .setDstQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED);
          /*imageBarrier
            .setSrcQueueFamilyIndex(srcImageAccessPattern.queueFamilyIndex)
            .setDstQueueFamilyIndex(dstImageAccessPattern.queueFamilyIndex);*/
        }
        ImageBarrier barrier;
        barrier.src_stage = src_image_access_pattern.stage;
        barrier.dst_stage = dst_image_access_pattern.stage;
        barrier.image_memory_barrier = image_barrier;
        return barrier;
      }
      return {};
    }
    
    legit::ImageUsageTypes TransitionImageSubresource(ImageSubresource img_subresource, ImageUsageTypes new_usage_type)
    {
      auto it = img_subresource_to_curr_usage.find(img_subresource);
      if(it != img_subresource_to_curr_usage.end())
      {
        auto last_usage = it->second;
        it->second = new_usage_type;
        return last_usage;
      }
      
      // VUID-VkImageMemoryBarrier-oldLayout-01197
      // If srcQueueFamilyIndex and dstQueueFamilyIndex define a queue family ownership transfer or oldLayout and newLayout define an image layout transition,
      // oldLayout must be VK_IMAGE_LAYOUT_UNDEFINED or the current layout of the image subresources affected by the barrier


      auto base_usage = img_subresource.image_data->GetSubresourceBaseUsageType(img_subresource.mip_level, img_subresource.array_layer);
      img_subresource_to_curr_usage[img_subresource] = new_usage_type;
      return base_usage;
    }
    
    std::vector<ImageBarrier> TransitionImageAndCreateBarriers(const legit::ImageView *image_view, ImageUsageTypes dst_usage_type)
    {
      auto range = vk::ImageSubresourceRange()
        .setAspectMask(image_view->GetImageData()->GetAspectFlags());
      const legit::ImageData *image_data = image_view->GetImageData();
      std::vector<ImageBarrier> barriers;
      
      for (uint32_t array_layer = image_view->GetBaseArrayLayer(); array_layer < image_view->GetBaseArrayLayer() + image_view->GetArrayLayersCount(); array_layer++)
      {
        range
          .setBaseArrayLayer(array_layer)
          .setLayerCount(1)
          .setBaseMipLevel(image_view->GetBaseMipLevel())
          .setLevelCount(0);
        ImageUsageTypes prev_subresource_usage_type = ImageUsageTypes::None;

        for (uint32_t mip_level = image_view->GetBaseMipLevel(); mip_level < image_view->GetBaseMipLevel() + image_view->GetMipLevelsCount(); mip_level++)
        {
          auto last_usage_type = TransitionImageSubresource({image_view->GetImageData(), mip_level, array_layer}, dst_usage_type);
          if (prev_subresource_usage_type != last_usage_type)
          {
            if(auto maybe_barrier = CreateImageBarrierIfNeeded(image_view->GetImageData(), range, prev_subresource_usage_type, dst_usage_type))
            {
              barriers.push_back(*maybe_barrier);
            }
            range
              .setBaseMipLevel(mip_level)
              .setLevelCount(0);
            prev_subresource_usage_type = last_usage_type;
          }
          range.levelCount++;
        }
        if(auto maybe_barrier = CreateImageBarrierIfNeeded(image_view->GetImageData(), range, prev_subresource_usage_type, dst_usage_type))
        {
          barriers.push_back(*maybe_barrier);
        }
      }
      
      return barriers;
    }
    
    struct BufferBarrier
    {
      vk::BufferMemoryBarrier buffer_memory_barrier;
      vk::PipelineStageFlags src_stage;
      vk::PipelineStageFlags dst_stage;
    };
    
    static std::optional<BufferBarrier> CreateBufferBufferBarrierIfNeeded(const legit::Buffer *buffer, BufferUsageTypes src_usage_type, BufferUsageTypes dst_usage_type)
    {
      if (IsBufferBarrierNeeded(src_usage_type, dst_usage_type))
      {
        auto src_buffer_access_pattern = GetSrcBufferAccessPattern(src_usage_type);
        auto dst_buffer_access_pattern = GetDstBufferAccessPattern(dst_usage_type);
        auto buffer_barrier = vk::BufferMemoryBarrier()
          .setSrcAccessMask(src_buffer_access_pattern.access_mask)
          .setOffset(0)
          .setSize(VK_WHOLE_SIZE)
          .setDstAccessMask(dst_buffer_access_pattern.access_mask)
          .setBuffer(buffer->GetHandle());

        if (src_buffer_access_pattern.queue_family_type == dst_buffer_access_pattern.queue_family_type)
        {
          buffer_barrier
            .setSrcQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
            .setDstQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED);
        }
        else
        {
          buffer_barrier
            .setSrcQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
            .setDstQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED);
          /*imageBarrier
          .setSrcQueueFamilyIndex(srcImageAccessPattern.queueFamilyIndex)
          .setDstQueueFamilyIndex(dstImageAccessPattern.queueFamilyIndex);*/
        }
        BufferBarrier barrier;
        barrier.src_stage = src_buffer_access_pattern.stage;
        barrier.dst_stage = dst_buffer_access_pattern.stage;
        barrier.buffer_memory_barrier = buffer_barrier;
        return barrier;
      }
      return {};
    }
    
    legit::BufferUsageTypes TransitionBuffer(const legit::Buffer *buffer, BufferUsageTypes new_usage_type)
    {
      auto it = buffer_to_curr_usage.find(buffer);
      if(it != buffer_to_curr_usage.end())
      {
        auto last_usage = it->second;
        it->second = new_usage_type;
        return last_usage;
      }
      auto base_usage = BufferUsageTypes::None;
      buffer_to_curr_usage[buffer] = new_usage_type;
      return base_usage;
    }

    std::vector<BufferBarrier> TransitionBufferAndCreateBarriers(const legit::Buffer *buffer, BufferUsageTypes dst_usage_type)
    {
      auto last_usage_type = TransitionBuffer(buffer, dst_usage_type);
      std::vector<BufferBarrier> buffer_barriers;
      if(auto maybe_barrier = CreateBufferBufferBarrierIfNeeded(buffer, last_usage_type, dst_usage_type))
      {
        buffer_barriers.push_back(*maybe_barrier);
      }
      return buffer_barriers;
    }

    
    std::map<ImageSubresource, legit::ImageUsageTypes> img_subresource_to_curr_usage;
    std::map<const legit::Buffer*, legit::BufferUsageTypes> buffer_to_curr_usage;
  };
}