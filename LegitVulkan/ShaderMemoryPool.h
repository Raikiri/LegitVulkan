namespace legit
{
  class ShaderMemoryPool
  {
  public:
    ShaderMemoryPool(uint32_t _alignment)
    {
      alignment = _alignment;
    }
    void MapBuffer(legit::Buffer *_buffer)
    {
      this->buffer = _buffer;
      dst_memory = buffer->Map();
      curr_offset = 0;
      curr_size = 0;
      curr_set_info = nullptr;
    }
    void UnmapBuffer()
    {
      buffer->Unmap();
      buffer = nullptr;
      dst_memory = nullptr;
    }
    legit::Buffer *GetBuffer()
    {
      return buffer;
    }
    struct SetDynamicUniformBindings
    {
      std::vector<UniformBufferBinding> uniform_buffer_bindings;
      uint32_t dynamic_offset;
    };
    SetDynamicUniformBindings BeginSet(const legit::DescriptorSetLayoutKey *set_info)
    {
      this->curr_set_info = set_info;
      curr_size += curr_set_info->GetTotalConstantBufferSize();
      curr_size = AlignSize(curr_size, alignment);

      SetDynamicUniformBindings dynamic_bindings;
      dynamic_bindings.dynamic_offset = curr_offset;

      std::vector<legit::DescriptorSetLayoutKey::UniformBufferId> uniform_buffer_ids;
      uniform_buffer_ids.resize(set_info->GetUniformBuffersCount());
      set_info->GetUniformBufferIds(uniform_buffer_ids.data());

      uint32_t set_uniform_total_size = 0;
      for (auto uniform_buffer_id : uniform_buffer_ids)
      {
        auto uniform_buffer_info = set_info->GetUniformBufferInfo(uniform_buffer_id);
        set_uniform_total_size += uniform_buffer_info.size;
        dynamic_bindings.uniform_buffer_bindings.push_back(legit::UniformBufferBinding(this->GetBuffer(), uniform_buffer_info.shader_binding_index, uniform_buffer_info.offset_in_set, uniform_buffer_info.size));
      }
      assert(curr_set_info->GetTotalConstantBufferSize() == set_uniform_total_size);

      return dynamic_bindings;
    }
    void EndSet()
    {
      curr_offset = curr_size;
      curr_set_info = nullptr;
    }

    void *GetUniformBufferData(legit::DescriptorSetLayoutKey::UniformBufferId uniform_buffer_id, size_t size)
    {
      auto buffer_info = curr_set_info->GetUniformBufferInfo(uniform_buffer_id);
      assert(buffer_info.size == size);
      size_t total_offset = curr_offset + buffer_info.offset_in_set;
      assert(total_offset + size <= curr_size);
      return ((char*)dst_memory + total_offset);
    }

    void *GetUniformBufferData(std::string buffer_name, size_t size)
    {
      auto buffer_id = curr_set_info->GetUniformBufferId(buffer_name);
      assert(!(buffer_id == legit::DescriptorSetLayoutKey::UniformBufferId()));
      return GetUniformBufferData(buffer_id, size);
    }

    template<typename BufferType>
    BufferType *GetUniformBufferData(legit::DescriptorSetLayoutKey::UniformBufferId uniform_buffer_id)
    {
      auto buffer_info = curr_set_info->GetUniformBufferInfo(uniform_buffer_id);
      size_t tmp = sizeof(BufferType);
      assert(buffer_info.size == sizeof(BufferType));
      size_t total_offset = curr_offset + buffer_info.offset_in_set;
      assert(total_offset + sizeof(BufferType) <= curr_size);
      return (BufferType*)((char*)dst_memory + total_offset);
    }

    template<typename BufferType>
    BufferType *GetUniformBufferData(std::string buffer_name)
    {
      auto buffer_id = curr_set_info->GetUniformBufferId(buffer_name);
      assert(!(buffer_id == legit::DescriptorSetLayoutKey::UniformBufferId()));
      return GetUniformBufferData<BufferType>(buffer_id);
    }

    template<typename UniformType>
    UniformType *GetUniformData(std::string uniform_name)
    {
      auto uniform_id = curr_set_info->GetUniformId(uniform_name);
      return GetUniformData<UniformType>(uniform_id);
    }

    template<typename UniformType>
    UniformType *GetUniformData(legit::DescriptorSetLayoutKey::UniformId uniform_id)
    {
      auto uniform_info = curr_set_info->GetUniformInfo(uniform_id);
      auto buffer_info = curr_set_info->GetUniformBufferInfo(uniform_info.uniform_buffer_id);

      size_t total_offset = curr_offset + buffer_info.offset_in_set + uniform_info.offset_in_binding;
      assert(total_offset + sizeof(UniformType) < curr_size);
      return (UniformType*)((char*)dst_memory + total_offset);
    }
  private:
    static uint32_t AlignSize(uint32_t size, uint32_t alignment)
    {
      uint32_t res_size = size;
      if (res_size % alignment != 0)
        res_size += (alignment - (res_size % alignment));
      return res_size;
    }
    uint32_t alignment;
    legit::Buffer *buffer;
    const legit::DescriptorSetLayoutKey *curr_set_info;
    void *dst_memory;
    uint32_t curr_offset;
    uint32_t curr_size;
  };
}