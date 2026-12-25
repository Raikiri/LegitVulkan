#include <vector>
namespace vk
{
  static bool operator < (const vk::VertexInputBindingDescription &desc0, const vk::VertexInputBindingDescription &desc1)
  {
    return std::tie(desc0.binding, desc0.inputRate, desc0.stride) < std::tie(desc1.binding, desc1.inputRate, desc1.stride);
  }
  static bool operator < (const vk::VertexInputAttributeDescription &desc0, const vk::VertexInputAttributeDescription &desc1)
  {
    return std::tie(desc0.binding, desc0.format, desc0.location, desc0.offset) < std::tie(desc1.binding, desc1.format, desc1.location, desc1.offset);
  }
}

namespace legit
{

  class VertexDeclaration
  {
  public:
    enum struct AttribTypes
    {
      floatType,
      vec2,
      vec3,
      vec4,
      u8vec3,
      u8vec4,
      i8vec4,
      color32
    };
    void AddVertexInputBinding(uint32_t buffer_binding, uint32_t stride)
    {
      auto binding_desc = vk::VertexInputBindingDescription()
        .setBinding(buffer_binding)
        .setStride(stride)
        .setInputRate(vk::VertexInputRate::eVertex);
      binding_descriptors.push_back(binding_desc);
    }
    void AddVertexAttribute(uint32_t buffer_binding, uint32_t offset, AttribTypes attrib_type, uint32_t shader_location)
    {
      auto vertex_attribute = vk::VertexInputAttributeDescription()
        .setBinding(buffer_binding)
        .setFormat(ConvertAttribTypeToFormat(attrib_type))
        .setLocation(shader_location)
        .setOffset(offset);
      vertex_attributes.push_back(vertex_attribute);
    }
    const std::vector<vk::VertexInputBindingDescription> &GetBindingDescriptors() const
    {
      return binding_descriptors;
    }
    const std::vector<vk::VertexInputAttributeDescription> &GetVertexAttributes() const
    {
      return vertex_attributes;
    }

    bool operator<(const VertexDeclaration &other) const
    {
      return std::tie(binding_descriptors, vertex_attributes) < std::tie(other.binding_descriptors, other.vertex_attributes);
    }
  private:
    static vk::Format ConvertAttribTypeToFormat(AttribTypes attrib_type)
    {
      switch (attrib_type)
      {
      case AttribTypes::floatType: return vk::Format::eR32Sfloat; break;
      case AttribTypes::vec2: return vk::Format::eR32G32Sfloat; break;
      case AttribTypes::vec3: return vk::Format::eR32G32B32Sfloat; break;
      case AttribTypes::vec4: return vk::Format::eR32G32B32A32Sfloat; break;
      case AttribTypes::u8vec3: return vk::Format::eR8G8B8Unorm; break;
      case AttribTypes::u8vec4: return vk::Format::eR8G8B8A8Unorm; break;
      case AttribTypes::i8vec4: return vk::Format::eR8G8B8A8Snorm; break;
      case AttribTypes::color32: return vk::Format::eR8G8B8A8Unorm; break;
      }
      return vk::Format::eUndefined;
    }
    std::vector<vk::VertexInputBindingDescription> binding_descriptors;
    std::vector<vk::VertexInputAttributeDescription> vertex_attributes;
  };
}