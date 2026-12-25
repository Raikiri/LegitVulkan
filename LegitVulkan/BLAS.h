namespace legit
{
  class BLAS
  {
  public:
    BLAS(vk::PhysicalDevice physical_device, vk::Device logical_device, const legit::ExecuteOnceQueue &queue, legit::Buffer *vertex_buffer, size_t max_vertex, size_t vertex_stride, legit::Buffer *index_buffer, uint32_t triangles_count)
    {
      this->transform_buffer = CreateTransformBuffer(physical_device, logical_device, glm::translate(glm::vec3(0.0f, 0.0f, 0.0f)));

      auto acceleration_structure_geometry = vk::AccelerationStructureGeometryKHR()
        .setFlags(vk::GeometryFlagBitsKHR::eOpaque)
        .setGeometryType(vk::GeometryTypeKHR::eTriangles);
        
      acceleration_structure_geometry.geometry = vk::AccelerationStructureGeometryTrianglesDataKHR()
        .setVertexFormat(vk::Format::eR32G32B32Sfloat)
        .setVertexData(vertex_buffer->GetDeviceAddress())
        .setMaxVertex(max_vertex)
        .setVertexStride(vertex_stride)
        .setIndexType(vk::IndexType::eUint32)
        .setIndexData(index_buffer->GetDeviceAddress())
        .setTransformData(transform_buffer->GetDeviceAddress());
      
      auto build_geom_info = vk::AccelerationStructureBuildGeometryInfoKHR()
        .setType(vk::AccelerationStructureTypeKHR::eBottomLevel)
        .setFlags(vk::BuildAccelerationStructureFlagBitsKHR::ePreferFastTrace)
        .setMode(vk::BuildAccelerationStructureModeKHR::eBuild)
        .setGeometryCount(1)
        .setPGeometries(&acceleration_structure_geometry);

      std::vector<uint32_t> triangle_counts;
      triangle_counts.push_back(triangles_count);
      
      auto build_sizes_info = logical_device.getAccelerationStructureBuildSizesKHR(
        vk::AccelerationStructureBuildTypeKHR::eDevice,
        build_geom_info,
        triangle_counts);
        
      acceleration_structure.reset(new legit::AccelerationStructure(physical_device, logical_device, vk::AccelerationStructureTypeKHR::eBottomLevel, build_sizes_info));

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
        .setPrimitiveCount(triangles_count);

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
    std::unique_ptr<legit::Buffer> transform_buffer;
  };
}