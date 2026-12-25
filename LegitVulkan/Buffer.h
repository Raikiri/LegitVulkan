namespace legit
{
  static uint32_t FindMemoryTypeIndex(vk::PhysicalDevice physical_device, uint32_t suitable_indices, vk::MemoryPropertyFlags memory_visibility)
  {
    vk::PhysicalDeviceMemoryProperties available_mem_properties = physical_device.getMemoryProperties();

    for (uint32_t i = 0; i < available_mem_properties.memoryTypeCount; i++)
    {
      if ((suitable_indices & (1 << i)) && (available_mem_properties.memoryTypes[i].propertyFlags & memory_visibility) == memory_visibility)
      {
        return i;
      }
    }
    return uint32_t(-1);
  }

  class Core;
  class Buffer
  {
  public:
    vk::Buffer GetHandle() const
    {
      return buffer_handle.get();
    }
    vk::DeviceMemory GetMemory() const
    {
      return buffer_memory.get();
    }
    void *Map() const
    {
      return logical_device.mapMemory(GetMemory(), 0, size);
    }
    void Unmap() const
    {
      logical_device.unmapMemory(GetMemory());
    }
    Buffer(vk::PhysicalDevice physical_device, vk::Device logical_device, vk::DeviceSize size, vk::BufferUsageFlags usage_flags, vk::MemoryPropertyFlags memory_visibility)
    {
      this->logical_device = logical_device;
      this->size = size;
      bool allow_allocate_device_address = bool(usage_flags & vk::BufferUsageFlagBits::eShaderDeviceAddress);
      auto buffer_info = vk::BufferCreateInfo()
        .setSize(size)
        .setUsage(usage_flags)
        .setSharingMode(vk::SharingMode::eExclusive);
      buffer_handle = logical_device.createBufferUnique(buffer_info);

      vk::MemoryRequirements buffer_mem_requirements = logical_device.getBufferMemoryRequirements(buffer_handle.get());

      auto allocate_flags_info = vk::MemoryAllocateFlagsInfo()
        .setFlags(vk::MemoryAllocateFlagBits::eDeviceAddress);

      auto alloc_info = vk::MemoryAllocateInfo()
        .setAllocationSize(buffer_mem_requirements.size)
        .setMemoryTypeIndex(FindMemoryTypeIndex(physical_device, buffer_mem_requirements.memoryTypeBits, memory_visibility))
        .setPNext(allow_allocate_device_address ? &allocate_flags_info : nullptr);
      
      buffer_memory = logical_device.allocateMemoryUnique(alloc_info);

      logical_device.bindBufferMemory(buffer_handle.get(), buffer_memory.get(), 0);
    }
    vk::DeviceAddress GetDeviceAddress() const
    {
      auto device_address_info = vk::BufferDeviceAddressInfo()
        .setBuffer(buffer_handle.get());
      return logical_device.getBufferAddress(device_address_info);
    }
  private:
    vk::UniqueBuffer buffer_handle;
    vk::UniqueDeviceMemory buffer_memory;
    vk::Device logical_device;
    vk::DeviceSize size;
    friend class Core;
  };
}