namespace legit
{
  struct DescriptorSetBindings
  {
    std::vector<UniformBufferBinding> uniform_buffer_bindings;
    std::vector<ImageSamplerBinding> image_sampler_bindings;
    std::vector<TextureBinding> texture_bindings;
    std::vector<SamplerBinding> sampler_bindings;
    std::vector<StorageBufferBinding> storage_buffer_bindings;
    std::vector<StorageImageBinding> storage_image_bindings;
    std::vector<AccelerationStructureBinding> acceleration_structure_bindings;

    DescriptorSetBindings &SetUniformBufferBindings(std::vector<UniformBufferBinding> uniform_buffer_bindings)
    {
      this->uniform_buffer_bindings = uniform_buffer_bindings;
      return *this;
    }
    DescriptorSetBindings &SetImageSamplerBindings(std::vector<ImageSamplerBinding> image_sampler_bindings)
    {
      this->image_sampler_bindings = image_sampler_bindings;
      return *this;
    }
    DescriptorSetBindings &SetTextureBindings(std::vector<TextureBinding> texture_bindings)
    {
      this->texture_bindings = texture_bindings;
      return *this;
    }
    DescriptorSetBindings &SetSamplerBindings(std::vector<SamplerBinding> sampler_bindings)
    {
      this->sampler_bindings = sampler_bindings;
      return *this;
    }
    DescriptorSetBindings &SetStorageBufferBindings(std::vector<StorageBufferBinding> storage_buffer_bindings)
    {
      this->storage_buffer_bindings = storage_buffer_bindings;
      return *this;
    }
    DescriptorSetBindings &SetStorageImageBindings(std::vector<StorageImageBinding> storage_image_bindings)
    {
      this->storage_image_bindings = storage_image_bindings;
      return *this;
    }
    DescriptorSetBindings &SetAccelerationStructureBindings(std::vector<AccelerationStructureBinding> acceleration_structure_bindings)
    {
      this->acceleration_structure_bindings = acceleration_structure_bindings;
      return *this;
    }
  };
  class DescriptorSetCache
  {
  public:
    DescriptorSetCache(vk::Device _logicalDevice, bool enable_raytracing) :
      logical_device(_logicalDevice)
    {
      std::vector<vk::DescriptorPoolSize> pool_sizes;
      auto uniform_pool_size = vk::DescriptorPoolSize()
        .setDescriptorCount(1000)
        .setType(vk::DescriptorType::eUniformBufferDynamic);
      pool_sizes.push_back(uniform_pool_size);

      auto image_sampler_pool_size = vk::DescriptorPoolSize()
        .setDescriptorCount(1000)
        .setType(vk::DescriptorType::eCombinedImageSampler);
      pool_sizes.push_back(image_sampler_pool_size);

      auto texture_pool_size = vk::DescriptorPoolSize()
        .setDescriptorCount(1000)
        .setType(vk::DescriptorType::eSampledImage);
      pool_sizes.push_back(texture_pool_size);

      auto sampler_size = vk::DescriptorPoolSize()
        .setDescriptorCount(1000)
        .setType(vk::DescriptorType::eSampler);
      pool_sizes.push_back(sampler_size);

      auto storage_pool_size = vk::DescriptorPoolSize()
        .setDescriptorCount(1000)
        .setType(vk::DescriptorType::eStorageBuffer);
      pool_sizes.push_back(storage_pool_size);

      auto storage_image_pool_size = vk::DescriptorPoolSize()
        .setDescriptorCount(1000)
        .setType(vk::DescriptorType::eStorageImage);
      pool_sizes.push_back(storage_image_pool_size);

      if(enable_raytracing)
      {
        auto acceleration_structure_pool_size = vk::DescriptorPoolSize()
          .setDescriptorCount(1000)
          .setType(vk::DescriptorType::eAccelerationStructureKHR);
        pool_sizes.push_back(acceleration_structure_pool_size);
      }

      auto pool_create_info = vk::DescriptorPoolCreateInfo()
        .setMaxSets(1000)
        .setPoolSizeCount(uint32_t(pool_sizes.size()))
        .setFlags(vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet)
        .setPPoolSizes(pool_sizes.data());
      descriptor_pool = logical_device.createDescriptorPoolUnique(pool_create_info);
    }
    vk::DescriptorSetLayout GetDescriptorSetLayout(const legit::DescriptorSetLayoutKey &descriptor_set_layout_key)
    {
      auto &descriptor_set_layout = descriptor_set_layout_cache[descriptor_set_layout_key];

      if (!descriptor_set_layout)
      {
        std::vector<vk::DescriptorSetLayoutBinding> layout_bindings;

        std::vector<legit::DescriptorSetLayoutKey::UniformBufferId> uniform_buffer_ids;
        uniform_buffer_ids.resize(descriptor_set_layout_key.GetUniformBuffersCount());
        descriptor_set_layout_key.GetUniformBufferIds(uniform_buffer_ids.data());

        for (auto uniform_buffer_id : uniform_buffer_ids)
        {
          auto buffer_info = descriptor_set_layout_key.GetUniformBufferInfo(uniform_buffer_id);
          auto buffer_layout_binding = vk::DescriptorSetLayoutBinding()
            .setBinding(buffer_info.shader_binding_index)
            .setDescriptorCount(1) //if this is an array of buffers
            .setDescriptorType(vk::DescriptorType::eUniformBufferDynamic)
            .setStageFlags(buffer_info.stage_flags);
          layout_bindings.push_back(buffer_layout_binding);
        }

        std::vector<legit::DescriptorSetLayoutKey::StorageBufferId> storage_buffer_ids;
        storage_buffer_ids.resize(descriptor_set_layout_key.GetStorageBuffersCount());
        descriptor_set_layout_key.GetStorageBufferIds(storage_buffer_ids.data());

        for (auto storage_buffer_id : storage_buffer_ids)
        {
          auto buffer_info = descriptor_set_layout_key.GetStorageBufferInfo(storage_buffer_id);
          auto buffer_layout_binding = vk::DescriptorSetLayoutBinding()
            .setBinding(buffer_info.shader_binding_index)
            .setDescriptorCount(buffer_info.count)
            .setDescriptorType(vk::DescriptorType::eStorageBuffer)
            .setStageFlags(buffer_info.stage_flags);
          layout_bindings.push_back(buffer_layout_binding);
        }

        std::vector<legit::DescriptorSetLayoutKey::ImageSamplerId> image_sampler_ids;
        image_sampler_ids.resize(descriptor_set_layout_key.GetImageSamplersCount());
        descriptor_set_layout_key.GetImageSamplerIds(image_sampler_ids.data());

        for (auto image_sampler_id : image_sampler_ids)
        {
          auto image_sampler_info = descriptor_set_layout_key.GetImageSamplerInfo(image_sampler_id);

          auto image_sampler_layout_binding = vk::DescriptorSetLayoutBinding()
            .setBinding(image_sampler_info.shader_binding_index)
            .setDescriptorCount(1) //if this is an array of image samplers
            .setDescriptorType(vk::DescriptorType::eCombinedImageSampler)
            .setStageFlags(image_sampler_info.stage_flags);
          layout_bindings.push_back(image_sampler_layout_binding);
        }
        
        std::vector<legit::DescriptorSetLayoutKey::TextureId> texture_ids;
        texture_ids.resize(descriptor_set_layout_key.GetTexturesCount());
        descriptor_set_layout_key.GetTextureIds(texture_ids.data());

        for (auto texture_id : texture_ids)
        {
          auto texture_info = descriptor_set_layout_key.GetTextureInfo(texture_id);

          auto texture_layout_binding = vk::DescriptorSetLayoutBinding()
            .setBinding(texture_info.shader_binding_index)
            .setDescriptorCount(1) //if this is an array of image samplers
            .setDescriptorType(vk::DescriptorType::eSampledImage)
            .setStageFlags(texture_info.stage_flags);
          layout_bindings.push_back(texture_layout_binding);
        }
        
        std::vector<legit::DescriptorSetLayoutKey::SamplerId> sampler_ids;
        sampler_ids.resize(descriptor_set_layout_key.GetSamplersCount());
        descriptor_set_layout_key.GetSamplerIds(sampler_ids.data());

        for (auto sampler_id : sampler_ids)
        {
          auto sampler_info = descriptor_set_layout_key.GetSamplerInfo(sampler_id);

          auto sampler_layout_binding = vk::DescriptorSetLayoutBinding()
            .setBinding(sampler_info.shader_binding_index)
            .setDescriptorCount(1) //if this is an array of image samplers
            .setDescriptorType(vk::DescriptorType::eSampler)
            .setStageFlags(sampler_info.stage_flags);
          layout_bindings.push_back(sampler_layout_binding);
        }


        std::vector<legit::DescriptorSetLayoutKey::StorageImageId> storage_image_ids;
        storage_image_ids.resize(descriptor_set_layout_key.GetStorageImagesCount());
        descriptor_set_layout_key.GetStorageImageIds(storage_image_ids.data());

        for (auto storage_image_id : storage_image_ids)
        {
          auto image_info = descriptor_set_layout_key.GetStorageImageInfo(storage_image_id);
          auto image_layout_binding = vk::DescriptorSetLayoutBinding()
            .setBinding(image_info.shader_binding_index)
            .setDescriptorCount(1) //if this is an array of buffers
            .setDescriptorType(vk::DescriptorType::eStorageImage)
            .setStageFlags(image_info.stage_flags);
          layout_bindings.push_back(image_layout_binding);
        }
        
        std::vector<legit::DescriptorSetLayoutKey::AccelerationStructureId> acceleration_structure_ids;
        acceleration_structure_ids.resize(descriptor_set_layout_key.GetAccelerationStructuresCount());
        descriptor_set_layout_key.GetAccelerationStructureIds(acceleration_structure_ids.data());

        for (auto acceleration_structure_id : acceleration_structure_ids)
        {
          auto image_info = descriptor_set_layout_key.GetAccelerationStructureInfo(acceleration_structure_id);
          auto image_layout_binding = vk::DescriptorSetLayoutBinding()
            .setBinding(image_info.shader_binding_index)
            .setDescriptorCount(1)
            .setDescriptorType(vk::DescriptorType::eAccelerationStructureKHR)
            .setStageFlags(image_info.stage_flags);
          layout_bindings.push_back(image_layout_binding);
        }

        auto descriptor_layout_info = vk::DescriptorSetLayoutCreateInfo()
          .setBindingCount(uint32_t(layout_bindings.size()))
          .setPBindings(layout_bindings.data());

        descriptor_set_layout = logical_device.createDescriptorSetLayoutUnique(descriptor_layout_info);
      }
      return descriptor_set_layout.get();
    }

    vk::DescriptorSet GetDescriptorSet(
      legit::DescriptorSetLayoutKey set_layout_key,
      const std::vector<UniformBufferBinding> &uniform_buffer_bindings,
      const std::vector<StorageBufferBinding> &storage_buffer_bindings,
      const std::vector<ImageSamplerBinding> &image_sampler_bindings)
    {
      auto set_bindings = legit::DescriptorSetBindings()
        .SetUniformBufferBindings(uniform_buffer_bindings)
        .SetStorageBufferBindings(storage_buffer_bindings)
        .SetImageSamplerBindings(image_sampler_bindings);
      return GetDescriptorSet(set_layout_key, set_bindings);
    }
    vk::DescriptorSet GetDescriptorSet(legit::DescriptorSetLayoutKey set_layout_key, const legit::DescriptorSetBindings &set_bindings)
    {
      DescriptorSetKey key;
      key.bindings = set_bindings;
      key.layout = GetDescriptorSetLayout(set_layout_key);
      
      auto &descriptor_set = descriptor_set_cache[key];
      if (!descriptor_set)
      {
        auto set_alloc_info = vk::DescriptorSetAllocateInfo()
          .setDescriptorPool(this->descriptor_pool.get())
          .setDescriptorSetCount(1)
          .setPSetLayouts(&key.layout);

        descriptor_set = std::move(logical_device.allocateDescriptorSetsUnique(set_alloc_info)[0]);

        std::vector<vk::WriteDescriptorSet> set_writes;

        assert(set_layout_key.GetUniformBuffersCount() == set_bindings.uniform_buffer_bindings.size());
        std::vector<vk::DescriptorBufferInfo> uniform_buffer_infos(set_bindings.uniform_buffer_bindings.size()); //cannot be kept in local variable
        for (size_t uniform_buffer_index = 0; uniform_buffer_index < set_bindings.uniform_buffer_bindings.size(); uniform_buffer_index++)
        {
          auto &uniform_binding = set_bindings.uniform_buffer_bindings[uniform_buffer_index];

          {
            auto uniform_buffer_id = set_layout_key.GetUniformBufferId(uniform_binding.shader_binding_id);
            assert(uniform_buffer_id.IsValid());
            auto uniform_buffer_data = set_layout_key.GetUniformBufferInfo(uniform_buffer_id);
            assert(uniform_buffer_data.size == uniform_binding.size);
          }

          uniform_buffer_infos[uniform_buffer_index] = vk::DescriptorBufferInfo()
            .setBuffer(uniform_binding.buffer->GetHandle())
            .setOffset(uniform_binding.offset)
            .setRange(uniform_binding.size);

          auto set_write = vk::WriteDescriptorSet()
            .setDescriptorCount(1)
            .setDescriptorType(vk::DescriptorType::eUniformBufferDynamic)
            .setDstBinding(uniform_binding.shader_binding_id)
            .setDstSet(descriptor_set.get())
            .setPBufferInfo(&uniform_buffer_infos[uniform_buffer_index]);

          set_writes.push_back(set_write);
        }

        assert(set_bindings.image_sampler_bindings.size() == set_layout_key.GetImageSamplersCount());
        std::vector<vk::DescriptorImageInfo> image_sampler_infos(set_bindings.image_sampler_bindings.size());
        for (size_t image_sampler_index = 0; image_sampler_index < set_bindings.image_sampler_bindings.size(); image_sampler_index++)
        {
          auto &image_sampler_binding = set_bindings.image_sampler_bindings[image_sampler_index];

          {
            auto image_sampler_id = set_layout_key.GetImageSamplerId(image_sampler_binding.shader_binding_id);
            assert(image_sampler_id.IsValid());
            auto image_sampler_data = set_layout_key.GetImageSamplerInfo(image_sampler_id);
          }

          image_sampler_infos[image_sampler_index] = vk::DescriptorImageInfo()
            .setImageView(image_sampler_binding.image_view->GetHandle())
            .setSampler(image_sampler_binding.sampler->GetHandle())
            .setImageLayout(vk::ImageLayout::eShaderReadOnlyOptimal);

          //auto imageInfo 
          auto set_write = vk::WriteDescriptorSet()
            .setDescriptorCount(1)
            .setDescriptorType(vk::DescriptorType::eCombinedImageSampler)
            .setDstBinding(image_sampler_binding.shader_binding_id)
            .setDstSet(descriptor_set.get())
            .setPImageInfo(&image_sampler_infos[image_sampler_index]);

          set_writes.push_back(set_write);
        }

        assert(set_bindings.texture_bindings.size() == set_layout_key.GetTexturesCount());
        std::vector<vk::DescriptorImageInfo> texture_infos(set_bindings.texture_bindings.size());
        for (size_t texture_index = 0; texture_index < set_bindings.texture_bindings.size(); texture_index++)
        {
          auto &texture_binding = set_bindings.texture_bindings[texture_index];

          {
            auto texture_id = set_layout_key.GetTextureId(texture_binding.shader_binding_id);
            assert(texture_id.IsValid());
            auto texture_data = set_layout_key.GetTextureInfo(texture_id);
          }

          texture_infos[texture_index] = vk::DescriptorImageInfo()
            .setImageView(texture_binding.image_view->GetHandle())
            .setImageLayout(vk::ImageLayout::eShaderReadOnlyOptimal);

          //auto imageInfo 
          auto set_write = vk::WriteDescriptorSet()
            .setDescriptorCount(1)
            .setDescriptorType(vk::DescriptorType::eSampledImage)
            .setDstBinding(texture_binding.shader_binding_id)
            .setDstSet(descriptor_set.get())
            .setPImageInfo(&texture_infos[texture_index]);

          set_writes.push_back(set_write);
        }
        
        assert(set_bindings.sampler_bindings.size() == set_layout_key.GetSamplersCount());
        std::vector<vk::DescriptorImageInfo> sampler_infos(set_bindings.sampler_bindings.size());
        for (size_t sampler_index = 0; sampler_index < set_bindings.sampler_bindings.size(); sampler_index++)
        {
          auto &sampler_binding = set_bindings.sampler_bindings[sampler_index];

          {
            auto sampler_id = set_layout_key.GetSamplerId(sampler_binding.shader_binding_id);
            assert(sampler_id.IsValid());
            auto sampler_data = set_layout_key.GetSamplerInfo(sampler_id);
          }

          sampler_infos[sampler_index] = vk::DescriptorImageInfo()
            .setSampler(sampler_binding.sampler->GetHandle())
            .setImageLayout(vk::ImageLayout::eShaderReadOnlyOptimal);

          //auto imageInfo 
          auto set_write = vk::WriteDescriptorSet()
            .setDescriptorCount(1)
            .setDescriptorType(vk::DescriptorType::eSampler)
            .setDstBinding(sampler_binding.shader_binding_id)
            .setDstSet(descriptor_set.get())
            .setPImageInfo(&sampler_infos[sampler_index]);

          set_writes.push_back(set_write);
        }        
        
        assert(set_bindings.storage_buffer_bindings.size() == set_layout_key.GetStorageBuffersCount());

        size_t buffer_infos_count = 0;
        for (size_t storage_buffer_index = 0; storage_buffer_index < set_bindings.storage_buffer_bindings.size(); storage_buffer_index++)
        {
          buffer_infos_count += set_bindings.storage_buffer_bindings[storage_buffer_index].descriptors.size();
        }
        std::vector<vk::DescriptorBufferInfo> storage_buffer_infos(buffer_infos_count);

        size_t buffer_info_start = 0;
        for (size_t storage_buffer_index = 0; storage_buffer_index < set_bindings.storage_buffer_bindings.size(); storage_buffer_index++)
        {
          auto &storage_binding = set_bindings.storage_buffer_bindings[storage_buffer_index];

          {
            auto storage_buffer_id = set_layout_key.GetStorageBufferId(storage_binding.shader_binding_id);
            assert(storage_buffer_id.IsValid());
            auto storage_buffer_data = set_layout_key.GetStorageBufferInfo(storage_buffer_id);
            //assert(storageBufferData.size == storageBinding.size);
          }

          for(size_t desc_idx = 0; desc_idx < storage_binding.descriptors.size(); desc_idx++)
          {
            storage_buffer_infos[buffer_info_start + desc_idx] = vk::DescriptorBufferInfo()
              .setBuffer(storage_binding.descriptors[desc_idx].buffer->GetHandle())
              .setOffset(storage_binding.descriptors[desc_idx].offset)
              .setRange(storage_binding.descriptors[desc_idx].size);
          }
          auto set_write = vk::WriteDescriptorSet()
            .setDescriptorCount(storage_binding.descriptors.size())
            .setDescriptorType(vk::DescriptorType::eStorageBuffer)
            .setDstBinding(storage_binding.shader_binding_id)
            .setDstSet(descriptor_set.get())
            .setPBufferInfo(storage_buffer_infos.data() + buffer_info_start);
          buffer_info_start += storage_binding.descriptors.size();
          set_writes.push_back(set_write);
        }
        assert(buffer_info_start == buffer_infos_count);

        assert(set_bindings.storage_image_bindings.size() == set_layout_key.GetStorageImagesCount());
        
        size_t storage_image_views_count = 0;
        for (size_t storage_image_index = 0; storage_image_index < set_bindings.storage_image_bindings.size(); storage_image_index++)
        {
          storage_image_views_count += set_bindings.storage_image_bindings[storage_image_index].image_views.size();
        }
        
        std::vector<vk::DescriptorImageInfo> storage_image_infos(storage_image_views_count);
        size_t storage_image_views_start = 0;
        for (size_t storage_image_index = 0; storage_image_index < set_bindings.storage_image_bindings.size(); storage_image_index++)
        {
          auto &storage_binding = set_bindings.storage_image_bindings[storage_image_index];

          {
            auto storage_image_id = set_layout_key.GetStorageImageId(storage_binding.shader_binding_id);
            assert(storage_image_id.IsValid());
            auto storage_image_data = set_layout_key.GetStorageImageInfo(storage_image_id);
            //assert(storageImageData.format == storageBinding.format);
          }

          for(size_t arr_index = 0; arr_index < storage_binding.image_views.size(); arr_index++)
          {
            storage_image_infos[storage_image_views_start + arr_index] = vk::DescriptorImageInfo()
              .setImageView(storage_binding.image_views[arr_index]->GetHandle())
              .setImageLayout(vk::ImageLayout::eGeneral);
          }

          if(set_bindings.image_sampler_bindings.size() > 0)
            storage_image_infos[storage_image_index].setSampler(set_bindings.image_sampler_bindings[0].sampler->GetHandle());

          auto set_write = vk::WriteDescriptorSet()
            .setDescriptorCount(storage_binding.image_views.size())
            .setDescriptorType(vk::DescriptorType::eStorageImage)
            .setDstBinding(storage_binding.shader_binding_id)
            .setDstSet(descriptor_set.get())
            .setPImageInfo(storage_image_infos.data() + storage_image_views_start);

          set_writes.push_back(set_write);
          storage_image_views_start += storage_binding.image_views.size();
        }
        assert(storage_image_views_start == storage_image_views_count);
        
        assert(set_bindings.acceleration_structure_bindings.size() == set_layout_key.GetAccelerationStructuresCount());
        std::vector<vk::WriteDescriptorSetAccelerationStructureKHR> acceleration_structure_writes(set_bindings.acceleration_structure_bindings.size());
        std::vector<vk::AccelerationStructureKHR> acceleration_structure_array(set_bindings.acceleration_structure_bindings.size());
        for (size_t acceleration_structure_index = 0; acceleration_structure_index < set_bindings.acceleration_structure_bindings.size(); acceleration_structure_index++)
        {
          auto &acceleration_structure_binding = set_bindings.acceleration_structure_bindings[acceleration_structure_index];

          {
            auto acceleration_structure_id = set_layout_key.GetAccelerationStructureId(acceleration_structure_binding.shader_binding_id);
            assert(acceleration_structure_id.IsValid());
            auto acceleration_structure_data = set_layout_key.GetAccelerationStructureInfo(acceleration_structure_id);
            //assert(accelerationStructureData.format == storageBinding.format);
          }

          acceleration_structure_array[acceleration_structure_index] = acceleration_structure_binding.acceleration_structure->GetHandle();
          acceleration_structure_writes[acceleration_structure_index] = vk::WriteDescriptorSetAccelerationStructureKHR()
            .setAccelerationStructureCount(1)
            .setPAccelerationStructures(&acceleration_structure_array[acceleration_structure_index]);
            
          auto set_write = vk::WriteDescriptorSet()
            .setDescriptorCount(1)
            .setDescriptorType(vk::DescriptorType::eAccelerationStructureKHR)
            .setDstBinding(acceleration_structure_binding.shader_binding_id)
            .setDstSet(descriptor_set.get())
            .setPNext(&acceleration_structure_writes[acceleration_structure_index]);

          set_writes.push_back(set_write);
        }
        
        logical_device.updateDescriptorSets(set_writes, {});
      }
      return descriptor_set.get();
    }
    void Clear()
    {
      this->descriptor_set_cache.clear();
      this->descriptor_set_layout_cache.clear();
    }
  private:
    struct DescriptorSetKey
    {
      vk::DescriptorSetLayout layout;
      legit::DescriptorSetBindings bindings;
      bool operator < (const DescriptorSetKey &other) const
      {
        return
          std::tie(
            layout,
            bindings.uniform_buffer_bindings,
            bindings.image_sampler_bindings,
            bindings.texture_bindings,
            bindings.sampler_bindings,
            bindings.storage_buffer_bindings,
            bindings.storage_image_bindings,
            bindings.acceleration_structure_bindings) <
          std::tie(
            other.layout,
            other.bindings.uniform_buffer_bindings,
            other.bindings.image_sampler_bindings,
            other.bindings.texture_bindings,
            other.bindings.sampler_bindings,
            other.bindings.storage_buffer_bindings,
            other.bindings.storage_image_bindings,
            other.bindings.acceleration_structure_bindings);
      }
    };
    std::map<legit::DescriptorSetLayoutKey, vk::UniqueDescriptorSetLayout> descriptor_set_layout_cache;
    vk::UniqueDescriptorPool descriptor_pool;
    std::map<DescriptorSetKey, vk::UniqueDescriptorSet> descriptor_set_cache;
    vk::Device logical_device;
  };
}