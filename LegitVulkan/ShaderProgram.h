#include <map>
#include <set>
#include "spirv_cross.hpp"
#include <algorithm>

namespace legit
{
  class DescriptorSetLayoutKey;
  class Shader;
  class Sampler;
  class ImageView;
  class AccelerationStructure;
  class Buffer;

  template<typename Base>
  struct ShaderResourceId
  {
    ShaderResourceId() :
      id(size_t(-1))
    {
    }

    bool operator ==(const ShaderResourceId<Base> &other) const
    {
      return this->id == other.id;
    }
    bool IsValid()
    {
      return id != size_t(-1);
    }
  private:
    explicit ShaderResourceId(size_t _id) : id(_id) {}
    size_t id;
    friend class DescriptorSetLayoutKey;
    friend class Shader;
  };

  struct ImageSamplerBinding
  {
    ImageSamplerBinding() : image_view(nullptr), sampler(nullptr) {}
    ImageSamplerBinding(const legit::ImageView *_imageView, const legit::Sampler *_sampler, uint32_t _shaderBindingId) : image_view(_imageView), sampler(_sampler), shader_binding_id(_shaderBindingId)
    {
      assert(_imageView);
      assert(_sampler);
    }
    bool operator < (const ImageSamplerBinding &other) const
    {
      return std::tie(image_view, sampler, shader_binding_id) < std::tie(other.image_view, other.sampler, other.shader_binding_id);
    }
    const legit::ImageView *image_view;
    const legit::Sampler *sampler;
    uint32_t shader_binding_id;
  };

  struct TextureBinding
  {
    TextureBinding() : image_view(nullptr) {}
    TextureBinding(const legit::ImageView *_imageView, uint32_t _shaderBindingId) : image_view(_imageView), shader_binding_id(_shaderBindingId)
    {
      assert(_imageView);
    }
    bool operator < (const TextureBinding &other) const
    {
      return std::tie(image_view, shader_binding_id) < std::tie(other.image_view, other.shader_binding_id);
    }
    const legit::ImageView *image_view;
    uint32_t shader_binding_id;
  };

  struct SamplerBinding
  {
    SamplerBinding() : sampler(nullptr) {}
    SamplerBinding(const legit::Sampler *_sampler, uint32_t _shaderBindingId) : sampler(_sampler), shader_binding_id(_shaderBindingId)
    {
      assert(_sampler);
    }
    bool operator < (const SamplerBinding &other) const
    {
      return std::tie(sampler, shader_binding_id) < std::tie(other.sampler, other.shader_binding_id);
    }
    const legit::Sampler *sampler;
    uint32_t shader_binding_id;
  };

  struct UniformBufferBinding
  {
    UniformBufferBinding() : buffer(nullptr), offset(-1), size(-1) {}
    UniformBufferBinding(const legit::Buffer *_buffer, uint32_t _shaderBindingId, vk::DeviceSize _offset, vk::DeviceSize _size) : buffer(_buffer), shader_binding_id(_shaderBindingId), offset(_offset), size(_size)
    {
      assert(_buffer);
    }
    bool operator < (const UniformBufferBinding &other) const
    {
      return std::tie(buffer, shader_binding_id, offset, size) < std::tie(other.buffer, other.shader_binding_id, other.offset, other.size);
    }
    const legit::Buffer *buffer;
    uint32_t shader_binding_id;
    vk::DeviceSize offset;
    vk::DeviceSize size;
  };

  struct StorageBufferBinding
  {
    struct Descriptor
    {
      const legit::Buffer *buffer = nullptr;
      vk::DeviceSize offset = vk::DeviceSize(-1);
      vk::DeviceSize size = vk::DeviceSize(-1);
      bool operator < (const Descriptor &other) const
      {
        return std::tie(buffer, offset, size) < std::tie(other.buffer, other.offset, other.size);
      }
    };
    
    StorageBufferBinding() {}
    StorageBufferBinding(const legit::Buffer *_buffer, uint32_t _shaderBindingId, vk::DeviceSize _offset, vk::DeviceSize _size) : shader_binding_id(_shaderBindingId)
    {
      assert(_buffer);
      Descriptor desc;
      desc.buffer = _buffer;
      desc.offset = _offset;
      desc.size = _size;
      descriptors.push_back(desc);
    }
    
    StorageBufferBinding(uint32_t _shaderBindingId, std::vector<Descriptor> _descriptors) : shader_binding_id(_shaderBindingId), descriptors(_descriptors)
    {
    }

    bool operator < (const StorageBufferBinding &other) const
    {
      return std::tie(descriptors, shader_binding_id) < std::tie(other.descriptors, other.shader_binding_id);
    }

    std::vector<Descriptor> descriptors;
    uint32_t shader_binding_id;
  };

  struct StorageImageBinding
  {
    StorageImageBinding() {}
    StorageImageBinding(uint32_t _shaderBindingId, const legit::ImageView *_imageView) : shader_binding_id(_shaderBindingId)
    {
      assert(_imageView);
      image_views.push_back(_imageView);
    }
    StorageImageBinding(uint32_t _shaderBindingId, const std::vector<const legit::ImageView *> &image_views) : shader_binding_id(_shaderBindingId)
    {
      this->image_views = image_views;
    }
    bool operator < (const StorageImageBinding &other) const
    {
      return std::tie(image_views, shader_binding_id) < std::tie(other.image_views, other.shader_binding_id);
    }
    std::vector<const legit::ImageView *> image_views;
    uint32_t shader_binding_id = uint32_t(-1);
  };

  struct AccelerationStructureBinding
  {
    AccelerationStructureBinding() : acceleration_structure(nullptr) {}
    AccelerationStructureBinding(const legit::AccelerationStructure *_accelerationStructure, uint32_t _shaderBindingId) : acceleration_structure(_accelerationStructure), shader_binding_id(_shaderBindingId)
    {
      assert(_accelerationStructure);
    }
    bool operator < (const AccelerationStructureBinding &other) const
    {
      return std::tie(acceleration_structure, shader_binding_id) < std::tie(other.acceleration_structure, other.shader_binding_id);
    }
    const legit::AccelerationStructure *acceleration_structure;
    uint32_t shader_binding_id;
  };

  
  class DescriptorSetLayoutKey
  {
  public:
    struct UniformBase;
    using UniformId = ShaderResourceId<UniformBase>;
    struct UniformBufferBase;
    using UniformBufferId = ShaderResourceId<UniformBufferBase>;
    struct ImageSamplerBase;
    using ImageSamplerId = ShaderResourceId<ImageSamplerBase>;
    struct TextureBase;
    using TextureId = ShaderResourceId<TextureBase>;
    struct SamplerBase;
    using SamplerId = ShaderResourceId<SamplerBase>;
    struct StorageBufferBase;
    using StorageBufferId = ShaderResourceId<StorageBufferBase>;
    struct StorageImageBase;
    using StorageImageId = ShaderResourceId<StorageImageBase>;
    struct AccelerationStructureBase;
    using AccelerationStructureId = ShaderResourceId<AccelerationStructureBase>;


    struct UniformData
    {
      bool operator<(const UniformData &other) const
      {
        return std::tie(name, offset_in_binding, size) < std::tie(other.name, other.offset_in_binding, other.size);
      }
      std::string name;
      uint32_t offset_in_binding;
      uint32_t size;
      UniformBufferId uniform_buffer_id;
    };
    struct UniformBufferData
    {
      bool operator<(const UniformBufferData &other) const
      {
        return std::tie(name, shader_binding_index, size, stage_flags) < std::tie(other.name, other.shader_binding_index, other.size, other.stage_flags);
      }

      std::string name;
      uint32_t shader_binding_index;
      vk::ShaderStageFlags stage_flags;

      uint32_t size;
      uint32_t offset_in_set;
      std::vector<UniformId> uniform_ids;
    };
    struct ImageSamplerData
    {
      bool operator<(const ImageSamplerData &other) const
      {
        return std::tie(name, shader_binding_index) < std::tie(other.name, other.shader_binding_index);
      }

      std::string name;
      uint32_t shader_binding_index;
      vk::ShaderStageFlags stage_flags;
    };
    struct TextureData
    {
      bool operator<(const TextureData &other) const
      {
        return std::tie(name, shader_binding_index) < std::tie(other.name, other.shader_binding_index);
      }

      std::string name;
      uint32_t shader_binding_index;
      vk::ShaderStageFlags stage_flags;
    };
    struct SamplerData
    {
      bool operator<(const SamplerData &other) const
      {
        return std::tie(name, shader_binding_index) < std::tie(other.name, other.shader_binding_index);
      }

      std::string name;
      uint32_t shader_binding_index;
      vk::ShaderStageFlags stage_flags;
    };
    struct StorageBufferData
    {
      bool operator<(const StorageBufferData &other) const
      {
        return std::tie(name, count, shader_binding_index, pod_part_size, array_member_size) < std::tie(other.name, other.count, other.shader_binding_index, other.pod_part_size, other.array_member_size);
      }

      std::string name;
      uint32_t count;
      uint32_t shader_binding_index;
      vk::ShaderStageFlags stage_flags;

      uint32_t pod_part_size;
      uint32_t array_member_size;
      uint32_t offset_in_set;
    };
    struct StorageImageData
    {
      bool operator<(const StorageImageData &other) const
      {
        return std::tie(name, count, shader_binding_index) < std::tie(other.name, other.count, other.shader_binding_index);
      }

      std::string name;
      uint32_t count;
      uint32_t shader_binding_index;
      vk::ShaderStageFlags stage_flags;
    };
    struct AccelerationStructureData
    {
      bool operator<(const AccelerationStructureData &other) const
      {
        return std::tie(name, shader_binding_index) < std::tie(other.name, other.shader_binding_index);
      }

      std::string name;
      uint32_t shader_binding_index;
      vk::ShaderStageFlags stage_flags;
    };

    size_t GetUniformBuffersCount() const
    {
      return uniform_buffer_datum.size();
    }
    void GetUniformBufferIds(UniformBufferId *dst_uniform_buffer_ids, size_t count = -1, size_t offset = 0) const
    {
      if (count == -1)
        count = uniform_buffer_datum.size();
      assert(count + offset <= uniform_buffer_datum.size());
      for (size_t index = offset; index < offset + count; index++)
        dst_uniform_buffer_ids[index] = UniformBufferId(index);
    }
    UniformBufferId GetUniformBufferId(std::string buffer_name) const
    {
      auto it = uniform_buffer_name_to_ids.find(buffer_name);
      if (it == uniform_buffer_name_to_ids.end())
        return UniformBufferId();
      return it->second;
    }
    UniformBufferId GetUniformBufferId(uint32_t buffer_binding_id) const
    {
      auto it = uniform_buffer_binding_to_ids.find(buffer_binding_id);
      if (it == uniform_buffer_binding_to_ids.end())
        return UniformBufferId();
      return it->second;
    }    
    UniformBufferData GetUniformBufferInfo(UniformBufferId uniform_buffer_id) const
    {
      return uniform_buffer_datum[uniform_buffer_id.id];
    }
    UniformBufferBinding MakeUniformBufferBinding(std::string buffer_name, const legit::Buffer *_buffer, vk::DeviceSize _offset = 0, vk::DeviceSize _size = VK_WHOLE_SIZE) const
    {
      auto uniform_buffer_id = GetUniformBufferId(buffer_name);
      assert(uniform_buffer_id.IsValid());
      auto uniform_buffer_info = GetUniformBufferInfo(uniform_buffer_id);
      return UniformBufferBinding(_buffer, uniform_buffer_info.shader_binding_index, _offset, _size);
    }


    size_t GetStorageBuffersCount() const
    {
      return storage_buffer_datum.size();
    }
    void GetStorageBufferIds(StorageBufferId *dst_storage_buffer_ids, size_t count = -1, size_t offset = 0) const
    {
      if (count == -1)
        count = storage_buffer_datum.size();
      assert(count + offset <= storage_buffer_datum.size());
      for (size_t index = offset; index < offset + count; index++)
        dst_storage_buffer_ids[index] = StorageBufferId(index);
    }
    StorageBufferId GetStorageBufferId(std::string storage_buffer_name) const
    {
      auto it = storage_buffer_name_to_ids.find(storage_buffer_name);
      if (it == storage_buffer_name_to_ids.end())
        return StorageBufferId();
      return it->second;
    }
    StorageBufferId GetStorageBufferId(uint32_t buffer_binding_id) const
    {
      auto it = storage_buffer_binding_to_ids.find(buffer_binding_id);
      if (it == storage_buffer_binding_to_ids.end())
        return StorageBufferId();
      return it->second;
    }
    StorageBufferData GetStorageBufferInfo(StorageBufferId storage_buffer_id) const
    {
      return storage_buffer_datum[storage_buffer_id.id];
    }

    StorageBufferBinding MakeStorageBufferBinding(std::string buffer_name, const legit::Buffer *_buffer, vk::DeviceSize _offset = 0, vk::DeviceSize _size = VK_WHOLE_SIZE) const
    {
      auto storage_buffer_id = GetStorageBufferId(buffer_name);
      assert(storage_buffer_id.IsValid());
      auto storage_buffer_info = GetStorageBufferInfo(storage_buffer_id);
      return StorageBufferBinding(_buffer, storage_buffer_info.shader_binding_index, _offset, _size);
    }

    StorageBufferBinding MakeStorageBufferBinding(std::string buffer_name, std::vector<const legit::Buffer*> _buffers) const
    {
      auto storage_buffer_id = GetStorageBufferId(buffer_name);
      assert(storage_buffer_id.IsValid());
      auto storage_buffer_info = GetStorageBufferInfo(storage_buffer_id);
      
      assert(storage_buffer_info.count == 0 || storage_buffer_info.count == _buffers.size());
      std::vector<StorageBufferBinding::Descriptor> descs;
      for(auto buffer : _buffers)
      {
        StorageBufferBinding::Descriptor desc;
        desc.buffer = buffer;
        desc.offset = 0;
        desc.size = VK_WHOLE_SIZE;
        descs.push_back(desc);
      }
      return StorageBufferBinding(storage_buffer_info.shader_binding_index, descs);
    }
    
    template<typename MemberType>
    StorageBufferBinding MakeCheckedStorageBufferBinding(std::string buffer_name, const legit::Buffer* _buffer, vk::DeviceSize _offset = 0, vk::DeviceSize _size = VK_WHOLE_SIZE) const
    {
      auto storage_buffer_id = GetStorageBufferId(buffer_name);
      assert(storage_buffer_id.IsValid());
      auto storage_buffer_info = GetStorageBufferInfo(storage_buffer_id);
      assert(storage_buffer_info.array_member_size == sizeof(MemberType));
      return StorageBufferBinding(_buffer, storage_buffer_info.shader_binding_index, _offset, _size);
    }


    size_t GetUniformsCount() const
    {
      return uniform_datum.size();
    }
    void GetUniformIds(UniformId *dst_uniform_ids, size_t count = -1, size_t offset = 0) const
    {
      if (count == -1)
        count = uniform_datum.size();
      assert(count + offset <= uniform_datum.size());
      for (size_t index = offset; index < offset + count; index++)
        dst_uniform_ids[index] = UniformId(index);
    }
    UniformData GetUniformInfo(UniformId uniform_id) const
    {
      return uniform_datum[uniform_id.id];
    }
    UniformId GetUniformId(std::string name) const
    {
      auto it = uniform_name_to_ids.find(name);
      if (it == uniform_name_to_ids.end())
        return UniformId();
      return it->second;
    }

    size_t GetImageSamplersCount() const
    {
      return image_sampler_datum.size();
    }
    void GetImageSamplerIds(ImageSamplerId *dst_image_sampler_ids, size_t count = -1, size_t offset = 0) const
    {
      if (count == -1)
        count = image_sampler_datum.size();
      assert(count + offset <= image_sampler_datum.size());
      for (size_t index = offset; index < offset + count; index++)
        dst_image_sampler_ids[index] = ImageSamplerId(index);
    }
    ImageSamplerData GetImageSamplerInfo(ImageSamplerId image_sampler_id) const
    {
      return image_sampler_datum[image_sampler_id.id];
    }
    ImageSamplerId GetImageSamplerId(std::string image_sampler_name) const
    {
      auto it = image_sampler_name_to_ids.find(image_sampler_name);
      if (it == image_sampler_name_to_ids.end())
        return ImageSamplerId();
      return it->second;
    }
    ImageSamplerId GetImageSamplerId(uint32_t shader_binding_index) const
    {
      auto it = image_sampler_binding_to_ids.find(shader_binding_index);
      if (it == image_sampler_binding_to_ids.end())
        return ImageSamplerId();
      return it->second;
    }
    
    size_t GetTexturesCount() const
    {
      return texture_datum.size();
    }
    void GetTextureIds(TextureId *dst_texture_ids, size_t count = -1, size_t offset = 0) const
    {
      if (count == -1)
        count = texture_datum.size();
      assert(count + offset <= texture_datum.size());
      for (size_t index = offset; index < offset + count; index++)
        dst_texture_ids[index] = TextureId(index);
    }
    TextureData GetTextureInfo(TextureId texture_id) const
    {
      return texture_datum[texture_id.id];
    }
    TextureId GetTextureId(std::string texture_name) const
    {
      auto it = texture_name_to_ids.find(texture_name);
      if (it == texture_name_to_ids.end())
        return TextureId();
      return it->second;
    }
    TextureId GetTextureId(uint32_t shader_binding_index) const
    {
      auto it = texture_binding_to_ids.find(shader_binding_index);
      if (it == texture_binding_to_ids.end())
        return TextureId();
      return it->second;
    }
    
    size_t GetSamplersCount() const
    {
      return sampler_datum.size();
    }
    void GetSamplerIds(SamplerId *dst_sampler_ids, size_t count = -1, size_t offset = 0) const
    {
      if (count == -1)
        count = sampler_datum.size();
      assert(count + offset <= sampler_datum.size());
      for (size_t index = offset; index < offset + count; index++)
        dst_sampler_ids[index] = SamplerId(index);
    }
    SamplerData GetSamplerInfo(SamplerId sampler_id) const
    {
      return sampler_datum[sampler_id.id];
    }
    SamplerId GetSamplerId(std::string sampler_name) const
    {
      auto it = sampler_name_to_ids.find(sampler_name);
      if (it == sampler_name_to_ids.end())
        return SamplerId();
      return it->second;
    }
    SamplerId GetSamplerId(uint32_t shader_binding_index) const
    {
      auto it = sampler_binding_to_ids.find(shader_binding_index);
      if (it == sampler_binding_to_ids.end())
        return SamplerId();
      return it->second;
    }
    
    ImageSamplerBinding MakeImageSamplerBinding(std::string image_sampler_name, const legit::ImageView *_imageView, const legit::Sampler *_sampler) const
    {
      auto image_sampler_id = GetImageSamplerId(image_sampler_name);
      assert(image_sampler_id.IsValid());
      auto image_sampler_info = GetImageSamplerInfo(image_sampler_id);
      return ImageSamplerBinding(_imageView, _sampler, image_sampler_info.shader_binding_index);
    }
    TextureBinding MakeTextureBinding(std::string texture_name, const legit::ImageView *_imageView) const
    {
      auto texture_id = GetTextureId(texture_name);
      assert(texture_id.IsValid());
      auto texture_info = GetTextureInfo(texture_id);
      return TextureBinding(_imageView, texture_info.shader_binding_index);
    }
    SamplerBinding MakeSamplerBinding(std::string sampler_name, const legit::Sampler *_sampler) const
    {
      auto sampler_id = GetSamplerId(sampler_name);
      assert(sampler_id.IsValid());
      auto sampler_info = GetSamplerInfo(sampler_id);
      return SamplerBinding(_sampler, sampler_info.shader_binding_index);
    }

    size_t GetStorageImagesCount() const
    {
      return storage_image_datum.size();
    }
    void GetStorageImageIds(StorageImageId *dst_storage_image_ids, size_t count = -1, size_t offset = 0) const
    {
      if (count == -1)
        count = storage_image_datum.size();
      assert(count + offset <= storage_image_datum.size());
      for (size_t index = offset; index < offset + count; index++)
        dst_storage_image_ids[index] = StorageImageId(index);
    }
    StorageImageId GetStorageImageId(std::string storage_image_name) const
    {
      auto it = storage_image_name_to_ids.find(storage_image_name);
      if (it == storage_image_name_to_ids.end())
        return StorageImageId();
      return it->second;
    }
    StorageImageId GetStorageImageId(uint32_t buffer_binding_id) const
    {
      auto it = storage_image_binding_to_ids.find(buffer_binding_id);
      if (it == storage_image_binding_to_ids.end())
        return StorageImageId();
      return it->second;
    }
    StorageImageData GetStorageImageInfo(StorageImageId storage_image_id) const
    {
      return storage_image_datum[storage_image_id.id];
    }
    StorageImageBinding MakeStorageImageBinding(std::string image_name, const legit::ImageView *_imageView) const
    {
      auto image_id = GetStorageImageId(image_name);
      assert(image_id.IsValid());
      auto storage_image_info = GetStorageImageInfo(image_id);
      return StorageImageBinding(storage_image_info.shader_binding_index, _imageView);
    }
    
    StorageImageBinding MakeStorageImageBinding(std::string image_name, std::vector<const legit::ImageView*> _imageViews) const
    {
      auto image_id = GetStorageImageId(image_name);
      assert(image_id.IsValid());
      auto storage_image_info = GetStorageImageInfo(image_id);
      
      assert(storage_image_info.count == 0 || storage_image_info.count == _imageViews.size());
      return StorageImageBinding(storage_image_info.shader_binding_index, _imageViews);
    }
    
    size_t GetAccelerationStructuresCount() const
    {
      return acceleration_structure_datum.size();
    }
    void GetAccelerationStructureIds(AccelerationStructureId *dst_acceleration_structure_ids, size_t count = -1, size_t offset = 0) const
    {
      if (count == -1)
        count = acceleration_structure_datum.size();
      assert(count + offset <= acceleration_structure_datum.size());
      for (size_t index = offset; index < offset + count; index++)
        dst_acceleration_structure_ids[index] = AccelerationStructureId(index);
    }
    AccelerationStructureId GetAccelerationStructureId(std::string acceleration_structure_name) const
    {
      auto it = acceleration_structure_name_to_ids.find(acceleration_structure_name);
      if (it == acceleration_structure_name_to_ids.end())
        return AccelerationStructureId();
      return it->second;
    }
    AccelerationStructureId GetAccelerationStructureId(uint32_t buffer_binding_id) const
    {
      auto it = acceleration_structure_binding_to_ids.find(buffer_binding_id);
      if (it == acceleration_structure_binding_to_ids.end())
        return AccelerationStructureId();
      return it->second;
    }
    AccelerationStructureData GetAccelerationStructureInfo(AccelerationStructureId acceleration_structure_id) const
    {
      return acceleration_structure_datum[acceleration_structure_id.id];
    }
    AccelerationStructureBinding MakeAccelerationStructureBinding(std::string acceleration_structure_name, const legit::AccelerationStructure *_accelerationStructure) const
    {
      auto acceleration_structure_id = GetAccelerationStructureId(acceleration_structure_name);
      assert(acceleration_structure_id.IsValid());
      auto acceleration_structure_info = GetAccelerationStructureInfo(acceleration_structure_id);
      return AccelerationStructureBinding(_accelerationStructure, acceleration_structure_info.shader_binding_index);
    }

    uint32_t GetTotalConstantBufferSize() const
    {
      return size;
    }

    bool IsEmpty() const
    {
      return GetImageSamplersCount() == 0 && GetTexturesCount() == 0 && GetSamplersCount() == 0 && GetUniformBuffersCount() == 0 && GetStorageImagesCount() == 0 && GetStorageBuffersCount() == 0;
    }

    bool operator<(const DescriptorSetLayoutKey &other) const
    {
      return 
        std::tie(uniform_datum, uniform_buffer_datum, image_sampler_datum, texture_datum, sampler_datum, storage_buffer_datum, storage_image_datum, acceleration_structure_datum) < 
        std::tie(other.uniform_datum, other.uniform_buffer_datum, other.image_sampler_datum, other.texture_datum, other.sampler_datum, other.storage_buffer_datum, other.storage_image_datum, other.acceleration_structure_datum);
    }

    static DescriptorSetLayoutKey Merge(DescriptorSetLayoutKey *set_layouts, size_t sets_count)
    {
      DescriptorSetLayoutKey res;
      if (sets_count <= 0) return res;

      res.set_shader_id = set_layouts[0].set_shader_id;
      for (size_t layout_index = 0; layout_index < sets_count; layout_index++)
        assert(set_layouts[layout_index].set_shader_id == res.set_shader_id);

      std::set<uint32_t> uniform_buffer_bindings;
      std::set<uint32_t> image_sampler_bindings;
      std::set<uint32_t> texture_bindings;
      std::set<uint32_t> sampler_bindings;
      std::set<uint32_t> storage_buffer_bindings;
      std::set<uint32_t> storage_image_bindings;
      std::set<uint32_t> acceleration_structure_bindings;

      for (size_t set_index = 0; set_index < sets_count; set_index++)
      {
        auto &set_layout = set_layouts[set_index];
        for (auto &uniform_buffer_data : set_layout.uniform_buffer_datum)
        {
          uniform_buffer_bindings.insert(uniform_buffer_data.shader_binding_index);
        }
        for (auto &image_sampler_data : set_layout.image_sampler_datum)
        {
          image_sampler_bindings.insert(image_sampler_data.shader_binding_index);
        }
        for (auto &texture_data : set_layout.texture_datum)
        {
          texture_bindings.insert(texture_data.shader_binding_index);
        }
        for (auto &sampler_data : set_layout.sampler_datum)
        {
          sampler_bindings.insert(sampler_data.shader_binding_index);
        }
        for (auto &storage_buffer_data : set_layout.storage_buffer_datum)
        {
          storage_buffer_bindings.insert(storage_buffer_data.shader_binding_index);
        }
        for (auto &storage_image_data : set_layout.storage_image_datum)
        {
          storage_image_bindings.insert(storage_image_data.shader_binding_index);
        }
        for (auto &acceleration_structure_data : set_layout.acceleration_structure_datum)
        {
          acceleration_structure_bindings.insert(acceleration_structure_data.shader_binding_index);
        }
      }

      for (auto &uniform_buffer_binding : uniform_buffer_bindings)
      {
        UniformBufferId dst_uniform_buffer_id;
        for (size_t set_index = 0; set_index < sets_count; set_index++)
        {
          auto &src_layout = set_layouts[set_index];
          auto src_uniform_buffer_id = src_layout.GetUniformBufferId(uniform_buffer_binding);
          if (!src_uniform_buffer_id.IsValid()) continue;
          const auto &src_uniform_buffer = src_layout.uniform_buffer_datum[src_uniform_buffer_id.id];
          assert(src_uniform_buffer.shader_binding_index == uniform_buffer_binding);

          if (!dst_uniform_buffer_id.IsValid())
          {
            dst_uniform_buffer_id = UniformBufferId(res.uniform_buffer_datum.size());
            res.uniform_buffer_datum.push_back(UniformBufferData());
            auto &dst_uniform_buffer = res.uniform_buffer_datum.back();

            dst_uniform_buffer.shader_binding_index = src_uniform_buffer.shader_binding_index;
            dst_uniform_buffer.name = src_uniform_buffer.name;
            dst_uniform_buffer.size = src_uniform_buffer.size;
            dst_uniform_buffer.stage_flags = src_uniform_buffer.stage_flags;

            for (auto src_uniform_id : src_uniform_buffer.uniform_ids)
            {
              auto src_uniform_data = src_layout.GetUniformInfo(src_uniform_id);

              DescriptorSetLayoutKey::UniformId dst_uniform_id = DescriptorSetLayoutKey::UniformId(res.uniform_datum.size());
              res.uniform_datum.push_back(DescriptorSetLayoutKey::UniformData());
              DescriptorSetLayoutKey::UniformData &dst_uniform_data = res.uniform_datum.back();

              dst_uniform_data.uniform_buffer_id = dst_uniform_buffer_id;
              dst_uniform_data.offset_in_binding = src_uniform_data.offset_in_binding;
              dst_uniform_data.size = src_uniform_data.size;
              dst_uniform_data.name = src_uniform_data.name;

              //memberData.
              dst_uniform_buffer.uniform_ids.push_back(dst_uniform_id);
            }
          }
          else
          {
            auto &dst_uniform_buffer = res.uniform_buffer_datum[dst_uniform_buffer_id.id];
            dst_uniform_buffer.stage_flags |= src_uniform_buffer.stage_flags;
            assert(src_uniform_buffer.shader_binding_index == dst_uniform_buffer.shader_binding_index);
            assert(src_uniform_buffer.name == dst_uniform_buffer.name);
            assert(src_uniform_buffer.size == dst_uniform_buffer.size);
          }
        }
      }

      for (auto &image_sampler_binding : image_sampler_bindings)
      {
        ImageSamplerId dst_image_sampler_id;
        for (size_t set_index = 0; set_index < sets_count; set_index++)
        {
          auto &src_layout = set_layouts[set_index];
          auto src_image_sampler_id = src_layout.GetImageSamplerId(image_sampler_binding);
          if (!src_image_sampler_id.IsValid()) continue;
          const auto &src_image_sampler = src_layout.image_sampler_datum[src_image_sampler_id.id];
          assert(src_image_sampler.shader_binding_index == image_sampler_binding);

          if (!dst_image_sampler_id.IsValid())
          {
            dst_image_sampler_id = ImageSamplerId(res.image_sampler_datum.size());
            res.image_sampler_datum.push_back(ImageSamplerData());
            auto &dst_image_sampler = res.image_sampler_datum.back();

            dst_image_sampler.shader_binding_index = src_image_sampler.shader_binding_index;
            dst_image_sampler.name = src_image_sampler.name;
            dst_image_sampler.stage_flags = src_image_sampler.stage_flags;
          }
          else
          {
            auto &dst_image_sampler = res.image_sampler_datum[dst_image_sampler_id.id];
            dst_image_sampler.stage_flags |= src_image_sampler.stage_flags;
            assert(src_image_sampler.shader_binding_index == dst_image_sampler.shader_binding_index);
            assert(src_image_sampler.name == dst_image_sampler.name);
          }
        }
      }

      for (auto &texture_binding : texture_bindings)
      {
        TextureId dst_texture_id;
        for (size_t set_index = 0; set_index < sets_count; set_index++)
        {
          auto &src_layout = set_layouts[set_index];
          auto src_texture_id = src_layout.GetTextureId(texture_binding);
          if (!src_texture_id.IsValid()) continue;
          const auto &src_texture = src_layout.texture_datum[src_texture_id.id];
          assert(src_texture.shader_binding_index == texture_binding);

          if (!dst_texture_id.IsValid())
          {
            dst_texture_id = TextureId(res.texture_datum.size());
            res.texture_datum.push_back(TextureData());
            auto &dst_texture = res.texture_datum.back();

            dst_texture.shader_binding_index = src_texture.shader_binding_index;
            dst_texture.name = src_texture.name;
            dst_texture.stage_flags = src_texture.stage_flags;
          }
          else
          {
            auto &dst_texture = res.texture_datum[dst_texture_id.id];
            dst_texture.stage_flags |= src_texture.stage_flags;
            assert(src_texture.shader_binding_index == dst_texture.shader_binding_index);
            assert(src_texture.name == dst_texture.name);
          }
        }
      }
      
      for (auto &sampler_binding : sampler_bindings)
      {
        SamplerId dst_sampler_id;
        for (size_t set_index = 0; set_index < sets_count; set_index++)
        {
          auto &src_layout = set_layouts[set_index];
          auto src_sampler_id = src_layout.GetSamplerId(sampler_binding);
          if (!src_sampler_id.IsValid()) continue;
          const auto &src_sampler = src_layout.sampler_datum[src_sampler_id.id];
          assert(src_sampler.shader_binding_index == sampler_binding);

          if (!dst_sampler_id.IsValid())
          {
            dst_sampler_id = SamplerId(res.sampler_datum.size());
            res.sampler_datum.push_back(SamplerData());
            auto &dst_sampler = res.sampler_datum.back();

            dst_sampler.shader_binding_index = src_sampler.shader_binding_index;
            dst_sampler.name = src_sampler.name;
            dst_sampler.stage_flags = src_sampler.stage_flags;
          }
          else
          {
            auto &dst_sampler = res.sampler_datum[dst_sampler_id.id];
            dst_sampler.stage_flags |= src_sampler.stage_flags;
            assert(src_sampler.shader_binding_index == dst_sampler.shader_binding_index);
            assert(src_sampler.name == dst_sampler.name);
          }
        }
      }

      for (auto &storage_buffer_binding : storage_buffer_bindings)
      {
        StorageBufferId dst_storage_buffer_id;
        for (size_t set_index = 0; set_index < sets_count; set_index++)
        {
          auto &src_layout = set_layouts[set_index];
          auto src_storage_buffer_id = src_layout.GetStorageBufferId(storage_buffer_binding);
          if (!src_storage_buffer_id.IsValid()) continue;
          const auto &src_storage_buffer = src_layout.storage_buffer_datum[src_storage_buffer_id.id];
          assert(src_storage_buffer.shader_binding_index == storage_buffer_binding);

          if (!dst_storage_buffer_id.IsValid())
          {
            dst_storage_buffer_id = StorageBufferId(res.storage_buffer_datum.size());
            res.storage_buffer_datum.push_back(StorageBufferData());
            auto &dst_storage_buffer = res.storage_buffer_datum.back();

            dst_storage_buffer.shader_binding_index = src_storage_buffer.shader_binding_index;
            dst_storage_buffer.name = src_storage_buffer.name;
            dst_storage_buffer.count = src_storage_buffer.count;
            dst_storage_buffer.array_member_size = src_storage_buffer.array_member_size;
            dst_storage_buffer.pod_part_size = src_storage_buffer.pod_part_size;
            dst_storage_buffer.stage_flags = src_storage_buffer.stage_flags;
          }
          else
          {
            auto &dst_storage_buffer = res.storage_buffer_datum[dst_storage_buffer_id.id];
            dst_storage_buffer.stage_flags |= src_storage_buffer.stage_flags;
            assert(src_storage_buffer.shader_binding_index == dst_storage_buffer.shader_binding_index);
            assert(src_storage_buffer.name == dst_storage_buffer.name);
            assert(src_storage_buffer.count == dst_storage_buffer.count);
            assert(src_storage_buffer.pod_part_size == dst_storage_buffer.pod_part_size);
            assert(src_storage_buffer.array_member_size == dst_storage_buffer.array_member_size);
          }
        }
      }
      
      for (auto &storage_image_binding : storage_image_bindings)
      {
        StorageImageId dst_storage_image_id;
        for (size_t set_index = 0; set_index < sets_count; set_index++)
        {
          auto &src_layout = set_layouts[set_index];
          auto src_storage_image_id = src_layout.GetStorageImageId(storage_image_binding);
          if (!src_storage_image_id.IsValid()) continue;
          const auto &src_storage_image = src_layout.storage_image_datum[src_storage_image_id.id];
          assert(src_storage_image.shader_binding_index == storage_image_binding);

          if (!dst_storage_image_id.IsValid())
          {
            dst_storage_image_id = StorageImageId(res.storage_image_datum.size());
            res.storage_image_datum.push_back(StorageImageData());
            auto &dst_storage_image = res.storage_image_datum.back();

            dst_storage_image.shader_binding_index = src_storage_image.shader_binding_index;
            dst_storage_image.name = src_storage_image.name;
            dst_storage_image.count = src_storage_image.count;
            dst_storage_image.stage_flags = src_storage_image.stage_flags;
          }
          else
          {
            auto &dst_storage_image = res.storage_image_datum[dst_storage_image_id.id];
            dst_storage_image.stage_flags |= src_storage_image.stage_flags;
            assert(src_storage_image.shader_binding_index == dst_storage_image.shader_binding_index);
            assert(src_storage_image.name == dst_storage_image.name);
            assert(src_storage_image.count == dst_storage_image.count);
          }
        }
      }
      
      for (auto &acceleration_structure_binding : acceleration_structure_bindings)
      {
        AccelerationStructureId dst_acceleration_structure_id;
        for (size_t set_index = 0; set_index < sets_count; set_index++)
        {
          auto &src_layout = set_layouts[set_index];
          auto src_acceleration_structure_id = src_layout.GetAccelerationStructureId(acceleration_structure_binding);
          if (!src_acceleration_structure_id.IsValid()) continue;
          const auto &src_acceleration_structure = src_layout.acceleration_structure_datum[src_acceleration_structure_id.id];
          assert(src_acceleration_structure.shader_binding_index == acceleration_structure_binding);

          if (!dst_acceleration_structure_id.IsValid())
          {
            dst_acceleration_structure_id = AccelerationStructureId(res.acceleration_structure_datum.size());
            res.acceleration_structure_datum.push_back(AccelerationStructureData());
            auto &dst_acceleration_structure = res.acceleration_structure_datum.back();

            dst_acceleration_structure.shader_binding_index = src_acceleration_structure.shader_binding_index;
            dst_acceleration_structure.name = src_acceleration_structure.name;
            dst_acceleration_structure.stage_flags = src_acceleration_structure.stage_flags;
          }
          else
          {
            auto &dst_acceleration_structure = res.acceleration_structure_datum[dst_acceleration_structure_id.id];
            dst_acceleration_structure.stage_flags |= src_acceleration_structure.stage_flags;
            assert(src_acceleration_structure.shader_binding_index == dst_acceleration_structure.shader_binding_index);
            assert(src_acceleration_structure.name == dst_acceleration_structure.name);
          }
        }
      }


      res.RebuildIndex();
      return res;
    }
  private:
    void RebuildIndex()
    {
      uniform_name_to_ids.clear();
      for(size_t uniform_index = 0; uniform_index < uniform_datum.size(); uniform_index++)
      {
        UniformId uniform_id = UniformId(uniform_index);
        auto &uniform_data = uniform_datum[uniform_index];
        uniform_name_to_ids[uniform_data.name] = uniform_id;
      }

      uniform_buffer_name_to_ids.clear();
      uniform_buffer_binding_to_ids.clear();
      this->size = 0;
      for (size_t uniform_buffer_index = 0; uniform_buffer_index < uniform_buffer_datum.size(); uniform_buffer_index++)
      {
        UniformBufferId uniform_buffer_id = UniformBufferId(uniform_buffer_index);
        auto &uniform_buffer_data = uniform_buffer_datum[uniform_buffer_index];
        uniform_buffer_name_to_ids[uniform_buffer_data.name] = uniform_buffer_id;
        uniform_buffer_binding_to_ids[uniform_buffer_data.shader_binding_index] = uniform_buffer_id;
        this->size += uniform_buffer_data.size;
      }

      image_sampler_name_to_ids.clear();
      image_sampler_binding_to_ids.clear();
      for (size_t image_sampler_index = 0; image_sampler_index < image_sampler_datum.size(); image_sampler_index++)
      {
        ImageSamplerId image_sampler_id = ImageSamplerId(image_sampler_index);
        auto &image_sampler_data = image_sampler_datum[image_sampler_index];
        image_sampler_name_to_ids[image_sampler_data.name] = image_sampler_id;
        image_sampler_binding_to_ids[image_sampler_data.shader_binding_index] = image_sampler_id;
      }
      
      texture_name_to_ids.clear();
      texture_binding_to_ids.clear();
      for (size_t texture_index = 0; texture_index < texture_datum.size(); texture_index++)
      {
        TextureId texture_id = TextureId(texture_index);
        auto &texture_data = texture_datum[texture_index];
        texture_name_to_ids[texture_data.name] = texture_id;
        texture_binding_to_ids[texture_data.shader_binding_index] = texture_id;
      }

      sampler_name_to_ids.clear();
      sampler_binding_to_ids.clear();
      for (size_t sampler_index = 0; sampler_index < sampler_datum.size(); sampler_index++)
      {
        SamplerId sampler_id = SamplerId(sampler_index);
        auto &sampler_data = sampler_datum[sampler_index];
        sampler_name_to_ids[sampler_data.name] = sampler_id;
        sampler_binding_to_ids[sampler_data.shader_binding_index] = sampler_id;
      }

      storage_buffer_name_to_ids.clear();
      storage_buffer_binding_to_ids.clear();
      for (size_t storage_buffer_index = 0; storage_buffer_index < storage_buffer_datum.size(); storage_buffer_index++)
      {
        StorageBufferId storage_buffer_id = StorageBufferId(storage_buffer_index);
        auto &storage_buffer_data = storage_buffer_datum[storage_buffer_index];
        storage_buffer_name_to_ids[storage_buffer_data.name] = storage_buffer_id;
        storage_buffer_binding_to_ids[storage_buffer_data.shader_binding_index] = storage_buffer_id;
      }

      storage_image_name_to_ids.clear();
      storage_image_binding_to_ids.clear();
      for (size_t storage_image_index = 0; storage_image_index < storage_image_datum.size(); storage_image_index++)
      {
        StorageImageId storage_image_id = StorageImageId(storage_image_index);
        auto &storage_image_data = storage_image_datum[storage_image_index];
        storage_image_name_to_ids[storage_image_data.name] = storage_image_id;
        storage_image_binding_to_ids[storage_image_data.shader_binding_index] = storage_image_id;
      }
      
      acceleration_structure_name_to_ids.clear();
      acceleration_structure_binding_to_ids.clear();
      for (size_t acceleration_structure_index = 0; acceleration_structure_index < acceleration_structure_datum.size(); acceleration_structure_index++)
      {
        AccelerationStructureId acceleration_structure_id = AccelerationStructureId(acceleration_structure_index);
        auto &acceleration_structure_data = acceleration_structure_datum[acceleration_structure_index];
        acceleration_structure_name_to_ids[acceleration_structure_data.name] = acceleration_structure_id;
        acceleration_structure_binding_to_ids[acceleration_structure_data.shader_binding_index] = acceleration_structure_id;
      }
    }


    friend class Shader;
    uint32_t set_shader_id;
    uint32_t size;

    std::vector<UniformData> uniform_datum;
    std::vector<UniformBufferData> uniform_buffer_datum;
    std::vector<ImageSamplerData> image_sampler_datum;
    std::vector<TextureData> texture_datum;
    std::vector<SamplerData> sampler_datum;
    std::vector<StorageBufferData> storage_buffer_datum;
    std::vector<StorageImageData> storage_image_datum;
    std::vector<AccelerationStructureData> acceleration_structure_datum;

    std::map<std::string, UniformId> uniform_name_to_ids;
    std::map<std::string, UniformBufferId> uniform_buffer_name_to_ids;
    std::map<uint32_t, UniformBufferId> uniform_buffer_binding_to_ids;
    std::map<std::string, ImageSamplerId> image_sampler_name_to_ids;
    std::map<uint32_t, ImageSamplerId> image_sampler_binding_to_ids;
    std::map<std::string, TextureId> texture_name_to_ids;
    std::map<uint32_t, TextureId> texture_binding_to_ids;
    std::map<std::string, SamplerId> sampler_name_to_ids;
    std::map<uint32_t, SamplerId> sampler_binding_to_ids;
    std::map<std::string, StorageBufferId> storage_buffer_name_to_ids;
    std::map<uint32_t, StorageBufferId> storage_buffer_binding_to_ids;
    std::map<std::string, StorageImageId> storage_image_name_to_ids;
    std::map<uint32_t, StorageImageId> storage_image_binding_to_ids;
    std::map<std::string, AccelerationStructureId> acceleration_structure_name_to_ids;
    std::map<uint32_t, AccelerationStructureId> acceleration_structure_binding_to_ids;
  };
  class Shader
  {
  public:
    Shader(vk::Device logical_device, std::string shader_file)
    {
      auto bytecode = GetBytecode(shader_file);
      Init(logical_device, bytecode);
    }
    Shader(vk::Device logical_device, const std::vector<uint32_t> &bytecode)
    {
      Init(logical_device, bytecode);
    }
    static const std::vector<uint32_t> GetBytecode(std::string filename)
    {
      std::ifstream file(filename, std::ios::ate | std::ios::binary);

      if (!file.is_open())
        throw std::runtime_error("failed to open file + " + filename);

      size_t file_size = (size_t)file.tellg();
      std::vector<uint32_t> bytecode(file_size / sizeof(uint32_t));

      file.seekg(0);
      file.read((char*)bytecode.data(), bytecode.size() * sizeof(uint32_t));
      file.close();
      return bytecode;
    }

    legit::ShaderModule *GetModule()
    {
      return shader_module.get();
    }


    size_t GetSetsCount()
    {
      return descriptor_set_layout_keys.size();
    }
    const DescriptorSetLayoutKey *GetSetInfo(size_t set_index)
    {
      return &descriptor_set_layout_keys[set_index];
    }
    glm::uvec3 GetLocalSize()
    {
      return local_size;
    }
  private:
    void Init(vk::Device logical_device, const std::vector<uint32_t> &bytecode)
    {
      shader_module.reset(new ShaderModule(logical_device, bytecode));
      local_size = glm::uvec3(0);
      spirv_cross::Compiler compiler(bytecode.data(), bytecode.size());

      std::vector<spirv_cross::EntryPoint> entry_points(compiler.get_entry_points_and_stages());
      assert(entry_points.size() == 1);
      vk::ShaderStageFlags stage_flags;
      switch (entry_points[0].execution_model)
      {
        case spv::ExecutionModel::ExecutionModelVertex:
        {
          stage_flags |= vk::ShaderStageFlagBits::eVertex;
        }break;
        case spv::ExecutionModel::ExecutionModelFragment:
        {
          stage_flags |= vk::ShaderStageFlagBits::eFragment;
        }break;
        case spv::ExecutionModel::ExecutionModelGLCompute:
        {
          stage_flags |= vk::ShaderStageFlagBits::eCompute;
          local_size.x = compiler.get_execution_mode_argument(spv::ExecutionMode::ExecutionModeLocalSize, 0);
          local_size.y = compiler.get_execution_mode_argument(spv::ExecutionMode::ExecutionModeLocalSize, 1);
          local_size.z = compiler.get_execution_mode_argument(spv::ExecutionMode::ExecutionModeLocalSize, 2);
        }break;
        default:{}
      }

      spirv_cross::ShaderResources resources = compiler.get_shader_resources();


      struct SetResources
      {
        std::vector<spirv_cross::Resource> uniform_buffers;
        std::vector<spirv_cross::Resource> image_samplers;
        std::vector<spirv_cross::Resource> textures;
        std::vector<spirv_cross::Resource> samplers;
        std::vector<spirv_cross::Resource> storage_buffers;
        std::vector<spirv_cross::Resource> storage_images;
        std::vector<spirv_cross::Resource> acceleration_structures;
      };
      std::vector<SetResources> set_resources;
      for (const auto &buffer : resources.uniform_buffers)
      {
        uint32_t set_shader_id = compiler.get_decoration(buffer.id, spv::DecorationDescriptorSet);
        if (set_shader_id >= set_resources.size())
          set_resources.resize(set_shader_id + 1);
        set_resources[set_shader_id].uniform_buffers.push_back(buffer);
      }

      for (const auto &image_sampler : resources.sampled_images)
      {
        uint32_t set_shader_id = compiler.get_decoration(image_sampler.id, spv::DecorationDescriptorSet);
        if (set_shader_id >= set_resources.size())
          set_resources.resize(set_shader_id + 1);
        set_resources[set_shader_id].image_samplers.push_back(image_sampler);
      }
      
      for (const auto &texture : resources.separate_images)
      {
        uint32_t set_shader_id = compiler.get_decoration(texture.id, spv::DecorationDescriptorSet);
        if (set_shader_id >= set_resources.size())
          set_resources.resize(set_shader_id + 1);
        set_resources[set_shader_id].textures.push_back(texture);
      }

      for (const auto &sampler : resources.separate_samplers)
      {
        uint32_t set_shader_id = compiler.get_decoration(sampler.id, spv::DecorationDescriptorSet);
        if (set_shader_id >= set_resources.size())
          set_resources.resize(set_shader_id + 1);
        set_resources[set_shader_id].samplers.push_back(sampler);
      }
      
      for (const auto &buffer : resources.storage_buffers)
      {
        uint32_t set_shader_id = compiler.get_decoration(buffer.id, spv::DecorationDescriptorSet);
        if (set_shader_id >= set_resources.size())
          set_resources.resize(set_shader_id + 1);
        set_resources[set_shader_id].storage_buffers.push_back(buffer);
      }

      for (const auto &image : resources.storage_images)
      {
        uint32_t set_shader_id = compiler.get_decoration(image.id, spv::DecorationDescriptorSet);
        if (set_shader_id >= set_resources.size())
          set_resources.resize(set_shader_id + 1);
        set_resources[set_shader_id].storage_images.push_back(image);
      }

      for (const auto &acceleration_structure : resources.acceleration_structures)
      {
        uint32_t set_shader_id = compiler.get_decoration(acceleration_structure.id, spv::DecorationDescriptorSet);
        if (set_shader_id >= set_resources.size())
          set_resources.resize(set_shader_id + 1);
        set_resources[set_shader_id].acceleration_structures.push_back(acceleration_structure);
      }

      this->descriptor_set_layout_keys.resize(set_resources.size());
      for (size_t set_index = 0; set_index < set_resources.size(); set_index++)
      {
        auto &descriptor_set_layout_key = descriptor_set_layout_keys[set_index];
        descriptor_set_layout_key = DescriptorSetLayoutKey();
        descriptor_set_layout_key.set_shader_id = uint32_t(set_index);

        for (auto buffer : set_resources[set_index].uniform_buffers)
        {
          uint32_t shader_binding_index = compiler.get_decoration(buffer.id, spv::DecorationBinding);

          auto buffer_type = compiler.get_type(buffer.type_id);

          if (buffer_type.basetype == spirv_cross::SPIRType::BaseType::Struct)
          {
            auto uniform_buffer_id = DescriptorSetLayoutKey::UniformBufferId(descriptor_set_layout_key.uniform_buffer_datum.size());
            descriptor_set_layout_key.uniform_buffer_datum.emplace_back(DescriptorSetLayoutKey::UniformBufferData());
            auto &buffer_data = descriptor_set_layout_key.uniform_buffer_datum.back();

            buffer_data.shader_binding_index = shader_binding_index;
            //https://github.com/KhronosGroup/SPIRV-Cross/issues/753            
            if(buffer.name.find("ConstantBuffer.") != std::string::npos)
            {
              buffer_data.name = compiler.get_name(buffer.id);
            }else
            {
              buffer_data.name = buffer.name;
            }
            buffer_data.stage_flags = stage_flags;

            uint32_t declared_size = uint32_t(compiler.get_declared_struct_size(buffer_type));

            uint32_t curr_offset = 0;
            for (uint32_t member_index = 0; member_index < buffer_type.member_types.size(); member_index++)
            {
              uint32_t member_size = uint32_t(compiler.get_declared_struct_member_size(buffer_type, member_index));
              //auto memberType = compiler.get_type(bufferType.member_types[memberIndex]);
              auto member_name = compiler.get_member_name(buffer.base_type_id, member_index);

              //memberData.size = compiler.get_declared_struct_size(memeberType);
              DescriptorSetLayoutKey::UniformId uniform_id = DescriptorSetLayoutKey::UniformId(descriptor_set_layout_key.uniform_datum.size());
              descriptor_set_layout_key.uniform_datum.push_back(DescriptorSetLayoutKey::UniformData());
              DescriptorSetLayoutKey::UniformData &uniform_data = descriptor_set_layout_key.uniform_datum.back();

              uniform_data.uniform_buffer_id = uniform_buffer_id;
              uniform_data.offset_in_binding = uint32_t(curr_offset);
              uniform_data.size = uint32_t(member_size);
              uniform_data.name = member_name;

              //memberData.
              buffer_data.uniform_ids.push_back(uniform_id);

              curr_offset += member_size;
            }
            assert(curr_offset == declared_size); //alignment is wrong. avoid using smaller types before larger ones. completely avoid vec2/vec3
            buffer_data.size = declared_size;
            buffer_data.offset_in_set = descriptor_set_layout_key.size;

            descriptor_set_layout_key.size += buffer_data.size;
          }
        }

        for (auto image_sampler : set_resources[set_index].image_samplers)
        {
          auto image_sampler_id = DescriptorSetLayoutKey::ImageSamplerId(descriptor_set_layout_key.image_sampler_datum.size());

          uint32_t shader_binding_index = compiler.get_decoration(image_sampler.id, spv::DecorationBinding);
          descriptor_set_layout_key.image_sampler_datum.push_back(DescriptorSetLayoutKey::ImageSamplerData());
          auto &image_sampler_data = descriptor_set_layout_key.image_sampler_datum.back();
          image_sampler_data.shader_binding_index = shader_binding_index;
          image_sampler_data.stage_flags = stage_flags;
          image_sampler_data.name = image_sampler.name;
        }
        
        for (auto texture : set_resources[set_index].textures)
        {
          auto texture_id = DescriptorSetLayoutKey::TextureId(descriptor_set_layout_key.texture_datum.size());

          uint32_t shader_binding_index = compiler.get_decoration(texture.id, spv::DecorationBinding);
          descriptor_set_layout_key.texture_datum.push_back(DescriptorSetLayoutKey::TextureData());
          auto &texture_data = descriptor_set_layout_key.texture_datum.back();
          texture_data.shader_binding_index = shader_binding_index;
          texture_data.stage_flags = stage_flags;
          texture_data.name = texture.name;
        }
        
        for (auto sampler : set_resources[set_index].samplers)
        {
          auto sampler_id = DescriptorSetLayoutKey::SamplerId(descriptor_set_layout_key.sampler_datum.size());

          uint32_t shader_binding_index = compiler.get_decoration(sampler.id, spv::DecorationBinding);
          descriptor_set_layout_key.sampler_datum.push_back(DescriptorSetLayoutKey::SamplerData());
          auto &sampler_data = descriptor_set_layout_key.sampler_datum.back();
          sampler_data.shader_binding_index = shader_binding_index;
          sampler_data.stage_flags = stage_flags;
          sampler_data.name = sampler.name;
        }

        for (auto buffer : set_resources[set_index].storage_buffers)
        {
          uint32_t shader_binding_index = compiler.get_decoration(buffer.id, spv::DecorationBinding);

          auto buffer_type = compiler.get_type(buffer.type_id);

          if (buffer_type.basetype == spirv_cross::SPIRType::BaseType::Struct)
          {
            auto storage_buffer_id = DescriptorSetLayoutKey::StorageBufferId(descriptor_set_layout_key.storage_buffer_datum.size());
            if(buffer.name.find("counter.var.") != std::string::npos) continue;
            descriptor_set_layout_key.storage_buffer_datum.emplace_back(DescriptorSetLayoutKey::StorageBufferData());
            auto &buffer_data = descriptor_set_layout_key.storage_buffer_datum.back();
            buffer_data.shader_binding_index = shader_binding_index;
            buffer_data.stage_flags = stage_flags;
            buffer_data.name = buffer.name;
            assert(buffer_type.array.size() == 1 || buffer_type.array.size() == 0);
            buffer_data.count = buffer_type.array.size() == 1 ? buffer_type.array[0] : 1u;
            buffer_data.pod_part_size = 0;
            buffer_data.array_member_size = 0;
            buffer_data.offset_in_set = 0; //should not be used
            size_t declared_size = compiler.get_declared_struct_size(buffer_type);

            uint32_t curr_offset = 0;
            buffer_data.pod_part_size = uint32_t(compiler.get_declared_struct_size(buffer_type));

            //taken from get_declared_struct_size_runtime_array implementation
            auto& last_type = compiler.get_type(buffer_type.member_types.back());
            if (!last_type.array.empty() && last_type.array_size_literal[0] && last_type.array[0] == 0) // Runtime array
              buffer_data.array_member_size = compiler.type_struct_member_array_stride(buffer_type, uint32_t(buffer_type.member_types.size() - 1));
            else
              buffer_data.array_member_size = 0;
          }
        }

        for (auto image : set_resources[set_index].storage_images)
        {
          auto image_type = compiler.get_type(image.type_id);
          auto image_sampler_id = DescriptorSetLayoutKey::ImageSamplerId(descriptor_set_layout_key.image_sampler_datum.size());

          uint32_t shader_binding_index = compiler.get_decoration(image.id, spv::DecorationBinding);
          descriptor_set_layout_key.storage_image_datum.push_back(DescriptorSetLayoutKey::StorageImageData());
          auto &storage_image_data = descriptor_set_layout_key.storage_image_datum.back();
          storage_image_data.shader_binding_index = shader_binding_index;
          storage_image_data.stage_flags = stage_flags;
          storage_image_data.name = image.name;
          storage_image_data.count = image_type.array.size() == 1 ? image_type.array[0] : 1u;
          //type?
        }
        
        for (auto acceleration_structure : set_resources[set_index].acceleration_structures)
        {
          auto acceleration_structure_id = DescriptorSetLayoutKey::AccelerationStructureId(descriptor_set_layout_key.acceleration_structure_datum.size());

          uint32_t shader_binding_index = compiler.get_decoration(acceleration_structure.id, spv::DecorationBinding);
          descriptor_set_layout_key.acceleration_structure_datum.push_back(DescriptorSetLayoutKey::AccelerationStructureData());
          auto &acceleration_structure_data = descriptor_set_layout_key.acceleration_structure_datum.back();
          acceleration_structure_data.shader_binding_index = shader_binding_index;
          acceleration_structure_data.stage_flags = stage_flags;
          acceleration_structure_data.name = acceleration_structure.name;
        }
        
        descriptor_set_layout_key.RebuildIndex();
      }
    }


    std::vector<DescriptorSetLayoutKey> descriptor_set_layout_keys;

    std::unique_ptr<legit::ShaderModule> shader_module;
    glm::uvec3 local_size;
  };

  class ShaderProgram
  {
  public:
    ShaderProgram(Shader *_vertexShader, Shader *_fragmentShader)
      : vertex_shader(_vertexShader), fragment_shader(_fragmentShader)
    {
      combined_descriptor_set_layout_keys.resize(std::max(vertex_shader->GetSetsCount(), fragment_shader->GetSetsCount()));
      for (size_t set_index = 0; set_index < combined_descriptor_set_layout_keys.size(); set_index++)
      {

        vk::DescriptorSetLayout set_layout_handle = nullptr;
        std::vector<legit::DescriptorSetLayoutKey> set_layout_stage_keys;

        if (set_index < vertex_shader->GetSetsCount())
        {
          auto vertex_set_info = vertex_shader->GetSetInfo(set_index);
          if (!vertex_set_info->IsEmpty())
          {
            set_layout_stage_keys.push_back(*vertex_set_info);
          }
        }
        if (set_index < fragment_shader->GetSetsCount())
        {
          auto fragment_set_info = fragment_shader->GetSetInfo(set_index);
          if (!fragment_set_info->IsEmpty())
          {
            set_layout_stage_keys.push_back(*fragment_set_info);
          }
        }
        this->combined_descriptor_set_layout_keys[set_index] = DescriptorSetLayoutKey::Merge(set_layout_stage_keys.data(), set_layout_stage_keys.size());
      }
    }

    size_t GetSetsCount()
    {
      return combined_descriptor_set_layout_keys.size();
    }
    const DescriptorSetLayoutKey *GetSetInfo(size_t set_index) const
    {
      return &combined_descriptor_set_layout_keys[set_index];
    }

    std::vector<DescriptorSetLayoutKey> combined_descriptor_set_layout_keys;
    Shader *vertex_shader;
    Shader *fragment_shader;
  };
}