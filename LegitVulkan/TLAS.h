namespace legit
{
  struct BLASInstance
  {
    legit::BLAS* blas;
    glm::mat4 transform;
  };
  std::unique_ptr<legit::Buffer> CreateInstanceBuffer(vk::PhysicalDevice physical_device, vk::Device logical_device, std::vector<BLASInstance> instances)
  {
    std::unique_ptr<legit::Buffer> instance_buffer;
    instance_buffer.reset(new legit::Buffer(
      physical_device,
      logical_device,
      sizeof(vk::AccelerationStructureInstanceKHR) * instances.size(),
      vk::BufferUsageFlagBits::eShaderDeviceAddress | vk::BufferUsageFlagBits::eAccelerationStructureBuildInputReadOnlyKHR,
      vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent));

    auto *instance_data = (vk::AccelerationStructureInstanceKHR*)instance_buffer->Map();
    {
      for(size_t instance_idx = 0; instance_idx < instances.size(); instance_idx++)
      {
        instance_data[instance_idx] = vk::AccelerationStructureInstanceKHR()
          .setTransform(GlmMat4ToTransformMatrixKHR(instances[instance_idx].transform))
          .setMask(0xFF)
          .setFlags(vk::GeometryInstanceFlagBitsKHR::eTriangleFacingCullDisable)
          .setAccelerationStructureReference(instances[instance_idx].blas->GetAccelerationStructure()->GetDeviceAddress());
      }
    }
    instance_buffer->Unmap();
    return instance_buffer;
  }
  
  class TLAS
  {
  public:
    TLAS(vk::PhysicalDevice physical_device, vk::Device logical_device, const legit::ExecuteOnceQueue &queue, std::vector<BLASInstance> instances)
    {
      auto instance_buffer = CreateInstanceBuffer(physical_device, logical_device, instances);

      auto acceleration_structure_geometry = vk::AccelerationStructureGeometryKHR()
        .setGeometryType(vk::GeometryTypeKHR::eInstances)
        .setFlags(vk::GeometryFlagBitsKHR::eOpaque);
      acceleration_structure_geometry.geometry = vk::AccelerationStructureGeometryInstancesDataKHR()
        .setArrayOfPointers(vk::False)
        .setData(instance_buffer->GetDeviceAddress());
        

      auto build_geom_info = vk::AccelerationStructureBuildGeometryInfoKHR()
        .setType(vk::AccelerationStructureTypeKHR::eTopLevel)
        .setFlags(vk::BuildAccelerationStructureFlagBitsKHR::ePreferFastTrace)
        .setMode(vk::BuildAccelerationStructureModeKHR::eBuild)
        .setGeometryCount(1)
        .setPGeometries(&acceleration_structure_geometry);

      std::vector<uint32_t> primitive_counts;
      primitive_counts.push_back(instances.size());

      auto build_sizes_info = logical_device.getAccelerationStructureBuildSizesKHR(
        vk::AccelerationStructureBuildTypeKHR::eDevice,
        build_geom_info,
        primitive_counts);

      acceleration_structure.reset(new legit::AccelerationStructure(physical_device, logical_device, vk::AccelerationStructureTypeKHR::eTopLevel, build_sizes_info));
      
      legit::Buffer scratch_buffer(
        physical_device,
        logical_device,
        build_sizes_info.buildScratchSize,
        vk::BufferUsageFlagBits::eStorageBuffer | vk::BufferUsageFlagBits::eShaderDeviceAddress,
        vk::MemoryPropertyFlagBits::eDeviceLocal);

      build_geom_info
        .setScratchData(scratch_buffer.GetDeviceAddress())
        .setDstAccelerationStructure(acceleration_structure->GetHandle());

      auto build_range = vk::AccelerationStructureBuildRangeInfoKHR()
        .setPrimitiveCount(instances.size());

      std::vector<vk::AccelerationStructureBuildRangeInfoKHR*> build_ranges;
      build_ranges.push_back(&build_range);

      auto command_buffer = queue.BeginCommandBuffer();
      {
        command_buffer.buildAccelerationStructuresKHR(
          1,
          &build_geom_info,
          build_ranges.data());
      }
      queue.EndCommandBuffer();
    }
    legit::AccelerationStructure *GetAccelerationStructure()
    {
      return acceleration_structure.get();
    }
  private:
    std::unique_ptr<legit::AccelerationStructure> acceleration_structure;
    std::unique_ptr<legit::Buffer> instance_buffer;
  };
}