#include <optional>
namespace legit
{
  class AccelerationStructure
  {
  public:
    AccelerationStructure(vk::PhysicalDevice physical_device, vk::Device logical_device, vk::AccelerationStructureTypeKHR type, vk::AccelerationStructureBuildSizesInfoKHR build_size_info)
    {
      this->buffer.reset(new legit::Buffer(
        physical_device,
        logical_device,
        build_size_info.accelerationStructureSize,
        vk::BufferUsageFlagBits::eAccelerationStructureStorageKHR | vk::BufferUsageFlagBits::eShaderDeviceAddress,
        vk::MemoryPropertyFlagBits::eDeviceLocal));
      auto acceleration_structure_create_info = vk::AccelerationStructureCreateInfoKHR()
        .setBuffer(this->buffer->GetHandle())
        .setType(type)
        .setSize(build_size_info.accelerationStructureSize);
      this->acceleration_structure = logical_device.createAccelerationStructureKHRUnique(acceleration_structure_create_info);
      auto device_address_info = vk::AccelerationStructureDeviceAddressInfoKHR()
        .setAccelerationStructure(this->acceleration_structure.get());
      this->device_address = logical_device.getAccelerationStructureAddressKHR(device_address_info);
    }
    vk::AccelerationStructureKHR GetHandle() const
    {
      return acceleration_structure.get();
    }
    uint64_t GetDeviceAddress()
    {
      return device_address;
    }
  private:
    vk::UniqueAccelerationStructureKHR acceleration_structure;
    uint64_t device_address = 0;
    std::unique_ptr<legit::Buffer> buffer;
  };
  
  vk::TransformMatrixKHR GlmMat4ToTransformMatrixKHR(glm::mat4 transform)
  {
    vk::TransformMatrixKHR res_transform;
    for(uint32_t col = 0; col < 3; col++)
    {
      for(uint32_t row = 0; row < 4; row++)
      {
        res_transform.matrix[col][row] = transform[row][col];
      }
    }
    return res_transform;
  }
  std::unique_ptr<legit::Buffer> CreateTransformBuffer(vk::PhysicalDevice physical_device, vk::Device logical_device, glm::mat4 transform)
  {
    std::unique_ptr<legit::Buffer> transform_buffer;
    transform_buffer.reset(new legit::Buffer(
      physical_device,
      logical_device,
      sizeof(vk::TransformMatrixKHR),
      vk::BufferUsageFlagBits::eShaderDeviceAddress | vk::BufferUsageFlagBits::eAccelerationStructureBuildInputReadOnlyKHR,
      vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent));

    auto *transform_data = (vk::TransformMatrixKHR*)transform_buffer->Map();
    {
      *transform_data = GlmMat4ToTransformMatrixKHR(transform);
    }
    transform_buffer->Unmap();
    return transform_buffer;
  }
}