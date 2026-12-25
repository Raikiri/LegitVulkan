#include "RenderPassCache.h"

namespace legit
{
  template<typename T>
  void AppendVectors(std::vector<T> &a, const std::vector<T> &b)
  {
    a.insert(a.end(), b.begin(), b.end());
  }
  
  class RenderGraph;

  template<typename Base>
  struct RenderGraphProxyId
  {
    RenderGraphProxyId() :
      id(size_t(-1))
    {
    }

    bool operator ==(const RenderGraphProxyId<Base> &other) const
    {
      return this->id == other.id;
    }
    bool IsValid()
    {
      return id != size_t(-1);
    }
  private:
    explicit RenderGraphProxyId(size_t _id) : id(_id) {}
    size_t id;
    friend class RenderGraph;
  };

  class ImageCache
  {
  public:
    ImageCache(vk::PhysicalDevice _physicalDevice, vk::Device _logicalDevice, vk::detail::DispatchLoaderDynamic _loader) : physical_device(_physicalDevice), logical_device(_logicalDevice), loader(_loader)
    {}

    struct ImageKey
    {
      bool operator < (const ImageKey &other) const
      {
        auto l_usage_flags = VkMemoryMapFlags(usage_flags);
        auto r_usage_flags = VkMemoryMapFlags(other.usage_flags);
        return std::tie(format, mips_count, array_layers_count, l_usage_flags, size.x, size.y, size.z) < std::tie(other.format, other.mips_count, other.array_layers_count, r_usage_flags, other.size.x, other.size.y, other.size.z);
      }
      vk::Format format;
      vk::ImageUsageFlags usage_flags;
      uint32_t mips_count;
      uint32_t array_layers_count;
      glm::uvec3 size;
      std::string debug_name;
    };

    void Release()
    {
      for (auto &cache_entry : image_cache)
      {
        cache_entry.second.used_count = 0;
      }
    }

    void PurgeUnused()
    {
      std::vector<ImageKey> to_remove_keys;
      for (auto& cache_entry : image_cache)
      {
        assert(cache_entry.second.used_count <= cache_entry.second.images.size());
        cache_entry.second.images.resize(cache_entry.second.used_count);
        if (cache_entry.second.used_count == 0)
          to_remove_keys.push_back(cache_entry.first);
      }
      for (const auto& to_remove_key: to_remove_keys)
      {
        image_cache.erase(to_remove_key);
      }
    }

    legit::ImageData *GetImage(ImageKey image_key)
    {
      auto &cache_entry = image_cache[image_key];
      if (cache_entry.used_count + 1 > cache_entry.images.size())
      {
        vk::ImageCreateInfo image_create_info;
        if(image_key.size.z == glm::u32(-1))
          image_create_info = legit::Image::CreateInfo2d(glm::uvec2(image_key.size.x, image_key.size.y), image_key.mips_count, image_key.array_layers_count, image_key.format, image_key.usage_flags);
        else
          image_create_info = legit::Image::CreateInfoVolume(image_key.size, image_key.mips_count, image_key.array_layers_count, image_key.format, image_key.usage_flags);
        auto new_image = std::unique_ptr<legit::Image>(new legit::Image(physical_device, logical_device, image_create_info));
        Core::SetObjectDebugName(logical_device, loader, new_image->GetImageData()->GetHandle(), image_key.debug_name);
        cache_entry.images.emplace_back(std::move(new_image));
      }
      return cache_entry.images[cache_entry.used_count++]->GetImageData();
    }
  private:
    struct ImageCacheEntry
    {
      ImageCacheEntry() : used_count(0) {}
      std::vector<std::unique_ptr<legit::Image> > images;
      size_t used_count;
    };
    std::map<ImageKey, ImageCacheEntry> image_cache;
    vk::PhysicalDevice physical_device;
    vk::Device logical_device;
    vk::detail::DispatchLoaderDynamic loader;
  };

  class ImageViewCache
  {
  public:
    ImageViewCache(vk::PhysicalDevice _physicalDevice, vk::Device _logicalDevice) : physical_device(_physicalDevice), logical_device(_logicalDevice)
    {}
    struct ImageViewKey
    {
      legit::ImageData *image;
      ImageSubresourceRange subresource_range;
      std::string debug_name;
      bool operator < (const ImageViewKey &other) const
      {
        return std::tie(image, subresource_range) < std::tie(other.image, other.subresource_range);
      }
    };

    legit::ImageView *GetImageView(ImageViewKey image_view_key)
    {
      auto &image_view = image_view_cache[image_view_key];
      if (!image_view)
        image_view = std::unique_ptr<legit::ImageView>(new legit::ImageView(
          logical_device,
          image_view_key.image,
          image_view_key.subresource_range.base_mip_level,
          image_view_key.subresource_range.mips_count,
          image_view_key.subresource_range.base_array_layer,
          image_view_key.subresource_range.array_layers_count));
      return image_view.get();
    }
  private:
    std::map<ImageViewKey, std::unique_ptr<legit::ImageView> > image_view_cache;
    vk::PhysicalDevice physical_device;
    vk::Device logical_device;
  };




  class BufferCache
  {
  public:
    BufferCache(vk::PhysicalDevice _physicalDevice, vk::Device _logicalDevice) : physical_device(_physicalDevice), logical_device(_logicalDevice)
    {}

    struct BufferKey
    {
      uint32_t element_size;
      uint32_t elements_count;
      bool operator < (const BufferKey &other) const
      {
        return std::tie(element_size, elements_count) < std::tie(other.element_size, other.elements_count);
      }
    };

    void Release()
    {
      for (auto &cache_entry : buffer_cache)
      {
        cache_entry.second.used_count = 0;
      }
    }

    void PurgeUnused()
    {
      std::vector<BufferKey> to_remove_keys;
      for (auto& cache_entry : buffer_cache)
      {
        assert(cache_entry.second.used_count <= cache_entry.second.buffers.size());
        cache_entry.second.buffers.resize(cache_entry.second.used_count);
        if (cache_entry.second.used_count == 0)
          to_remove_keys.push_back(cache_entry.first);
      }
      for (const auto& to_remove_key : to_remove_keys)
      {
        buffer_cache.erase(to_remove_key);
      }
    }

    legit::Buffer *GetBuffer(BufferKey buffer_key)
    {
      auto &cache_entry = buffer_cache[buffer_key];
      if (cache_entry.used_count + 1 > cache_entry.buffers.size())
      {
        auto new_buffer = std::unique_ptr<legit::Buffer>(new legit::Buffer(
          physical_device,
          logical_device,
          buffer_key.element_size * buffer_key.elements_count,
          vk::BufferUsageFlagBits::eStorageBuffer,
          vk::MemoryPropertyFlagBits::eDeviceLocal));
        cache_entry.buffers.emplace_back(std::move(new_buffer));
      }
      return cache_entry.buffers[cache_entry.used_count++].get();
    }
  private:
    struct BufferCacheEntry
    {
      BufferCacheEntry() : used_count(0) {}
      std::vector<std::unique_ptr<legit::Buffer> > buffers;
      size_t used_count;
    };
    std::map<BufferKey, BufferCacheEntry> buffer_cache;
    vk::PhysicalDevice physical_device;
    vk::Device logical_device;
  };


  class RenderGraph
  {
  private:
    struct ImageProxy;
    using ImageProxyPool = Utils::Pool<ImageProxy>;

    struct ImageViewProxy;
    using ImageViewProxyPool = Utils::Pool<ImageViewProxy>;

    struct BufferProxy;
    using BufferProxyPool = Utils::Pool<BufferProxy>;
  public:
    using ImageProxyId = ImageProxyPool::Id;
    using ImageViewProxyId = ImageViewProxyPool::Id;
    using BufferProxyId = BufferProxyPool::Id;

    struct ImageHandleInfo
    {
      ImageHandleInfo() {}
      ImageHandleInfo(RenderGraph *render_graph, ImageProxyId image_proxy_id)
      {
        this->render_graph = render_graph;
        this->image_proxy_id = image_proxy_id;
      }
      void Reset()
      {
        render_graph->DeleteImage(image_proxy_id);
      }
      ImageProxyId Id() const
      {
        return image_proxy_id;
      }
      void SetDebugName(std::string name) const
      {
        render_graph->SetImageProxyDebugName(image_proxy_id, name);
      }
    private:
      RenderGraph *render_graph;
      ImageProxyId image_proxy_id;
      friend class RenderGraph;
    };

    struct ImageViewHandleInfo
    {
      ImageViewHandleInfo() {}
      ImageViewHandleInfo(RenderGraph *render_graph, ImageViewProxyId image_view_proxy_id)
      {
        this->render_graph = render_graph;
        this->image_view_proxy_id = image_view_proxy_id;
      }
      void Reset()
      {
        render_graph->DeleteImageView(image_view_proxy_id);
      }
      ImageViewProxyId Id() const
      {
        return image_view_proxy_id;
      }
      void SetDebugName(std::string name) const
      {
        render_graph->SetImageViewProxyDebugName(image_view_proxy_id, name);
      }
    private:
      RenderGraph *render_graph;
      ImageViewProxyId image_view_proxy_id;
      friend class RenderGraph;
    };
    struct BufferHandleInfo
    {
      BufferHandleInfo() {}
      BufferHandleInfo(RenderGraph *render_graph, BufferProxyId buffer_proxy_id)
      {
        this->render_graph = render_graph;
        this->buffer_proxy_id = buffer_proxy_id;
      }
      void Reset()
      {
        render_graph->DeleteBuffer(buffer_proxy_id);
      }
      BufferProxyId Id() const
      {
        return buffer_proxy_id;
      }
    private:
      RenderGraph *render_graph;
      BufferProxyId buffer_proxy_id;
      friend class RenderGraph;
    };

  public:
    RenderGraph(vk::PhysicalDevice _physicalDevice, vk::Device _logicalDevice, vk::detail::DispatchLoaderDynamic _loader) :
      physical_device(_physicalDevice),
      logical_device(_logicalDevice),
      loader(_loader),
      render_pass_cache(_logicalDevice),
      framebuffer_cache(_logicalDevice),
      image_cache(_physicalDevice, _logicalDevice, _loader),
      image_view_cache(_physicalDevice, _logicalDevice),
      buffer_cache(_physicalDevice, _logicalDevice)
    {
    }

    using ImageProxyUnique = UniqueHandle<ImageHandleInfo, RenderGraph>;
    using ImageViewProxyUnique = UniqueHandle<ImageViewHandleInfo, RenderGraph>;
    using BufferProxyUnique = UniqueHandle<BufferHandleInfo, RenderGraph>;


    ImageProxyUnique AddImage(vk::Format format, uint32_t mips_count, uint32_t array_layers_count, glm::uvec2 size, vk::ImageUsageFlags usage_flags)
    {
      return AddImage(format, mips_count, array_layers_count, glm::uvec3(size.x, size.y, -1), usage_flags);
    }
    ImageProxyUnique AddImage(vk::Format format, uint32_t mips_count, uint32_t array_layers_count, glm::uvec3 size, vk::ImageUsageFlags usage_flags)
    {
      ImageProxy image_proxy;
      image_proxy.type = ImageProxy::Types::Transient;
      image_proxy.image_key.format = format;
      image_proxy.image_key.usage_flags = usage_flags;
      image_proxy.image_key.mips_count = mips_count;
      image_proxy.image_key.array_layers_count = array_layers_count;
      image_proxy.image_key.size = size;
      
      image_proxy.external_image = nullptr;
      auto unique_proxy_handle = ImageProxyUnique(ImageHandleInfo(this, image_proxies.Add(std::move(image_proxy))));
      std::string debug_name = std::string("Graph image [") + std::to_string(size.x) + ", " + std::to_string(size.y) + ", Id=" + std::to_string(unique_proxy_handle->Id().as_int) + "]" + vk::to_string(image_proxy.image_key.format);
      unique_proxy_handle->SetDebugName(debug_name);
      return unique_proxy_handle;
    }
    ImageProxyUnique AddExternalImage(legit::ImageData *image)
    {
      ImageProxy image_proxy;
      image_proxy.type = ImageProxy::Types::External;
      image_proxy.external_image = image;
      image_proxy.image_key.debug_name = "External graph image";
      return ImageProxyUnique(ImageHandleInfo(this, image_proxies.Add(std::move(image_proxy))));
    }
    ImageViewProxyUnique AddImageView(ImageProxyId image_proxy_id, uint32_t base_mip_level, uint32_t mip_levels_count, uint32_t base_array_layer, uint32_t array_layers_count)
    {
      ImageViewProxy image_view_proxy;
      image_view_proxy.external_view = nullptr;
      image_view_proxy.type = ImageViewProxy::Types::Transient;
      image_view_proxy.image_proxy_id = image_proxy_id;
      image_view_proxy.subresource_range.base_mip_level = base_mip_level;
      image_view_proxy.subresource_range.mips_count = mip_levels_count;
      image_view_proxy.subresource_range.base_array_layer = base_array_layer;
      image_view_proxy.subresource_range.array_layers_count = array_layers_count;
      image_view_proxy.debug_name = "View";
      return ImageViewProxyUnique(ImageViewHandleInfo(this, image_view_proxies.Add(std::move(image_view_proxy))));
    }
    ImageViewProxyUnique AddExternalImageView(legit::ImageView *image_view, legit::ImageUsageTypes usage_type = legit::ImageUsageTypes::Unknown)
    {
      ImageViewProxy image_view_proxy;
      image_view_proxy.external_view = image_view;
      image_view_proxy.external_usage_type = usage_type;
      image_view_proxy.type = ImageViewProxy::Types::External;
      image_view_proxy.image_proxy_id = ImageProxyId();
      image_view_proxy.debug_name = "External view";
      return ImageViewProxyUnique(ImageViewHandleInfo(this, image_view_proxies.Add(std::move(image_view_proxy))));
    }
  private:
    void DeleteImage(ImageProxyId image_id)
    {
      image_proxies.Release(image_id);
    }

    void SetImageProxyDebugName(ImageProxyId image_id, std::string debug_name)
    {
      image_proxies.Get(image_id).image_key.debug_name = debug_name;
    }
    void SetImageViewProxyDebugName(ImageViewProxyId image_view_id, std::string debug_name)
    {
      image_view_proxies.Get(image_view_id).debug_name = debug_name;
    }

    void DeleteImageView(ImageViewProxyId image_view_id)
    {
      image_view_proxies.Release(image_view_id);
    }

    void DeleteBuffer(BufferProxyId buffer_id)
    {
      buffer_proxies.Release(buffer_id);
    }
  public:

    glm::uvec2 GetMipSize(ImageProxyId image_proxy_id, uint32_t mip_level)
    {
      auto &image_proxy = image_proxies.Get(image_proxy_id);
      switch (image_proxy.type)
      {
        case ImageProxy::Types::External:
        {
          return image_proxy.external_image->GetMipSize(mip_level);
        }break;
        case ImageProxy::Types::Transient:
        {
          glm::u32 mip_mult = (1 << mip_level);
          return glm::uvec2(image_proxy.image_key.size.x / mip_mult, image_proxy.image_key.size.y / mip_mult);
        }break;
      }
      return glm::uvec2(-1, -1);
    }

    glm::uvec2 GetMipSize(ImageViewProxyId image_view_proxy_id, uint32_t mip_offset)
    {
      auto &image_view_proxy = image_view_proxies.Get(image_view_proxy_id);
      switch (image_view_proxy.type)
      {
        case ImageViewProxy::Types::External:
        {
          uint32_t mip_level = image_view_proxy.external_view->GetBaseMipLevel() + mip_offset;
          return image_view_proxy.external_view->GetImageData()->GetMipSize(mip_level);
        }break;
        case ImageViewProxy::Types::Transient:
        {
          uint32_t mip_level = image_view_proxy.subresource_range.base_mip_level + mip_offset;
          return GetMipSize(image_view_proxy.image_proxy_id, mip_level);
        }break;
      }
      return glm::uvec2(-1, -1);
    }


    template<typename BufferType>
    BufferProxyUnique AddBuffer(uint32_t count)
    {
      BufferProxy buffer_proxy;
      buffer_proxy.type = BufferProxy::Types::Transient;
      buffer_proxy.buffer_key.element_size = sizeof(BufferType);
      buffer_proxy.buffer_key.elements_count = count;
      buffer_proxy.external_buffer = nullptr;
      return BufferProxyUnique(BufferHandleInfo(this, buffer_proxies.Add(std::move(buffer_proxy))));
    }

    BufferProxyUnique AddExternalBuffer(legit::Buffer *buffer)
    {
      BufferProxy buffer_proxy;
      buffer_proxy.type = BufferProxy::Types::External;
      buffer_proxy.buffer_key.element_size = -1;
      buffer_proxy.buffer_key.elements_count = -1;
      buffer_proxy.external_buffer = buffer;
      return BufferProxyUnique(BufferHandleInfo(this, buffer_proxies.Add(std::move(buffer_proxy))));
    }

    struct PassContext
    {
      legit::ImageView *GetImageView(ImageViewProxyId image_view_proxy_id)
      {
        return resolved_image_views[image_view_proxy_id.as_int];
      }
      legit::Buffer *GetBuffer(BufferProxyId buffer_proxy)
      {
        return resolved_buffers[buffer_proxy.as_int];
      }
      vk::CommandBuffer GetCommandBuffer()
      {
        return command_buffer;
      }
    private:
      std::vector<legit::ImageView *> resolved_image_views;
      std::vector<legit::Buffer *> resolved_buffers;
      vk::CommandBuffer command_buffer;
      friend class RenderGraph;
    };

    struct RenderPassContext : public PassContext
    {
      legit::RenderPass *GetRenderPass()
      {
        return render_pass;
      }
    private:
      legit::RenderPass *render_pass;
      friend class RenderGraph;
    };

    struct RenderPassDesc
    {
      RenderPassDesc()
      {
        profiler_task_name = "RenderPass";
        profiler_task_color = glm::packUnorm4x8(glm::vec4(1.0f, 0.5f, 0.0f, 1.0f));
      }
      struct Attachment
      {
        ImageViewProxyId image_view_proxy_id;
        vk::AttachmentLoadOp load_op;
        vk::ClearValue clear_value;
      };
      RenderPassDesc &SetColorAttachments(
        const std::vector<ImageViewProxyId> &_colorAttachmentViewProxies, 
        vk::AttachmentLoadOp _loadOp = vk::AttachmentLoadOp::eDontCare, 
        vk::ClearValue _clearValue = vk::ClearColorValue(std::array<float, 4>{1.0f, 0.5f, 0.0f, 1.0f}))
      {
        this->color_attachments.resize(_colorAttachmentViewProxies.size());
        for (size_t index = 0; index < _colorAttachmentViewProxies.size(); index++)
        {
          this->color_attachments[index] = { _colorAttachmentViewProxies [index], _loadOp, _clearValue};
        }
        return *this;
      }
      RenderPassDesc &SetColorAttachments(std::vector<Attachment> &&_colorAttachments)
      {
        this->color_attachments = std::move(_colorAttachments);
        return *this;
      }

      RenderPassDesc &SetDepthAttachment(
        ImageViewProxyId _depthAttachmentViewProxyId,
        vk::AttachmentLoadOp _loadOp = vk::AttachmentLoadOp::eDontCare,
        vk::ClearValue _clearValue = vk::ClearDepthStencilValue(1.0f, 0))
      {
        this->depth_attachment.image_view_proxy_id = _depthAttachmentViewProxyId;
        this->depth_attachment.load_op = _loadOp;
        this->depth_attachment.clear_value = _clearValue;
        return *this;
      }
      RenderPassDesc &SetDepthAttachment(Attachment _depthAttachment)
      {
        this->depth_attachment = _depthAttachment;
        return *this;
      }
      RenderPassDesc& SetVertexBuffers(std::vector<BufferProxyId>&& _vertexBufferProxies)
      {
        this->vertex_buffer_proxies = std::move(_vertexBufferProxies);
        return *this;
      }

      RenderPassDesc &SetInputImages(std::vector<ImageViewProxyId> &&_inputImageViewProxies)
      {
        this->input_image_view_proxies = std::move(_inputImageViewProxies);
        return *this;
      }
      RenderPassDesc &SetStorageBuffers(std::vector<BufferProxyId> &&_inoutStorageBufferProxies)
      {
        this->inout_storage_buffer_proxies = _inoutStorageBufferProxies;
        return *this;
      }
      RenderPassDesc &SetStorageImages(std::vector<ImageViewProxyId> &&_inoutStorageImageProxies)
      {
        this->inout_storage_image_proxies = _inoutStorageImageProxies;
        return *this;
      }
      RenderPassDesc &SetRenderAreaExtent(vk::Extent2D _renderAreaExtent)
      {
        this->render_area_extent = _renderAreaExtent;
        return *this;
      }

      RenderPassDesc &SetRecordFunc(std::function<void(RenderPassContext)> _recordFunc)
      {
        this->record_func = _recordFunc;
        return *this;
      }
      RenderPassDesc &SetProfilerInfo(uint32_t task_color, std::string task_name)
      {
        this->profiler_task_color = task_color;
        this->profiler_task_name = task_name;
        return *this;
      }

      std::vector<Attachment> color_attachments;
      Attachment depth_attachment;

      std::vector<ImageViewProxyId> input_image_view_proxies;
      std::vector<BufferProxyId> vertex_buffer_proxies;
      std::vector<BufferProxyId> inout_storage_buffer_proxies;
      std::vector<ImageViewProxyId> inout_storage_image_proxies;

      vk::Extent2D render_area_extent;
      std::function<void(RenderPassContext)> record_func;

      std::string profiler_task_name;
      uint32_t profiler_task_color;
    };

    struct PassContext2
    {
      struct DescriptorSetBindings
      {
        DescriptorSetBindings(const legit::PipelineCache::PipelineInfo &pipeline_info, size_t set_index) :
          set_index(set_index),
          shader_data_set_info(pipeline_info.shader_program ? pipeline_info.shader_program->GetSetInfo(set_index) : pipeline_info.compute_shader->GetSetInfo(set_index)),
          pipeline_layout(pipeline_info.pipeline_layout)
        {
        }
        DescriptorSetBindings &AddImageSamplerBinding(std::string name, const legit::ImageView *image_view, legit::Sampler *sampler)
        {
          image_sampler_bindings.push_back(shader_data_set_info->MakeImageSamplerBinding(name, image_view, sampler));
          return *this;
        }
        DescriptorSetBindings &AddTextureBinding(std::string name, const legit::ImageView *image_view)
        {
          texture_bindings.push_back(shader_data_set_info->MakeTextureBinding(name, image_view));
          return *this;
        }
        DescriptorSetBindings &AddSamplerBinding(std::string name, const legit::Sampler *sampler)
        {
          sampler_bindings.push_back(shader_data_set_info->MakeSamplerBinding(name, sampler));
          return *this;
        }
        DescriptorSetBindings &AddStorageImageBinding(std::string name, const legit::ImageView *image_view)
        {
          storage_image_bindings.push_back(shader_data_set_info->MakeStorageImageBinding(name, image_view));
          return *this;
        }
        DescriptorSetBindings &AddStorageImageBinding(std::string name, std::vector<const legit::ImageView *> image_views)
        {
          storage_image_bindings.push_back(shader_data_set_info->MakeStorageImageBinding(name, image_views));
          return *this;
        }
        DescriptorSetBindings &AddStorageBufferBinding(std::string name, const legit::Buffer *buffer)
        {
          storage_buffer_bindings.push_back(shader_data_set_info->MakeStorageBufferBinding(name, buffer));
          return *this;
        }
        DescriptorSetBindings &AddStorageBufferBinding(std::string name, std::vector<const legit::Buffer*> buffers)
        {
          storage_buffer_bindings.push_back(shader_data_set_info->MakeStorageBufferBinding(name, buffers));
          return *this;
        }
        DescriptorSetBindings &AddAccelerationStructureBinding(std::string name, const legit::AccelerationStructure *acceleration_structure)
        {
          acceleration_structure_bindings.push_back(shader_data_set_info->MakeAccelerationStructureBinding(name, acceleration_structure));
          return *this;
        }
        
        struct UniformBinding
        {
          std::string name;
          const void *data;
          size_t size;
        };
        
        template<typename T>
        DescriptorSetBindings &AddUniformBinding(std::string name, const T *uniform_data)
        {
          UniformBinding uniform_binding;
          uniform_binding.name = name;
          uniform_binding.data = uniform_data;
          uniform_binding.size = sizeof(T);
          uniform_bindings.emplace_back(std::move(uniform_binding));
          return *this;
        }
        std::vector<legit::ImageSamplerBinding> image_sampler_bindings;
        std::vector<legit::TextureBinding> texture_bindings;
        std::vector<legit::SamplerBinding> sampler_bindings;
        std::vector<legit::StorageImageBinding> storage_image_bindings;
        std::vector<legit::StorageBufferBinding> storage_buffer_bindings;
        std::vector<legit::AccelerationStructureBinding> acceleration_structure_bindings;
        std::vector<UniformBinding> uniform_bindings;
        const legit::DescriptorSetLayoutKey *shader_data_set_info;
        const vk::PipelineLayout pipeline_layout;
        size_t set_index;
      };
      using BindDescriptorSetFunc = std::function<void(const DescriptorSetBindings &bindings)>;
      
      PassContext2(BindDescriptorSetFunc bind_descriptor_set_func) :
        bind_descriptor_set_func(bind_descriptor_set_func)
      {
      }
      void BindDescriptorSet(const DescriptorSetBindings &bindings)
      {
        bind_descriptor_set_func(bindings);
      }
      vk::CommandBuffer GetCommandBuffer()
      {
        return command_buffer;
      }
    private:
      BindDescriptorSetFunc bind_descriptor_set_func;
      vk::CommandBuffer command_buffer;
      friend class RenderGraph;
    };
    
    struct RenderPassContext2 : public PassContext2
    {
      using DrawIndirectFunc = std::function<void(legit::Buffer *buf)>;
      RenderPassContext2(PassContext2::BindDescriptorSetFunc bind_descriptor_set_func, DrawIndirectFunc draw_indirect_func) :
        PassContext2(bind_descriptor_set_func),
        draw_indirect_func(draw_indirect_func)
      {
      }
      void DrawIndirect(legit::Buffer *indirect_buf)
      {
        draw_indirect_func(indirect_buf);
      }
      legit::RenderPass *GetRenderPass()
      {
        return render_pass;
      }
    private:
      DrawIndirectFunc draw_indirect_func;
      legit::RenderPass *render_pass;
      friend class RenderGraph;
    };
    
    struct ComputePassContext2 : public PassContext2
    {
      using DispatchIndirectFunc = std::function<void(legit::Buffer *buf)>;
      ComputePassContext2(PassContext2::BindDescriptorSetFunc bind_descriptor_set_func, DispatchIndirectFunc dispatch_indirect_func) :
        PassContext2(bind_descriptor_set_func),
        dispatch_indirect_func(dispatch_indirect_func)
      {
      }
      void DispatchIndirect(legit::Buffer *indirect_buf)
      {
        dispatch_indirect_func(indirect_buf);
      }
      void DispatchThreads(glm::uvec3 threads_count, glm::uvec3 workgroup_size)
      {
        this->GetCommandBuffer().dispatch(
          (threads_count.x + workgroup_size.x - 1u) / workgroup_size.x,
          (threads_count.y + workgroup_size.y - 1u) / workgroup_size.y,
          (threads_count.z + workgroup_size.z - 1u) / workgroup_size.z
        );
      }
      legit::RenderPass *GetRenderPass()
      {
        return render_pass;
      }
    private:
      DispatchIndirectFunc dispatch_indirect_func;
      legit::RenderPass *render_pass;
      friend class RenderGraph;
    };
    
    struct RenderPassDesc2
    {
      RenderPassDesc2()
      {
        profiler_task_name = "RenderPass";
        profiler_task_color = glm::packUnorm4x8(glm::vec4(1.0f, 0.5f, 0.0f, 1.0f));
      }
      struct Attachment
      {
        const ImageView *image_view = nullptr;
        vk::AttachmentLoadOp load_op;
        vk::ClearValue clear_value;
      };
      RenderPassDesc2 &SetColorAttachments(
        const std::vector<const ImageView*> _colorAttachments, 
        vk::AttachmentLoadOp _loadOp = vk::AttachmentLoadOp::eDontCare, 
        vk::ClearValue _clearValue = vk::ClearColorValue(std::array<float, 4>{1.0f, 0.5f, 0.0f, 1.0f}))
      {
        this->color_attachments.resize(_colorAttachments.size());
        for (size_t index = 0; index < _colorAttachments.size(); index++)
        {
          this->color_attachments[index] = { _colorAttachments [index], _loadOp, _clearValue};
        }
        return *this;
      }
      RenderPassDesc2 &SetColorAttachments(std::vector<Attachment> &&_colorAttachments)
      {
        this->color_attachments = std::move(_colorAttachments);
        return *this;
      }

      RenderPassDesc2 &SetDepthAttachment(
        const ImageView *_depthAttachmentView,
        vk::AttachmentLoadOp _loadOp = vk::AttachmentLoadOp::eDontCare,
        vk::ClearValue _clearValue = vk::ClearDepthStencilValue(1.0f, 0))
      {
        this->depth_attachment.image_view = _depthAttachmentView;
        this->depth_attachment.load_op = _loadOp;
        this->depth_attachment.clear_value = _clearValue;
        return *this;
      }
      RenderPassDesc2 &SetDepthAttachment(Attachment _depthAttachment)
      {
        this->depth_attachment = _depthAttachment;
        return *this;
      }
      RenderPassDesc2 &SetRenderAreaExtent(vk::Extent2D _renderAreaExtent)
      {
        this->render_area_extent = _renderAreaExtent;
        return *this;
      }

      RenderPassDesc2 &SetRecordFunc(std::function<void(RenderPassContext2)> _recordFunc)
      {
        this->record_func = _recordFunc;
        return *this;
      }
      RenderPassDesc2 &SetProfilerInfo(uint32_t task_color, std::string task_name)
      {
        this->profiler_task_color = task_color;
        this->profiler_task_name = task_name;
        return *this;
      }

      std::vector<Attachment> color_attachments;
      Attachment depth_attachment;


      vk::Extent2D render_area_extent = {0, 0};
      std::function<void(RenderPassContext2)> record_func;

      std::string profiler_task_name;
      uint32_t profiler_task_color;
    };

    void AddRenderPass(
      std::vector<ImageViewProxyId> color_attachment_image_proxies,
      ImageViewProxyId depth_attachment_image_proxy,
      std::vector<ImageViewProxyId> input_image_view_proxies,
      vk::Extent2D render_area_extent,
      vk::AttachmentLoadOp load_op,
      std::function<void(RenderPassContext)> record_func)
    {
      RenderPassDesc render_pass_desc;
      for (const auto &proxy : color_attachment_image_proxies)
      {
        RenderPassDesc::Attachment color_attachment = { proxy, load_op, vk::ClearColorValue(std::array<float, 4>{0.03f, 0.03f, 0.03f, 1.0f}) };
        render_pass_desc.color_attachments.push_back(color_attachment);
      }
      render_pass_desc.depth_attachment = { depth_attachment_image_proxy, load_op, vk::ClearDepthStencilValue(1.0f, 0) };
      render_pass_desc.input_image_view_proxies = input_image_view_proxies;
      render_pass_desc.inout_storage_buffer_proxies = {};
      render_pass_desc.render_area_extent = render_area_extent;
      render_pass_desc.record_func = record_func;

      AddPass(render_pass_desc);
    }

    void AddPass(RenderPassDesc &render_pass_desc)
    {
      Task task;
      task.type = Task::Types::RenderPass;
      task.index = render_pass_descs.size();
      AddTask(task);

      render_pass_descs.emplace_back(render_pass_desc);
    }
    
    void AddPass(RenderPassDesc2 &render_pass_desc2)
    {
      Task task;
      task.type = Task::Types::RenderPass2;
      task.index = render_pass_descs2.size();
      AddTask(task);

      render_pass_descs2.emplace_back(render_pass_desc2);
    }

    void Clear()
    {
      *this = RenderGraph(physical_device, logical_device, loader);
    }

    struct ComputePassDesc
    {
      ComputePassDesc()
      {
        profiler_task_name = "ComputePass";
        profiler_task_color = legit::Colors::belize_hole;
      }
      ComputePassDesc &SetInputImages(std::vector<ImageViewProxyId> &&_inputImageViewProxies)
      {
        this->input_image_view_proxies = std::move(_inputImageViewProxies);
        return *this;
      }
      ComputePassDesc &SetStorageBuffers(std::vector<BufferProxyId> &&_inoutStorageBufferProxies)
      {
        this->inout_storage_buffer_proxies = _inoutStorageBufferProxies;
        return *this;
      }
      ComputePassDesc &SetStorageImages(std::vector<ImageViewProxyId> &&_inoutStorageImageProxies)
      {
        this->inout_storage_image_proxies = _inoutStorageImageProxies;
        return *this;
      }
      ComputePassDesc &SetRecordFunc(std::function<void(PassContext)> _recordFunc)
      {
        this->record_func = _recordFunc;
        return *this;
      }
      ComputePassDesc &SetProfilerInfo(uint32_t task_color, std::string task_name)
      {
        this->profiler_task_color = task_color;
        this->profiler_task_name = task_name;
        return *this;
      }
      std::vector<BufferProxyId> inout_storage_buffer_proxies;
      std::vector<ImageViewProxyId> input_image_view_proxies;
      std::vector<ImageViewProxyId> inout_storage_image_proxies;

      std::function<void(PassContext)> record_func;

      std::string profiler_task_name;
      uint32_t profiler_task_color;
    };

    struct ComputePassDesc2
    {
      ComputePassDesc2()
      {
        profiler_task_name = "ComputePass2";
        profiler_task_color = glm::packUnorm4x8(glm::vec4(0.0f, 0.5f, 1.0f, 1.0f));
      }

      ComputePassDesc2 &SetRecordFunc(std::function<void(ComputePassContext2)> _recordFunc)
      {
        this->record_func = _recordFunc;
        return *this;
      }
      ComputePassDesc2 &SetProfilerInfo(uint32_t task_color, std::string task_name)
      {
        this->profiler_task_color = task_color;
        this->profiler_task_name = task_name;
        return *this;
      }

      std::function<void(ComputePassContext2)> record_func;

      std::string profiler_task_name;
      uint32_t profiler_task_color;
    };
    
    void AddPass(ComputePassDesc &compute_pass_desc)
    {
      Task task;
      task.type = Task::Types::ComputePass;
      task.index = compute_pass_descs.size();
      AddTask(task);

      compute_pass_descs.emplace_back(compute_pass_desc);
    }

    void AddPass(ComputePassDesc2 &compute_pass_desc2)
    {
      Task task;
      task.type = Task::Types::ComputePass2;
      task.index = compute_pass_descs2.size();
      AddTask(task);

      compute_pass_descs2.emplace_back(compute_pass_desc2);
    }
    
    struct TransferPassDesc
    {
      TransferPassDesc()
      {
        profiler_task_name = "TransferPass";
        profiler_task_color = legit::Colors::silver;
      }
      TransferPassDesc& SetSrcImages(std::vector<ImageViewProxyId>&& _srcImageViewProxies)
      {
        this->src_image_view_proxies = std::move(_srcImageViewProxies);
        return *this;
      }

      TransferPassDesc& SetDstImages(std::vector<ImageViewProxyId>&& _dstImageViewProxies)
      {
        this->dst_image_view_proxies = std::move(_dstImageViewProxies);
        return *this;
      }

      TransferPassDesc& SetSrcBuffers(std::vector<BufferProxyId>&& _srcBufferProxies)
      {
        this->src_buffer_proxies = std::move(_srcBufferProxies);
        return *this;
      }

      TransferPassDesc& SetDstBuffers(std::vector<BufferProxyId>&& _dstBufferProxies)
      {
        this->dst_buffer_proxies = std::move(_dstBufferProxies);
        return *this;
      }

      TransferPassDesc& SetRecordFunc(std::function<void(PassContext)> _recordFunc)
      {
        this->record_func = _recordFunc;
        return *this;
      }

      TransferPassDesc& SetProfilerInfo(uint32_t task_color, std::string task_name)
      {
        this->profiler_task_color = task_color;
        this->profiler_task_name = task_name;
        return *this;
      }

      std::vector<BufferProxyId> src_buffer_proxies;
      std::vector<ImageViewProxyId> src_image_view_proxies;

      std::vector<BufferProxyId> dst_buffer_proxies;
      std::vector<ImageViewProxyId> dst_image_view_proxies;

      std::function<void(PassContext)> record_func;

      std::string profiler_task_name;
      uint32_t profiler_task_color;
    };

    void AddPass(TransferPassDesc& transfer_pass_desc)
    {
      Task task;
      task.type = Task::Types::TransferPass;
      task.index = transfer_pass_descs.size();
      AddTask(task);

      transfer_pass_descs.emplace_back(transfer_pass_desc);
    }
    void AddComputePass(
      std::vector<BufferProxyId> inout_buffer_proxies,
      std::vector<ImageViewProxyId> input_image_view_proxies,
      std::function<void(PassContext)> record_func)
    {
      ComputePassDesc compute_pass_desc;
      compute_pass_desc.inout_storage_buffer_proxies = inout_buffer_proxies;
      compute_pass_desc.input_image_view_proxies = input_image_view_proxies;
      compute_pass_desc.record_func = record_func;

      AddPass(compute_pass_desc);
    }


    struct ImagePresentPassDesc
    {
      ImagePresentPassDesc &SetImage(ImageViewProxyId _presentImageViewProxyId)
      {
        this->present_image_view_proxy_id = _presentImageViewProxyId;
        return *this;
      }
      ImageViewProxyId present_image_view_proxy_id;
    };
    void AddPass(ImagePresentPassDesc &&image_present_desc)
    {
      Task task;
      task.type = Task::Types::ImagePresent;
      task.index = image_present_descs.size();
      AddTask(task);

      image_present_descs.push_back(image_present_desc);
    }
    void AddImagePresent(ImageViewProxyId present_image_view_proxy_id)
    {
      ImagePresentPassDesc image_present_desc;
      image_present_desc.present_image_view_proxy_id = present_image_view_proxy_id;

      AddPass(std::move(image_present_desc));
    }

    struct FrameSyncBeginPassDesc
    {
    };
    struct FrameSyncEndPassDesc
    {
    };

    void AddPass(FrameSyncBeginPassDesc &&frame_sync_begin_desc)
    {
      Task task;
      task.type = Task::Types::FrameSyncBegin;
      task.index = frame_sync_begin_descs.size();
      AddTask(task);

      frame_sync_begin_descs.push_back(frame_sync_begin_desc);
    }

    void AddPass(FrameSyncEndPassDesc&& frame_sync_end_desc)
    {
      Task task;
      task.type = Task::Types::FrameSyncEnd;
      task.index = frame_sync_end_descs.size();
      AddTask(task);

      frame_sync_end_descs.push_back(frame_sync_end_desc);
    }
    
    static void SubmitBarriers(vk::CommandBuffer command_buffer, Span<StateTracker::ImageBarrier> image_barriers, Span<StateTracker::BufferBarrier> buffer_barriers)
    {
      vk::PipelineStageFlags src_stage = {};
      vk::PipelineStageFlags dst_stage = {};

      std::vector<vk::ImageMemoryBarrier> vk_image_memory_barriers;
      for(auto image_barrier : image_barriers)
      {
        src_stage |= image_barrier.src_stage;
        dst_stage |= image_barrier.dst_stage;
        vk_image_memory_barriers.push_back(image_barrier.image_memory_barrier);
      }

      std::vector<vk::BufferMemoryBarrier> vk_buffer_memory_barriers;
      for(auto buffer_barrier : buffer_barriers)
      {
        src_stage |= buffer_barrier.src_stage;
        dst_stage |= buffer_barrier.dst_stage;
        vk_buffer_memory_barriers.push_back(buffer_barrier.buffer_memory_barrier);
      }
      
      if (image_barriers.size() > 0 || buffer_barriers.size() > 0)
        command_buffer.pipelineBarrier(src_stage, dst_stage, vk::DependencyFlags(), {}, vk_buffer_memory_barriers, vk_image_memory_barriers);
    }

    void Execute(vk::Device logical_device, vk::CommandPool transient_command_pool, legit::DescriptorSetCache *descriptor_set_cache, legit::ShaderMemoryPool *memory_pool, vk::CommandBuffer command_buffer, legit::CpuProfiler *cpu_profiler, legit::GpuProfiler *gpu_profiler)
    {
      ResolveImages();
      ResolveImageViews();
      ResolveBuffers();

      StateTracker state_tracker;
      
      for (size_t task_index = 0; task_index < tasks.size(); task_index++)
      {
        auto &task = tasks[task_index];
        switch (task.type)
        {
          case Task::Types::RenderPass:
          {
            auto &render_pass_desc = render_pass_descs[task.index];
            auto profiler_task = CreateProfilerTask(render_pass_desc);
            auto gpu_task = gpu_profiler->StartScopedTask(profiler_task.name, profiler_task.color, vk::PipelineStageFlagBits::eBottomOfPipe);
            auto cpu_task = cpu_profiler->StartScopedTask(profiler_task.name, profiler_task.color);

            RenderPassContext pass_context;
            pass_context.resolved_image_views.resize(image_view_proxies.GetSize(), nullptr);
            pass_context.resolved_buffers.resize(buffer_proxies.GetSize(), nullptr);

            for (auto &input_image_view_proxy : render_pass_desc.input_image_view_proxies)
            {
              pass_context.resolved_image_views[input_image_view_proxy.as_int] = GetResolvedImageView(task_index, input_image_view_proxy);
            }

            for (auto &inout_storage_image_proxy : render_pass_desc.inout_storage_image_proxies)
            {
              pass_context.resolved_image_views[inout_storage_image_proxy.as_int] = GetResolvedImageView(task_index, inout_storage_image_proxy);
            }

            for (auto &inout_buffer_proxy : render_pass_desc.inout_storage_buffer_proxies)
            {
              pass_context.resolved_buffers[inout_buffer_proxy.as_int] = GetResolvedBuffer(task_index, inout_buffer_proxy);
            }

            for (auto& vertex_buffer_proxy : render_pass_desc.vertex_buffer_proxies)
            {
              pass_context.resolved_buffers[vertex_buffer_proxy.as_int] = GetResolvedBuffer(task_index, vertex_buffer_proxy);
            }

            std::vector<StateTracker::ImageBarrier> image_barriers;
            for (auto input_image_view_proxy : render_pass_desc.input_image_view_proxies)
            {
              auto image_view = GetResolvedImageView(task_index, input_image_view_proxy);
              AppendVectors(image_barriers, state_tracker.TransitionImageAndCreateBarriers(image_view, ImageUsageTypes::GraphicsShaderRead));
            }

            for (auto &inout_storage_image_proxy : render_pass_desc.inout_storage_image_proxies)
            {
              auto image_view = GetResolvedImageView(task_index, inout_storage_image_proxy);
              AppendVectors(image_barriers, state_tracker.TransitionImageAndCreateBarriers(image_view, ImageUsageTypes::GraphicsShaderReadWrite));
            }

            for (auto color_attachment : render_pass_desc.color_attachments)
            {
              auto image_view = GetResolvedImageView(task_index, color_attachment.image_view_proxy_id);
              AppendVectors(image_barriers, state_tracker.TransitionImageAndCreateBarriers(image_view, ImageUsageTypes::ColorAttachment));
            }

            if(!(render_pass_desc.depth_attachment.image_view_proxy_id == ImageViewProxyId()))
            {
              auto image_view = GetResolvedImageView(task_index, render_pass_desc.depth_attachment.image_view_proxy_id);
              AppendVectors(image_barriers, state_tracker.TransitionImageAndCreateBarriers(image_view, ImageUsageTypes::DepthAttachment));
            }

            std::vector<StateTracker::BufferBarrier> buffer_barriers;
            for (auto vertex_buffer_proxy : render_pass_desc.vertex_buffer_proxies)
            {
              auto storage_buffer = GetResolvedBuffer(task_index, vertex_buffer_proxy);
              AppendVectors(buffer_barriers, state_tracker.TransitionBufferAndCreateBarriers(storage_buffer, BufferUsageTypes::VertexBuffer));
            }

            for (auto inout_buffer_proxy : render_pass_desc.inout_storage_buffer_proxies)
            {
              auto storage_buffer = GetResolvedBuffer(task_index, inout_buffer_proxy);
              AppendVectors(buffer_barriers, state_tracker.TransitionBufferAndCreateBarriers(storage_buffer, BufferUsageTypes::GraphicsShaderReadWrite));
            }

            SubmitBarriers(command_buffer, image_barriers, buffer_barriers);
            
            std::vector<FramebufferCache::Attachment> color_attachments;
            FramebufferCache::Attachment depth_attachment;

            legit::RenderPassCache::RenderPassKey render_pass_key;

            for (auto &attachment : render_pass_desc.color_attachments)
            {
              auto image_view = GetResolvedImageView(task_index, attachment.image_view_proxy_id);

              render_pass_key.color_attachment_descs.push_back({image_view->GetImageData()->GetFormat(), attachment.load_op, attachment.clear_value });
              color_attachments.push_back({ image_view, attachment.clear_value });
            }
            bool depth_present = !(render_pass_desc.depth_attachment.image_view_proxy_id == ImageViewProxyId());
            if (depth_present)
            {
              auto image_view = GetResolvedImageView(task_index, render_pass_desc.depth_attachment.image_view_proxy_id);

              render_pass_key.depth_attachment_desc = { image_view->GetImageData()->GetFormat(), render_pass_desc.depth_attachment.load_op, render_pass_desc.depth_attachment.clear_value };
              depth_attachment = { image_view, render_pass_desc.depth_attachment.clear_value };
            }
            else
            {
              render_pass_key.depth_attachment_desc.format = vk::Format::eUndefined;
            }

            auto render_pass = render_pass_cache.GetRenderPass(render_pass_key);
            pass_context.render_pass = render_pass;

            framebuffer_cache.BeginPass(command_buffer, color_attachments, depth_present ? (&depth_attachment) : nullptr, render_pass, render_pass_desc.render_area_extent);
            pass_context.command_buffer = command_buffer;
            render_pass_desc.record_func(pass_context);
            framebuffer_cache.EndPass(command_buffer);
          }break;
          case Task::Types::RenderPass2:
          {
            auto &render_pass_desc2 = render_pass_descs2[task.index];
            auto profiler_task = CreateProfilerTask(render_pass_desc2);
            auto gpu_task = gpu_profiler->StartScopedTask(profiler_task.name, profiler_task.color, vk::PipelineStageFlagBits::eBottomOfPipe);
            auto cpu_task = cpu_profiler->StartScopedTask(profiler_task.name, profiler_task.color);
            
            auto command_buffer_allocate_info = vk::CommandBufferAllocateInfo()
              .setCommandPool(transient_command_pool)
              .setLevel(vk::CommandBufferLevel::eSecondary)
              .setCommandBufferCount(1u);
            auto transient_command_buffer = logical_device.allocateCommandBuffers(command_buffer_allocate_info)[0];

            std::vector<StateTracker::ImageBarrier> image_barriers;
            std::vector<StateTracker::BufferBarrier> buffer_barriers;

            RenderPassContext2 pass_context([&](const PassContext2::DescriptorSetBindings &bindings)
            {
              std::vector<legit::DescriptorSetLayoutKey::UniformBufferId> uniform_buffer_ids;
              uniform_buffer_ids.resize(bindings.shader_data_set_info->GetUniformBuffersCount());
              bindings.shader_data_set_info->GetUniformBufferIds(uniform_buffer_ids.data());
              assert(uniform_buffer_ids.size() == bindings.uniform_bindings.size());
              
              auto uniforms = memory_pool->BeginSet(bindings.shader_data_set_info);
              size_t buf_index = 0;
              for(auto uniform_binding : bindings.uniform_bindings)
              {
                auto uniform_buffer_info = bindings.shader_data_set_info->GetUniformBufferInfo(uniform_buffer_ids[buf_index]);
                assert(uniform_binding.size == uniform_buffer_info.size);
                void *uniform_data = memory_pool->GetUniformBufferData(uniform_binding.name, uniform_binding.size);
                memcpy(uniform_data, uniform_binding.data, uniform_binding.size);
                buf_index++;
              }
              memory_pool->EndSet();

              auto descripto_set_bindings = legit::DescriptorSetBindings()
                .SetUniformBufferBindings(uniforms.uniform_buffer_bindings)
                .SetImageSamplerBindings(bindings.image_sampler_bindings)
                .SetTextureBindings(bindings.texture_bindings)
                .SetSamplerBindings(bindings.sampler_bindings)
                .SetStorageImageBindings(bindings.storage_image_bindings)
                .SetStorageBufferBindings(bindings.storage_buffer_bindings)
                .SetAccelerationStructureBindings(bindings.acceleration_structure_bindings);

              for (auto binding : bindings.image_sampler_bindings)
              {
                AppendVectors(image_barriers, state_tracker.TransitionImageAndCreateBarriers(binding.image_view, ImageUsageTypes::GraphicsShaderRead));
              }

              for (auto binding : bindings.texture_bindings)
              {
                AppendVectors(image_barriers, state_tracker.TransitionImageAndCreateBarriers(binding.image_view, ImageUsageTypes::GraphicsShaderRead));
              }

              for (auto &binding : bindings.storage_image_bindings)
              {
                for(const auto *image_view : binding.image_views)
                {
                  AppendVectors(image_barriers, state_tracker.TransitionImageAndCreateBarriers(image_view, ImageUsageTypes::GraphicsShaderReadWrite));
                }
              }

              for (auto storage_buffer : bindings.storage_buffer_bindings)
              {
                for(auto desc : storage_buffer.descriptors)
                {
                  AppendVectors(buffer_barriers, state_tracker.TransitionBufferAndCreateBarriers(desc.buffer, BufferUsageTypes::GraphicsShaderReadWrite));
                }
              }

              auto descriptor_set = descriptor_set_cache->GetDescriptorSet(*bindings.shader_data_set_info, descripto_set_bindings);
              std::vector<uint32_t> dynamic_offsets;
              if(bindings.uniform_bindings.size() > 0)
              {
                dynamic_offsets.push_back(uniforms.dynamic_offset);
              }
              transient_command_buffer.bindDescriptorSets(
                vk::PipelineBindPoint::eGraphics,
                bindings.pipeline_layout,
                bindings.set_index,
                { descriptor_set },
                dynamic_offsets);
            },
            [&](const legit::Buffer *indirect_buf)
            {
              AppendVectors(buffer_barriers, state_tracker.TransitionBufferAndCreateBarriers(indirect_buf, BufferUsageTypes::DrawIndirect));
              transient_command_buffer.drawIndirect(indirect_buf->GetHandle(), 0, 1, sizeof(uint32_t) * 4);
            });
            // for (auto storageBuffer : bindings.vertexBuffers)
            // {
            //   AppendVectors(bufferBarriers, stateTracker.TransitionBufferAndCreateBarriers(storageBuffer, BufferUsageTypes::VertexBuffer));
            // }

            for (auto color_attachment : render_pass_desc2.color_attachments)
            {
              auto image_view = color_attachment.image_view;
              AppendVectors(image_barriers, state_tracker.TransitionImageAndCreateBarriers(image_view, ImageUsageTypes::ColorAttachment));
            }

            if(auto image_view = render_pass_desc2.depth_attachment.image_view)
            {
              AppendVectors(image_barriers, state_tracker.TransitionImageAndCreateBarriers(image_view, ImageUsageTypes::DepthAttachment));
            }

            std::vector<FramebufferCache::Attachment> color_attachments;
            FramebufferCache::Attachment depth_attachment;

            legit::RenderPassCache::RenderPassKey render_pass_key;

            for (auto &attachment : render_pass_desc2.color_attachments)
            {
              render_pass_key.color_attachment_descs.push_back({attachment.image_view->GetImageData()->GetFormat(), attachment.load_op, attachment.clear_value });
              color_attachments.push_back({ attachment.image_view, attachment.clear_value });
            }
            if (auto image_view = render_pass_desc2.depth_attachment.image_view)
            {
              render_pass_key.depth_attachment_desc = { image_view->GetImageData()->GetFormat(), render_pass_desc2.depth_attachment.load_op, render_pass_desc2.depth_attachment.clear_value };
              depth_attachment = { image_view, render_pass_desc2.depth_attachment.clear_value };
            }
            else
            {
              render_pass_key.depth_attachment_desc.format = vk::Format::eUndefined;
            }

            auto render_pass = render_pass_cache.GetRenderPass(render_pass_key);
            pass_context.render_pass = render_pass;
            pass_context.command_buffer = transient_command_buffer;

            auto render_area_extent = render_pass_desc2.render_area_extent;
            if(render_area_extent.width == 0 && render_area_extent.height == 0)
            {
              if(color_attachments.size() > 0)
              {
                auto mip_size = color_attachments[0].image_view->GetBaseSize();
                render_area_extent = vk::Extent2D(mip_size.x, mip_size.y);
              }else
              {
                assert(depth_attachment.image_view);
                auto mip_size = depth_attachment.image_view->GetBaseSize();
                render_area_extent = vk::Extent2D(mip_size.x, mip_size.y);                
              }
            }
            
            auto pass_info = framebuffer_cache.GetPassInfo(color_attachments, render_pass_desc2.depth_attachment.image_view ? (&depth_attachment) : nullptr, render_pass, render_area_extent);
            auto inheritance_info = vk::CommandBufferInheritanceInfo()
              .setRenderPass(render_pass->GetHandle())
              .setFramebuffer(pass_info.framebuffer->GetHandle());
            auto one_time_begin_info = vk::CommandBufferBeginInfo()
              .setFlags(vk::CommandBufferUsageFlagBits::eRenderPassContinue)
              .setPInheritanceInfo(&inheritance_info);      
            pass_context.command_buffer.begin(one_time_begin_info);
            {
              pass_context.command_buffer.setViewport(0, { pass_info.viewport });
              pass_context.command_buffer.setScissor(0, { pass_info.scissor_rect });                
              render_pass_desc2.record_func(pass_context);
            }
            pass_context.command_buffer.end();            
            
            SubmitBarriers(command_buffer, image_barriers, buffer_barriers);

            framebuffer_cache.BeginPass(command_buffer, color_attachments, render_pass_desc2.depth_attachment.image_view ? (&depth_attachment) : nullptr, render_pass, render_area_extent, vk::SubpassContents::eSecondaryCommandBuffers);
            {
              command_buffer.executeCommands({pass_context.command_buffer});
            }
            framebuffer_cache.EndPass(command_buffer);
          }break;
          case Task::Types::ComputePass:
          {
            auto &compute_pass_desc = compute_pass_descs[task.index];
            auto profiler_task = CreateProfilerTask(compute_pass_desc);
            auto gpu_task = gpu_profiler->StartScopedTask(profiler_task.name, profiler_task.color, vk::PipelineStageFlagBits::eBottomOfPipe);
            auto cpu_task = cpu_profiler->StartScopedTask(profiler_task.name, profiler_task.color);

            PassContext pass_context;
            pass_context.resolved_image_views.resize(image_view_proxies.GetSize(), nullptr);
            pass_context.resolved_buffers.resize(buffer_proxies.GetSize(), nullptr);

            for (auto &input_image_view_proxy : compute_pass_desc.input_image_view_proxies)
            {
              pass_context.resolved_image_views[input_image_view_proxy.as_int] = GetResolvedImageView(task_index, input_image_view_proxy);
            }

            for (auto &inout_buffer_proxy : compute_pass_desc.inout_storage_buffer_proxies)
            {
              pass_context.resolved_buffers[inout_buffer_proxy.as_int] = GetResolvedBuffer(task_index, inout_buffer_proxy);
            }

            for (auto &inout_storage_image_proxy : compute_pass_desc.inout_storage_image_proxies)
            {
              pass_context.resolved_image_views[inout_storage_image_proxy.as_int] = GetResolvedImageView(task_index, inout_storage_image_proxy);
            }

            std::vector<StateTracker::ImageBarrier> image_barriers;
            for (auto input_image_view_proxy : compute_pass_desc.input_image_view_proxies)
            {
              auto image_view = GetResolvedImageView(task_index, input_image_view_proxy);
              AppendVectors(image_barriers, state_tracker.TransitionImageAndCreateBarriers(image_view, ImageUsageTypes::ComputeShaderRead));
            }

            for (auto &inout_storage_image_proxy : compute_pass_desc.inout_storage_image_proxies)
            {
              auto image_view = GetResolvedImageView(task_index, inout_storage_image_proxy);
              AppendVectors(image_barriers, state_tracker.TransitionImageAndCreateBarriers(image_view, ImageUsageTypes::ComputeShaderReadWrite));
            }

            std::vector<StateTracker::BufferBarrier> buffer_barriers;
            for (auto inout_buffer_proxy : compute_pass_desc.inout_storage_buffer_proxies)
            {
              auto storage_buffer = GetResolvedBuffer(task_index, inout_buffer_proxy);
              AppendVectors(buffer_barriers, state_tracker.TransitionBufferAndCreateBarriers(storage_buffer, BufferUsageTypes::ComputeShaderReadWrite));
            }

            SubmitBarriers(command_buffer, image_barriers, buffer_barriers);

            pass_context.command_buffer = command_buffer;
            if(compute_pass_desc.record_func)
              compute_pass_desc.record_func(pass_context);
          }break;
          case Task::Types::ComputePass2:
          {
            auto &compute_pass_desc2 = compute_pass_descs2[task.index];
            auto profiler_task = CreateProfilerTask(compute_pass_desc2);
            auto gpu_task = gpu_profiler->StartScopedTask(profiler_task.name, profiler_task.color, vk::PipelineStageFlagBits::eBottomOfPipe);
            auto cpu_task = cpu_profiler->StartScopedTask(profiler_task.name, profiler_task.color);
            
            auto command_buffer_allocate_info = vk::CommandBufferAllocateInfo()
              .setCommandPool(transient_command_pool)
              .setLevel(vk::CommandBufferLevel::eSecondary)
              .setCommandBufferCount(1u);
            auto transient_command_buffer = logical_device.allocateCommandBuffers(command_buffer_allocate_info)[0];

            std::vector<StateTracker::ImageBarrier> image_barriers;
            std::vector<StateTracker::BufferBarrier> buffer_barriers;

            ComputePassContext2 pass_context([&](const PassContext2::DescriptorSetBindings &bindings)
            {
              auto uniforms = memory_pool->BeginSet(bindings.shader_data_set_info);
              for(auto uniform_binding : bindings.uniform_bindings)
              {
                void *uniform_data = memory_pool->GetUniformBufferData(uniform_binding.name, uniform_binding.size);
                memcpy(uniform_data, uniform_binding.data, uniform_binding.size);
              }
              memory_pool->EndSet();

              auto descripto_set_bindings = legit::DescriptorSetBindings()
                .SetUniformBufferBindings(uniforms.uniform_buffer_bindings)
                .SetImageSamplerBindings(bindings.image_sampler_bindings)
                .SetTextureBindings(bindings.texture_bindings)
                .SetSamplerBindings(bindings.sampler_bindings)
                .SetStorageImageBindings(bindings.storage_image_bindings)
                .SetStorageBufferBindings(bindings.storage_buffer_bindings)
                .SetAccelerationStructureBindings(bindings.acceleration_structure_bindings);


              for (auto binding : bindings.image_sampler_bindings)
              {
                AppendVectors(image_barriers, state_tracker.TransitionImageAndCreateBarriers(binding.image_view, ImageUsageTypes::ComputeShaderRead));
              }

              for (auto binding : bindings.texture_bindings)
              {
                AppendVectors(image_barriers, state_tracker.TransitionImageAndCreateBarriers(binding.image_view, ImageUsageTypes::ComputeShaderRead));
              }

              for (auto &binding : bindings.storage_image_bindings)
              {
                for(const auto *image_view : binding.image_views)
                {
                  AppendVectors(image_barriers, state_tracker.TransitionImageAndCreateBarriers(image_view, ImageUsageTypes::ComputeShaderReadWrite));
                }
              }

              for (auto storage_buffer : bindings.storage_buffer_bindings)
              {
                for(auto desc : storage_buffer.descriptors)
                {
                  AppendVectors(buffer_barriers, state_tracker.TransitionBufferAndCreateBarriers(desc.buffer, BufferUsageTypes::ComputeShaderReadWrite));
                }
              }

              auto descriptor_set = descriptor_set_cache->GetDescriptorSet(*bindings.shader_data_set_info, descripto_set_bindings);

              std::vector<uint32_t> dynamic_offsets;
              if(bindings.uniform_bindings.size() > 0)
              {
                dynamic_offsets.push_back(uniforms.dynamic_offset);
              }
              transient_command_buffer.bindDescriptorSets(vk::PipelineBindPoint::eCompute, bindings.pipeline_layout, bindings.set_index, { descriptor_set }, dynamic_offsets);
            },
            [&](legit::Buffer *indirect_buf)
            {
              AppendVectors(buffer_barriers, state_tracker.TransitionBufferAndCreateBarriers(indirect_buf, BufferUsageTypes::DispatchIndirect));
              transient_command_buffer.dispatchIndirect(indirect_buf->GetHandle(), 0);
            });

            pass_context.command_buffer = transient_command_buffer;

            auto inheritance_info = vk::CommandBufferInheritanceInfo();
            auto one_time_begin_info = vk::CommandBufferBeginInfo()
              .setFlags(vk::CommandBufferUsageFlagBits::eOneTimeSubmit)
              .setPInheritanceInfo(&inheritance_info);      
            pass_context.command_buffer.begin(one_time_begin_info);
            {
              compute_pass_desc2.record_func(pass_context);
            }
            pass_context.command_buffer.end();            
            
            SubmitBarriers(command_buffer, image_barriers, buffer_barriers);

            command_buffer.executeCommands({pass_context.command_buffer});
          }break;
          case Task::Types::TransferPass:
          {
            auto& transfer_pass_desc = transfer_pass_descs[task.index];
            auto profiler_task = CreateProfilerTask(transfer_pass_desc);
            auto gpu_task = gpu_profiler->StartScopedTask(profiler_task.name, profiler_task.color, vk::PipelineStageFlagBits::eBottomOfPipe);
            auto cpu_task = cpu_profiler->StartScopedTask(profiler_task.name, profiler_task.color);

            PassContext pass_context;
            pass_context.resolved_image_views.resize(image_view_proxies.GetSize(), nullptr);
            pass_context.resolved_buffers.resize(buffer_proxies.GetSize(), nullptr);

            for (auto& src_image_view_proxy : transfer_pass_desc.src_image_view_proxies)
            {
              pass_context.resolved_image_views[src_image_view_proxy.as_int] = GetResolvedImageView(task_index, src_image_view_proxy);
            }
            for (auto& dst_image_view_proxy : transfer_pass_desc.dst_image_view_proxies)
            {
              pass_context.resolved_image_views[dst_image_view_proxy.as_int] = GetResolvedImageView(task_index, dst_image_view_proxy);
            }

            for (auto& src_buffer_proxy : transfer_pass_desc.src_buffer_proxies)
            {
              pass_context.resolved_buffers[src_buffer_proxy.as_int] = GetResolvedBuffer(task_index, src_buffer_proxy);
            }

            for (auto& dst_buffer_proxy : transfer_pass_desc.dst_buffer_proxies)
            {
              pass_context.resolved_buffers[dst_buffer_proxy.as_int] = GetResolvedBuffer(task_index, dst_buffer_proxy);
            }

            std::vector<StateTracker::ImageBarrier> image_barriers;
            for (auto src_image_view_proxy : transfer_pass_desc.src_image_view_proxies)
            {
              auto image_view = GetResolvedImageView(task_index, src_image_view_proxy);
              AppendVectors(image_barriers, state_tracker.TransitionImageAndCreateBarriers(image_view, ImageUsageTypes::TransferSrc));
            }

            for (auto dst_image_view_proxy : transfer_pass_desc.dst_image_view_proxies)
            {
              auto image_view = GetResolvedImageView(task_index, dst_image_view_proxy);
              AppendVectors(image_barriers, state_tracker.TransitionImageAndCreateBarriers(image_view, ImageUsageTypes::TransferDst));
            }

            std::vector<StateTracker::BufferBarrier> buffer_barriers;
            for (auto src_buffer_proxy : transfer_pass_desc.src_buffer_proxies)
            {
              auto storage_buffer = GetResolvedBuffer(task_index, src_buffer_proxy);
              AppendVectors(buffer_barriers, state_tracker.TransitionBufferAndCreateBarriers(storage_buffer, BufferUsageTypes::TransferSrc));
            }

            for (auto dst_buffer_proxy : transfer_pass_desc.dst_buffer_proxies)
            {
              auto storage_buffer = GetResolvedBuffer(task_index, dst_buffer_proxy);
              AppendVectors(buffer_barriers, state_tracker.TransitionBufferAndCreateBarriers(storage_buffer, BufferUsageTypes::TransferDst));
            }

            SubmitBarriers(command_buffer, image_barriers, buffer_barriers);

            pass_context.command_buffer = command_buffer;
            if (transfer_pass_desc.record_func)
              transfer_pass_desc.record_func(pass_context);
          }break;
          case Task::Types::ImagePresent:
          {
            auto image_pesent_desc = image_present_descs[task.index];
            auto profiler_task = CreateProfilerTask(image_pesent_desc);
            auto gpu_task = gpu_profiler->StartScopedTask(profiler_task.name, profiler_task.color, vk::PipelineStageFlagBits::eBottomOfPipe);
            auto cpu_task = cpu_profiler->StartScopedTask(profiler_task.name, profiler_task.color);

            std::vector<StateTracker::ImageBarrier> image_barriers;
            {
              auto image_view = GetResolvedImageView(task_index, image_pesent_desc.present_image_view_proxy_id);
              AppendVectors(image_barriers, state_tracker.TransitionImageAndCreateBarriers(image_view, ImageUsageTypes::Present));
            }

            std::vector<StateTracker::BufferBarrier> buffer_barriers;
            SubmitBarriers(command_buffer, image_barriers, buffer_barriers);
          }break;
          case Task::Types::FrameSyncBegin:
          {
            auto frame_sync_desc = frame_sync_begin_descs[task.index];
            auto profiler_task = CreateProfilerTask(frame_sync_desc);
            auto gpu_task = gpu_profiler->StartScopedTask(profiler_task.name, profiler_task.color, vk::PipelineStageFlagBits::eBottomOfPipe);
            auto cpu_task = cpu_profiler->StartScopedTask(profiler_task.name, profiler_task.color);

            std::vector<vk::ImageMemoryBarrier> image_barriers;
            vk::PipelineStageFlags src_stage = vk::PipelineStageFlagBits::eBottomOfPipe;
            vk::PipelineStageFlags dst_stage = vk::PipelineStageFlagBits::eTopOfPipe;

            auto memory_barrier = vk::MemoryBarrier();
            command_buffer.pipelineBarrier(src_stage, dst_stage, vk::DependencyFlags(), { memory_barrier }, {}, {});
          }break;
          case Task::Types::FrameSyncEnd:
          {
            auto frame_sync_desc = frame_sync_end_descs[task.index];
            auto profiler_task = CreateProfilerTask(frame_sync_desc);
            auto gpu_task = gpu_profiler->StartScopedTask(profiler_task.name, profiler_task.color, vk::PipelineStageFlagBits::eBottomOfPipe);
            auto cpu_task = cpu_profiler->StartScopedTask(profiler_task.name, profiler_task.color);

            std::vector<StateTracker::ImageBarrier> image_barriers;

            // Not transitioning any images into Undefined at the end of the frame if they're transitioned from Undefined next frame, because:
            
            // VUID-VkImageMemoryBarrier-oldLayout-01197
            // If srcQueueFamilyIndex and dstQueueFamilyIndex define a queue family ownership transfer or oldLayout and newLayout define an image layout transition,
            // oldLayout must be VK_IMAGE_LAYOUT_UNDEFINED or the current layout of the image subresources affected by the barrier

            for (auto image_view_proxy : image_view_proxies)
            {
              if(image_view_proxy.external_view != nullptr && image_view_proxy.external_usage_type != legit::ImageUsageTypes::Unknown && image_view_proxy.external_usage_type != legit::ImageUsageTypes::None)
              {
                AppendVectors(image_barriers, state_tracker.TransitionImageAndCreateBarriers(image_view_proxy.external_view, image_view_proxy.external_usage_type));
              }
            }
            
            for(auto &image_barrier : image_barriers)
            {
              image_barrier.src_stage |= vk::PipelineStageFlagBits::eBottomOfPipe;
              image_barrier.dst_stage |= vk::PipelineStageFlagBits::eTopOfPipe;
            }
            std::vector<StateTracker::BufferBarrier> buffer_barriers;
            SubmitBarriers(command_buffer, image_barriers, buffer_barriers);
          }break;
        }
      }

      render_pass_descs.clear();
      transfer_pass_descs.clear();
      image_present_descs.clear();
      frame_sync_begin_descs.clear();
      frame_sync_end_descs.clear();
      tasks.clear();
    }
    
  private:

    bool ImageViewContainsSubresource(const legit::ImageView *image_view, const legit::ImageData *image_data, uint32_t mip_level, uint32_t array_layer)
    {
      return (
        image_view->GetImageData() == image_data &&
        array_layer >= image_view->GetBaseArrayLayer() && array_layer < image_view->GetBaseArrayLayer() + image_view->GetArrayLayersCount() &&
        mip_level >= image_view->GetBaseMipLevel() && mip_level < image_view->GetBaseMipLevel() + image_view->GetMipLevelsCount());
    }

    ImageUsageTypes GetTaskImageSubresourceUsageType(size_t task_index, const legit::ImageData *image_data, uint32_t mip_level, uint32_t array_layer)
    {
      Task &task = tasks[task_index];
      switch (task.type)
      {
        case Task::Types::RenderPass:
        {
          auto &render_pass_desc = render_pass_descs[task.index];
          for (auto color_attachment : render_pass_desc.color_attachments)
          {
            auto attachment_image_view = GetResolvedImageView(task_index, color_attachment.image_view_proxy_id);
            if(ImageViewContainsSubresource(attachment_image_view, image_data, mip_level, array_layer))
              return ImageUsageTypes::ColorAttachment;
          }
          if (!(render_pass_desc.depth_attachment.image_view_proxy_id == ImageViewProxyId()))
          {
            auto attachment_image_view = GetResolvedImageView(task_index, render_pass_desc.depth_attachment.image_view_proxy_id);
            if (ImageViewContainsSubresource(attachment_image_view, image_data, mip_level, array_layer))
              return ImageUsageTypes::DepthAttachment;
          }
          for (auto image_view_proxy : render_pass_desc.input_image_view_proxies)
          {
            if(ImageViewContainsSubresource(GetResolvedImageView(task_index, image_view_proxy), image_data, mip_level, array_layer))
              return ImageUsageTypes::GraphicsShaderRead;
          }
          for (auto image_view_proxy : render_pass_desc.inout_storage_image_proxies)
          {
            if (ImageViewContainsSubresource(GetResolvedImageView(task_index, image_view_proxy), image_data, mip_level, array_layer))
              return ImageUsageTypes::GraphicsShaderReadWrite;
          }
        }break;
        case Task::Types::ComputePass:
        {
          auto &compute_pass_desc = compute_pass_descs[task.index];
          for (auto image_view_proxy : compute_pass_desc.input_image_view_proxies)
          {
            if (ImageViewContainsSubresource(GetResolvedImageView(task_index, image_view_proxy), image_data, mip_level, array_layer))
              return ImageUsageTypes::ComputeShaderRead;
          }
          for (auto image_view_proxy : compute_pass_desc.inout_storage_image_proxies)
          {
            if (ImageViewContainsSubresource(GetResolvedImageView(task_index, image_view_proxy), image_data, mip_level, array_layer))
              return ImageUsageTypes::ComputeShaderReadWrite;
          }
        }break;
        case Task::Types::TransferPass:
        {
          auto &transfer_pass_desc = transfer_pass_descs[task.index];
          for (auto src_image_view_proxy : transfer_pass_desc.src_image_view_proxies)
          {
            if (ImageViewContainsSubresource(GetResolvedImageView(task_index, src_image_view_proxy), image_data, mip_level, array_layer))
              return ImageUsageTypes::TransferSrc;
          }
          for (auto dst_image_view_proxy : transfer_pass_desc.dst_image_view_proxies)
          {
            if (ImageViewContainsSubresource(GetResolvedImageView(task_index, dst_image_view_proxy), image_data, mip_level, array_layer))
              return ImageUsageTypes::TransferDst;
          }
        }break;
        case Task::Types::ImagePresent:
        {
          auto &image_present_desc = image_present_descs[task.index];
          if (ImageViewContainsSubresource(GetResolvedImageView(task_index, image_present_desc.present_image_view_proxy_id), image_data, mip_level, array_layer))
            return ImageUsageTypes::Present;
        }break;
        default:{}
      }
      return ImageUsageTypes::None;
    }

    
    BufferUsageTypes GetTaskBufferUsageType(size_t task_index, const legit::Buffer *buffer)
    {
      Task &task = tasks[task_index];
      switch (task.type)
      {
        case Task::Types::RenderPass:
        {
          auto &render_pass_desc = render_pass_descs[task.index];
          for (auto storage_buffer_proxy : render_pass_desc.inout_storage_buffer_proxies)
          {
            auto storage_buffer = GetResolvedBuffer(task_index, storage_buffer_proxy);
            if (buffer->GetHandle() == storage_buffer->GetHandle())
              return BufferUsageTypes::GraphicsShaderReadWrite;
          }
          for (auto vertex_buffer_proxy : render_pass_desc.vertex_buffer_proxies)
          {
            auto vertex_buffer = GetResolvedBuffer(task_index, vertex_buffer_proxy);
            if (buffer->GetHandle() == vertex_buffer->GetHandle())
              return BufferUsageTypes::VertexBuffer;
          }
        }break;
        case Task::Types::ComputePass:
        {
          auto &compute_pass_desc = compute_pass_descs[task.index];
          for (auto storage_buffer_proxy : compute_pass_desc.inout_storage_buffer_proxies)
          {
            auto storage_buffer = GetResolvedBuffer(task_index, storage_buffer_proxy);
            if (buffer->GetHandle() == storage_buffer->GetHandle())
              return BufferUsageTypes::ComputeShaderReadWrite;
          }
        }break;

        case Task::Types::TransferPass:
        {
          auto& transfer_pass_desc = transfer_pass_descs[task.index];
          for (auto src_buffer_proxy : transfer_pass_desc.src_buffer_proxies)
          {
            auto src_buffer = GetResolvedBuffer(task_index, src_buffer_proxy);
            if (buffer->GetHandle() == src_buffer->GetHandle())
              return BufferUsageTypes::TransferSrc;
          }
          for (auto dst_buffer_proxy : transfer_pass_desc.dst_buffer_proxies)
          {
            auto dst_buffer = GetResolvedBuffer(task_index, dst_buffer_proxy);
            if (buffer->GetHandle() == dst_buffer->GetHandle())
              return BufferUsageTypes::TransferSrc;
          }
        }break;
        default: {}
      }
      return BufferUsageTypes::None;
    }

    ImageUsageTypes GetLastImageSubresourceUsageType(size_t task_index, const legit::ImageData *image_data, uint32_t mip_level, uint32_t array_layer)
    {
      for (size_t task_offset = 0; task_offset < task_index; task_offset++)
      {
        size_t prev_task_index = task_index - task_offset - 1;
        auto usage_type = GetTaskImageSubresourceUsageType(prev_task_index, image_data, mip_level, array_layer);
        if (usage_type != ImageUsageTypes::None)
          return usage_type;
      }

      for (auto &image_view_proxy : image_view_proxies)
      {
        if (image_view_proxy.type == ImageViewProxy::Types::External && image_view_proxy.external_view->GetImageData() == image_data)
        {
          return image_view_proxy.external_usage_type;
        }
      }
      return ImageUsageTypes::None;
    }

    /*ImageUsageTypes GetNextImageSubresourceUsageType(size_t taskIndex, legit::ImageData *imageData, uint32_t mipLevel, uint32_t arrayLayer)
    {
      for (size_t nextTaskIndex = taskIndex + 1; nextTaskIndex < tasks.size(); nextTaskIndex++)
      {
        auto usageType = GetTaskImageSubresourceUsageType(nextTaskIndex, imageData, mipLevel, arrayLayer);
        if (usageType != ImageUsageTypes::Undefined)
          return usageType;
      }
      for (auto &imageViewProxy : imageViewProxies)
      {
        if (imageViewProxy.type == ImageViewProxy::Types::External && imageViewProxy.externalView->GetImageData() == imageData)
        {
          return imageViewProxy.externalUsageType;
        }
      }
      return ImageUsageTypes::Undefined;
    }*/

    BufferUsageTypes GetLastBufferUsageType(size_t task_index, const legit::Buffer *buffer)
    {
      for (size_t task_offset = 1; task_offset < task_index; task_offset++)
      {
        size_t prev_task_index = task_index - task_offset;
        auto usage_type = GetTaskBufferUsageType(prev_task_index, buffer);
        if (usage_type != BufferUsageTypes::None)
          return usage_type;
      }
      return BufferUsageTypes::None;
    }

    /*BufferUsageTypes GetNextBufferUsageType(size_t taskIndex, legit::Buffer *buffer)
    {
      for (size_t nextTaskIndex = taskIndex + 1; nextTaskIndex < tasks.size(); nextTaskIndex++)
      {
        auto usageType = GetTaskBufferUsageType(nextTaskIndex, buffer);
        if (usageType != BufferUsageTypes::Undefined)
          return usageType;
      }
      return BufferUsageTypes::Undefined;
    }*/

    void FlushImageTransitionBarriers(const legit::ImageData *image_data, vk::ImageSubresourceRange range, ImageUsageTypes src_usage_type, ImageUsageTypes dst_usage_type, vk::PipelineStageFlags &src_stage, vk::PipelineStageFlags &dst_stage, std::vector<vk::ImageMemoryBarrier> &image_barriers)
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
        src_stage |= src_image_access_pattern.stage;
        dst_stage |= dst_image_access_pattern.stage;
        image_barriers.push_back(image_barrier);
      }
    }

    void AddImageTransitionBarriers(const legit::ImageView *image_view, ImageUsageTypes dst_usage_type, size_t dst_task_index, vk::PipelineStageFlags &src_stage, vk::PipelineStageFlags &dst_stage, std::vector<vk::ImageMemoryBarrier> &image_barriers)
    {
      auto range = vk::ImageSubresourceRange()
        .setAspectMask(image_view->GetImageData()->GetAspectFlags());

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
          auto last_usage_type = GetLastImageSubresourceUsageType(dst_task_index, image_view->GetImageData(), mip_level, array_layer);
          if (prev_subresource_usage_type != last_usage_type)
          {
            FlushImageTransitionBarriers(image_view->GetImageData(), range, prev_subresource_usage_type, dst_usage_type, src_stage, dst_stage, image_barriers);
            range
              .setBaseMipLevel(mip_level)
              .setLevelCount(0);
            prev_subresource_usage_type = last_usage_type;
          }
          range.levelCount++;
        }
        FlushImageTransitionBarriers(image_view->GetImageData(), range, prev_subresource_usage_type, dst_usage_type, src_stage, dst_stage, image_barriers);
      }
    }


    void FlushBufferTransitionBarriers(const legit::Buffer *buffer, BufferUsageTypes src_usage_type, BufferUsageTypes dst_usage_type, vk::PipelineStageFlags &src_stage, vk::PipelineStageFlags &dst_stage, std::vector<vk::BufferMemoryBarrier> &buffer_barriers)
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
        src_stage |= src_buffer_access_pattern.stage;
        dst_stage |= dst_buffer_access_pattern.stage;
        buffer_barriers.push_back(buffer_barrier);
      }
    }

    void AddBufferBarriers(const legit::Buffer *buffer, BufferUsageTypes dst_usage_type, size_t dst_task_index, vk::PipelineStageFlags &src_stage, vk::PipelineStageFlags &dst_stage, std::vector<vk::BufferMemoryBarrier> &buffer_barriers)
    {
      auto last_usage_type = GetLastBufferUsageType(dst_task_index, buffer);
      FlushBufferTransitionBarriers(buffer, last_usage_type, dst_usage_type, src_stage, dst_stage, buffer_barriers);
    }

    struct ImageProxy
    {
      enum struct Types
      {
        Transient,
        External
      };

      ImageCache::ImageKey image_key;
      legit::ImageData *external_image;

      legit::ImageData *resolved_image;

      Types type;
    };


    ImageCache image_cache;

    ImageProxyPool image_proxies;
    void ResolveImages()
    {
      image_cache.Release();

      for (auto &image_proxy : image_proxies)
      {
        switch (image_proxy.type)
        {
          case ImageProxy::Types::External:
          {
            image_proxy.resolved_image = image_proxy.external_image;
          }break;
          case ImageProxy::Types::Transient:
          {
            image_proxy.resolved_image = image_cache.GetImage(image_proxy.image_key);
          }break;
        }
      }

      image_cache.PurgeUnused();
    }
    legit::ImageData *GetResolvedImage(size_t task_index, ImageProxyId image_proxy)
    {
      return image_proxies.Get(image_proxy).resolved_image;
    }

    struct ImageViewProxy
    {
      enum struct Types
      {
        Transient,
        External
      };
      bool Contains(const ImageViewProxy &other)
      {
        if (type == Types::Transient && subresource_range.Contains(other.subresource_range) && type == other.type && image_proxy_id == other.image_proxy_id)
        {
          return true;
        }

        if (type == Types::External && external_view == other.external_view)
        {
          return true;
        }
        return false;
      }
      ImageProxyId image_proxy_id;
      ImageSubresourceRange subresource_range;

      legit::ImageView *external_view;
      legit::ImageUsageTypes external_usage_type;

      legit::ImageView *resolved_image_view;
      std::string debug_name;

      Types type;
    };

    ImageViewCache image_view_cache;
    ImageViewProxyPool image_view_proxies;
    void ResolveImageViews()
    {
      for (auto &image_view_proxy : image_view_proxies)
      {
        switch (image_view_proxy.type)
        {
          case ImageViewProxy::Types::External:
          {
            image_view_proxy.resolved_image_view = image_view_proxy.external_view;
          }break;
          case ImageViewProxy::Types::Transient:
          {
            ImageViewCache::ImageViewKey image_view_key;
            image_view_key.image = GetResolvedImage(0, image_view_proxy.image_proxy_id);
            image_view_key.subresource_range = image_view_proxy.subresource_range;
            image_view_key.debug_name = image_view_proxy.debug_name + "[img: " + image_proxies.Get(image_view_proxy.image_proxy_id).image_key.debug_name + "]";

            image_view_proxy.resolved_image_view = image_view_cache.GetImageView(image_view_key);
          }break;
        }
      }
    }
    legit::ImageView *GetResolvedImageView(size_t task_index, ImageViewProxyId image_view_proxy_id)
    {
      return image_view_proxies.Get(image_view_proxy_id).resolved_image_view;
    }

    struct BufferProxy
    {
      enum struct Types
      {
        Transient,
        External
      };

      BufferCache::BufferKey buffer_key;
      legit::Buffer *external_buffer;

      legit::Buffer *resolved_buffer;

      Types type;
    };

    BufferCache buffer_cache;
    BufferProxyPool buffer_proxies;
    void ResolveBuffers()
    {
      buffer_cache.Release();

      for (auto &buffer_proxy : buffer_proxies)
      {
        switch (buffer_proxy.type)
        {
          case BufferProxy::Types::External:
          {
            buffer_proxy.resolved_buffer = buffer_proxy.external_buffer;
          }break;
          case BufferProxy::Types::Transient:
          {
            buffer_proxy.resolved_buffer = buffer_cache.GetBuffer(buffer_proxy.buffer_key);
          }break;
        }
      }
      buffer_cache.PurgeUnused();
    }
    legit::Buffer *GetResolvedBuffer(size_t task_index, BufferProxyId buffer_proxy_id)
    {
      return buffer_proxies.Get(buffer_proxy_id).resolved_buffer;
    }



    std::vector<RenderPassDesc> render_pass_descs;
    std::vector<RenderPassDesc2> render_pass_descs2;
    std::vector<ComputePassDesc> compute_pass_descs;
    std::vector<ComputePassDesc2> compute_pass_descs2;
    std::vector<TransferPassDesc> transfer_pass_descs;


    std::vector<ImagePresentPassDesc> image_present_descs;
    std::vector<FrameSyncBeginPassDesc> frame_sync_begin_descs;
    std::vector<FrameSyncEndPassDesc> frame_sync_end_descs;

    struct Task
    {
      enum struct Types
      {
        RenderPass,
        RenderPass2,
        ComputePass,
        ComputePass2,
        TransferPass,
        ImagePresent,
        FrameSyncBegin,
        FrameSyncEnd
      };
      Types type;
      size_t index;
    };
    std::vector<Task> tasks;
    void AddTask(Task task)
    {
      tasks.push_back(task);
    }

    legit::ProfilerTask CreateProfilerTask(const RenderPassDesc &render_pass_desc)
    {
      legit::ProfilerTask task;
      task.start_time = -1.0f;
      task.end_time = -1.0f;
      task.name = render_pass_desc.profiler_task_name;
      task.color = render_pass_desc.profiler_task_color;
      return task;
    }
    legit::ProfilerTask CreateProfilerTask(const RenderPassDesc2 &render_pass_desc2)
    {
      legit::ProfilerTask task;
      task.start_time = -1.0f;
      task.end_time = -1.0f;
      task.name = render_pass_desc2.profiler_task_name;
      task.color = render_pass_desc2.profiler_task_color;
      return task;
    }    
    legit::ProfilerTask CreateProfilerTask(const ComputePassDesc &compute_pass_desc)
    {
      legit::ProfilerTask task;
      task.start_time = -1.0f;
      task.end_time = -1.0f;
      task.name = compute_pass_desc.profiler_task_name;
      task.color = compute_pass_desc.profiler_task_color;
      return task;
    }
    legit::ProfilerTask CreateProfilerTask(const ComputePassDesc2 &compute_pass_desc2)
    {
      legit::ProfilerTask task;
      task.start_time = -1.0f;
      task.end_time = -1.0f;
      task.name = compute_pass_desc2.profiler_task_name;
      task.color = compute_pass_desc2.profiler_task_color;
      return task;
    }
    legit::ProfilerTask CreateProfilerTask(const TransferPassDesc& transfer_pass_desc)
    {
      legit::ProfilerTask task;
      task.start_time = -1.0f;
      task.end_time = -1.0f;
      task.name = transfer_pass_desc.profiler_task_name;
      task.color = transfer_pass_desc.profiler_task_color;
      return task;
    }
    legit::ProfilerTask CreateProfilerTask(const ImagePresentPassDesc &image_present_pass_desc)
    {
      legit::ProfilerTask task;
      task.start_time = -1.0f;
      task.end_time = -1.0f;
      task.name = "ImagePresent";
      task.color = glm::packUnorm4x8(glm::vec4(0.0f, 1.0f, 0.5f, 1.0f));
      return task;
    }

    legit::ProfilerTask CreateProfilerTask(const FrameSyncBeginPassDesc& frame_sync_begin_pass_desc)
    {
      legit::ProfilerTask task;
      task.start_time = -1.0f;
      task.end_time = -1.0f;
      task.name = "FrameSyncBegin";
      task.color = glm::packUnorm4x8(glm::vec4(0.0f, 0.5f, 1.0f, 1.0f));
      return task;
    }
    legit::ProfilerTask CreateProfilerTask(const FrameSyncEndPassDesc& frame_sync_end_pass_desc)
    {
      legit::ProfilerTask task;
      task.start_time = -1.0f;
      task.end_time = -1.0f;
      task.name = "FrameSyncEnd";
      task.color = glm::packUnorm4x8(glm::vec4(0.0f, 0.5f, 1.0f, 1.0f));
      return task;
    }

    RenderPassCache render_pass_cache;
    FramebufferCache framebuffer_cache;

    vk::Device logical_device;
    vk::PhysicalDevice physical_device;
    vk::detail::DispatchLoaderDynamic loader;
    size_t image_allocations = 0;
  };

}