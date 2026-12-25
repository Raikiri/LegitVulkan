namespace legit
{
  static bool IsDepthFormat(vk::Format format)
  {
    return (format >= vk::Format::eD16Unorm && format < vk::Format::eD32SfloatS8Uint);
  }

  static vk::ImageUsageFlags GetGeneralUsageFlags(vk::Format format)
  {
    vk::ImageUsageFlags usage_flags = vk::ImageUsageFlagBits::eSampled;
    if (IsDepthFormat(format))
    {
      usage_flags |= vk::ImageUsageFlagBits::eDepthStencilAttachment | vk::ImageUsageFlagBits::eSampled;
    }
    else
    {
      usage_flags |= vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled;
    }
    return usage_flags;
  }
  static const vk::ImageUsageFlags color_image_usage = vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled;
  static const vk::ImageUsageFlags depth_image_usage = vk::ImageUsageFlagBits::eDepthStencilAttachment | vk::ImageUsageFlagBits::eSampled;

  class Swapchain;
  class RenderTarget;
  class Image;

  struct ImageSubresourceRange
  {
    bool Contains(const ImageSubresourceRange &other)
    {
      return base_mip_level <= other.base_mip_level && base_array_layer <= other.base_array_layer && mips_count >= other.mips_count && array_layers_count >= other.array_layers_count;
    }

    bool operator < (const ImageSubresourceRange &other) const
    {
      return std::tie(base_mip_level, mips_count, base_array_layer, array_layers_count) < std::tie(other.base_mip_level, other.mips_count, other.base_array_layer, other.array_layers_count);
    }
    uint32_t base_mip_level;
    uint32_t mips_count;
    uint32_t base_array_layer;
    uint32_t array_layers_count;
  };

  class ImageData
  {
  public:
    vk::Image GetHandle() const
    {
      return image_handle;
    }
    vk::Format GetFormat() const
    {
      return format;
    }
    vk::ImageType GetType() const
    {
      return image_type;
    }
    glm::uvec3 GetMipSize(uint32_t mip_level) const
    {
      return mip_infos[mip_level].size;
    }
    vk::ImageAspectFlags GetAspectFlags() const
    {
      return aspect_flags;
    }
    uint32_t GetArrayLayersCount() const
    {
      return array_layers_count;
    }
    uint32_t GetMipsCount() const
    {
      return mips_count;
    }
    ImageUsageTypes GetSubresourceBaseUsageType(uint32_t mip_level, uint32_t array_layer) const
    {
      return mip_infos[mip_level].layer_infos[array_layer].base_usage_type;
    }
    bool operator <(const ImageData &other) const
    {
      return std::tie(image_handle) < std::tie(other.image_handle);
    }

  private:
    ImageData(vk::Image image_handle, vk::ImageType image_type, glm::uvec3 size, uint32_t mips_count, uint32_t array_layers_count, vk::Format format, legit::ImageUsageTypes base_usage_type)
    {
      this->image_handle = image_handle;
      this->format = format;
      this->mips_count = mips_count;
      this->array_layers_count = array_layers_count;
      this->image_type = image_type;

      glm::uvec3 curr_size = size;

      for (size_t mip_level = 0; mip_level < mips_count; mip_level++)
      {
        MipInfo mip_info;
        assert(curr_size.x > 0 && curr_size.y > 0 && curr_size.z > 0);
        mip_info.size = curr_size;
        if(curr_size.x > 1)
          curr_size.x /= 2;
        if ((image_type == vk::ImageType::e2D || image_type == vk::ImageType::e3D) && curr_size.y > 1)
          curr_size.y /= 2;
        if ((image_type == vk::ImageType::e3D) && curr_size.z > 1)
          curr_size.z /= 2;

        mip_info.layer_infos.resize(array_layers_count);
        for (size_t layer_index = 0; layer_index < array_layers_count; layer_index++)
        {
          mip_info.layer_infos[layer_index].base_usage_type = base_usage_type;
        }
        mip_infos.push_back(mip_info);
      }
      if (legit::IsDepthFormat(format))
        this->aspect_flags = vk::ImageAspectFlagBits::eDepth;// | vk::ImageAspectFlagBits::eStencil;
      else
        this->aspect_flags = vk::ImageAspectFlagBits::eColor;
    }

    void SetDebugName(std::string _debugName)
    {
      this->debug_name = _debugName;
    }

    struct SubImageInfo
    {
      legit::ImageUsageTypes base_usage_type;
    };
    struct MipInfo
    {
      std::vector<SubImageInfo> layer_infos;
      glm::uvec3 size;
    };
    std::vector<MipInfo> mip_infos;

    vk::ImageAspectFlags aspect_flags;
    vk::Image image_handle;
    vk::Format format;
    vk::ImageType image_type;
    uint32_t mips_count;
    uint32_t array_layers_count;
    std::string debug_name;

    friend class legit::Image;
    friend class legit::Swapchain;
    friend class Core;
  };
  
  static void AddTransitionBarrier(legit::ImageData *image_data, legit::ImageUsageTypes src_usage_type, legit::ImageUsageTypes dst_usage_type, vk::CommandBuffer command_buffer)
  {
    auto src_image_access_pattern = GetSrcImageAccessPattern(src_usage_type);
    auto dst_image_access_pattern = GetDstImageAccessPattern(dst_usage_type);

    auto range = vk::ImageSubresourceRange()
      .setAspectMask(image_data->GetAspectFlags())
      .setBaseArrayLayer(0)
      .setLayerCount(image_data->GetArrayLayersCount())
      .setBaseMipLevel(0)
      .setLevelCount(image_data->GetMipsCount());

    auto image_barrier = vk::ImageMemoryBarrier()
      .setSrcAccessMask(src_image_access_pattern.access_mask)
      .setOldLayout(src_image_access_pattern.layout)
      .setDstAccessMask(dst_image_access_pattern.access_mask)
      .setNewLayout(dst_image_access_pattern.layout)
      .setSubresourceRange(range)
      .setImage(image_data->GetHandle());

    image_barrier
      .setSrcQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
      .setDstQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED);

    command_buffer.pipelineBarrier(src_image_access_pattern.stage, dst_image_access_pattern.stage, vk::DependencyFlags(), {}, {}, { image_barrier });
  }

  static uint32_t CountMips(glm::uvec2 base_size)
  {
    uint32_t count = 1;
    for(;base_size.x > 1 || base_size.y > 1;)
    {
      if(base_size.x > 1u) base_size.x /= 2u;
      if(base_size.y > 1u) base_size.y /= 2u;
      assert(base_size.x > 0 && base_size.y > 0);
      count++;
    }
    return count;
  }
    
  class Image
  {
  public:
    legit::ImageData *GetImageData()
    {
      return image_data.get();
    }
    vk::DeviceMemory GetMemory()
    {
      return image_memory.get();
    }

    static vk::ImageCreateInfo CreateInfo1d(glm::uint size, uint32_t mips_count, uint32_t array_layers_count, vk::Format format, vk::ImageUsageFlags usage)
    {
      auto layout = vk::ImageLayout::eUndefined;
      auto image_info = vk::ImageCreateInfo()
        .setImageType(vk::ImageType::e1D)
        .setExtent(vk::Extent3D(size, 1, 1))
        .setMipLevels(mips_count)
        .setArrayLayers(array_layers_count)
        .setFormat(format)
        .setInitialLayout(layout) //images must be created in undefined layout
        .setUsage(usage)
        .setSharingMode(vk::SharingMode::eExclusive)
        .setSamples(vk::SampleCountFlagBits::e1)
        .setFlags(vk::ImageCreateFlags());/*
                                          .setTiling(vk::ImageTiling::eOptimal);*/
      return image_info;
    }

    static vk::ImageCreateInfo CreateInfo2d(glm::uvec2 size, uint32_t mips_count, uint32_t array_layers_count, vk::Format format, vk::ImageUsageFlags usage)
    {
      auto layout = vk::ImageLayout::eUndefined;
      auto image_info = vk::ImageCreateInfo()
        .setImageType(vk::ImageType::e2D)
        .setExtent(vk::Extent3D(size.x, size.y, 1))
        .setMipLevels(mips_count == uint32_t(-1) ? CountMips(size) : mips_count)
        .setArrayLayers(array_layers_count)
        .setFormat(format)
        .setInitialLayout(layout) //images must be created in undefined layout
        .setUsage(usage)
        .setSharingMode(vk::SharingMode::eExclusive)
        .setSamples(vk::SampleCountFlagBits::e1)
        .setFlags(vk::ImageCreateFlags());/*
                                          .setTiling(vk::ImageTiling::eOptimal);*/
      return image_info;
    }

    static vk::ImageCreateInfo CreateInfoVolume(glm::uvec3 size, uint32_t mips_count, uint32_t array_layers_count, vk::Format format, vk::ImageUsageFlags usage)
    {
      auto layout = vk::ImageLayout::eUndefined;
      auto image_info = vk::ImageCreateInfo()
        .setImageType(vk::ImageType::e3D)
        .setExtent(vk::Extent3D(size.x, size.y, size.z))
        .setMipLevels(mips_count)
        .setArrayLayers(array_layers_count)
        .setFormat(format)
        .setInitialLayout(layout) //images must be created in undefined layout
        .setUsage(usage)
        .setSharingMode(vk::SharingMode::eExclusive)
        .setSamples(vk::SampleCountFlagBits::e1)
        .setFlags(vk::ImageCreateFlags())
         .setTiling(vk::ImageTiling::eOptimal);
      return image_info;
    }

    static vk::ImageCreateInfo CreateInfoCube(glm::uvec2 size, uint32_t mips_count, vk::Format format, vk::ImageUsageFlags usage)
    {
      auto layout = vk::ImageLayout::eUndefined;
      auto image_info = vk::ImageCreateInfo()
        .setImageType(vk::ImageType::e2D)
        .setExtent(vk::Extent3D(size.x, size.y, 1))
        .setMipLevels(mips_count == uint32_t(-1) ? CountMips(size) : mips_count)
        .setArrayLayers(6)
        .setFormat(format)
        .setInitialLayout(layout) //images must be created in undefined layout
        .setUsage(usage)
        .setSharingMode(vk::SharingMode::eExclusive)
        .setSamples(vk::SampleCountFlagBits::e1)
        .setFlags(vk::ImageCreateFlagBits::eCubeCompatible);/*
                                          .setTiling(vk::ImageTiling::eOptimal);*/
      return image_info;
    }


    Image(vk::PhysicalDevice physical_device, vk::Device logical_device, vk::ImageCreateInfo image_info, vk::MemoryPropertyFlags mem_flags = vk::MemoryPropertyFlagBits::eDeviceLocal)
    {
      Init(physical_device, logical_device, image_info, mem_flags, legit::ImageUsageTypes::None);
    }
    Image(vk::PhysicalDevice physical_device, vk::Device logical_device, vk::ImageCreateInfo image_info, vk::CommandBuffer command_buffer, legit::ImageUsageTypes base_usage_type, vk::MemoryPropertyFlags mem_flags = vk::MemoryPropertyFlagBits::eDeviceLocal)
    {
      Init(physical_device, logical_device, image_info, mem_flags, base_usage_type);
      AddTransitionBarrier(GetImageData(), legit::ImageUsageTypes::Unknown, base_usage_type, command_buffer);
    }
  private:
    void Init(vk::PhysicalDevice physical_device, vk::Device logical_device, vk::ImageCreateInfo image_info, vk::MemoryPropertyFlags mem_flags, legit::ImageUsageTypes base_usage_type)
    {
      image_handle = logical_device.createImageUnique(image_info);
      glm::uvec3 size = { image_info.extent.width, image_info.extent.height, image_info.extent.depth };

      image_data.reset(new legit::ImageData(image_handle.get(), image_info.imageType, size, image_info.mipLevels, image_info.arrayLayers, image_info.format, base_usage_type));

      vk::MemoryRequirements image_mem_requirements = logical_device.getImageMemoryRequirements(image_handle.get());

      this->bytes_per_pixel_avg = double(image_mem_requirements.size) / double(image_info.extent.width * image_info.extent.height * image_info.extent.depth * image_info.arrayLayers); //does not count mips. for padding checks

      auto alloc_info = vk::MemoryAllocateInfo()
        .setAllocationSize(image_mem_requirements.size)
        .setMemoryTypeIndex(legit::FindMemoryTypeIndex(physical_device, image_mem_requirements.memoryTypeBits, mem_flags));

      image_memory = logical_device.allocateMemoryUnique(alloc_info);

      logical_device.bindImageMemory(image_handle.get(), image_memory.get(), 0);
    }
    vk::UniqueImage image_handle;
    std::unique_ptr<legit::ImageData> image_data;
    vk::UniqueDeviceMemory image_memory;
    double bytes_per_pixel_avg;
  };
}