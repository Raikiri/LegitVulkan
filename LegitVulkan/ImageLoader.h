#include <gli/gli.hpp>

namespace legit
{
  struct ImageTexelData
  {
    size_t layers_count = 0;
    vk::Format format = vk::Format::eUndefined;
    size_t texel_size = 0;
    glm::uvec3 base_size = { 0, 0, 0 };

    struct Mip
    {
      glm::uvec3 size;

      struct Layer
      {
        size_t offset;
      };
      std::vector<Layer> layers;
    };
    std::vector<Mip> mips;
    std::vector<uint8_t> texels;
  };

  static ImageTexelData CreateTestCubeTexelData()
  {
    glm::uvec3 size = { 64, 64, 1 };
    ImageTexelData texel_data;
    texel_data.layers_count = 6;
    texel_data.format = vk::Format::eR8G8B8A8Snorm;
    texel_data.texel_size = 4;
    texel_data.mips.resize(1);
    texel_data.mips[0].layers.resize(texel_data.layers_count);
    texel_data.base_size = size;

    texel_data.texels.resize(size.x * size.y * texel_data.layers_count * texel_data.texel_size);

    size_t curr_offset = 0;
    for (auto &mip : texel_data.mips)
    {
      mip.size = size;
      for (auto &layer : mip.layers)
      {
        layer.offset = curr_offset;
        for (size_t z = 0; z < size.z; z++)
        {
          for (size_t y = 0; y < size.y; y++)
          {
            for (size_t x = 0; x < size.x; x++)
            {
              uint8_t *texel_ptr = texel_data.texels.data() + curr_offset + (x + y * mip.size.x + z * mip.size.x * mip.size.y) * texel_data.texel_size;
              texel_ptr[0] = uint8_t(x);
              texel_ptr[1] = uint8_t(y);
              texel_ptr[2] = 0;
              texel_ptr[3] = 0;
            }
          }
        }
        curr_offset += mip.size.x * mip.size.y * texel_data.texel_size;
      }
    }
    assert(curr_offset == texel_data.texels.size());
    return texel_data;
  }



  static ImageTexelData LoadTexelDataFromGli(const gli::texture &texture)
  {
    glm::uvec3 size = { texture.extent().x, texture.extent().y, texture.extent().z };
    ImageTexelData texel_data;
    size_t mips_count = texture.max_level() + 1;
    texel_data.layers_count = texture.max_face() + 1;
    switch (texture.format())
    {
      case gli::format::FORMAT_RGBA8_UINT_PACK8:
      case gli::format::FORMAT_RGBA8_SRGB_PACK8:
      {
        texel_data.format = vk::Format::eR8G8B8A8Srgb;
        texel_data.texel_size = 4 * sizeof(uint8_t);
      }break;
      case gli::format::FORMAT_RGB8_UINT_PACK8:
      {
        texel_data.format = vk::Format::eR8G8B8Srgb;
        texel_data.texel_size = 3 * sizeof(uint8_t);
      }break;
      case gli::format::FORMAT_RGBA8_UNORM_PACK8:
      {
        texel_data.format = vk::Format::eR8G8B8A8Unorm;
        texel_data.texel_size = 4 * sizeof(uint8_t);
      }break;
      case gli::format::FORMAT_RGBA32_SFLOAT_PACK32:
      {
        texel_data.format = vk::Format::eR32G32B32A32Sfloat;
        texel_data.texel_size = 4 * sizeof(float);
      }break;
      case gli::format::FORMAT_RGBA16_SFLOAT_PACK16:
      {
        texel_data.format = vk::Format::eR16G16B16A16Sfloat;
        texel_data.texel_size = 2 * sizeof(float);
      }break;
      default:
      {
        assert(0);
      }break;
    }
    texel_data.mips.resize(mips_count);
    texel_data.base_size = size;
    texel_data.texels.resize(/*size.x * size.y * texelData.layersCount * texelData.texelSize*/texture.size());

    size_t curr_offset = 0;
    for (size_t mip_level = 0; mip_level < mips_count; mip_level++)
    {
      auto &mip = texel_data.mips[mip_level];
      mip.layers.resize(texel_data.layers_count);

      mip.size = { texture.extent(mip_level).x, texture.extent(mip_level).y, texture.extent(mip_level).z };
      for (size_t face_index = 0; face_index < texel_data.layers_count; face_index++)
      {
        auto &layer = mip.layers[face_index];
        layer.offset = curr_offset;

        uint8_t *dst_texels_ptr = texel_data.texels.data() + curr_offset;
        uint8_t *src_texels_ptr = (uint8_t*)texture.data(0, face_index, mip_level);

        memcpy(dst_texels_ptr, src_texels_ptr, mip.size.x * mip.size.y * mip.size.z * texel_data.texel_size);
        /*for (size_t z = 0; z < size.z; z++)
        {
          for (size_t y = 0; y < size.y; y++)
          {
            for (size_t x = 0; x < size.x; x++)
            {
              size_t localOffset = (x + y * mip.size.x + z * mip.size.x * mip.size.y) * texelData.texelSize;

              struct RGB32f
              {
                float r;
                float g;
                float b;
              };

              RGB32f *srcTexelRgb32f = (RGB32f*)(srcTexelsPtr + localOffset);
              RGB32f *dstTexelRgb32f = (RGB32f*)(dstTexelsPtr + localOffset);
              *dstTexelRgb32f = *srcTexelRgb32f;
            }
          }
        }*/
        curr_offset += mip.size.x * mip.size.y * texel_data.texel_size;
      }
    }
    assert(texel_data.texels.size() == curr_offset);
    return texel_data;
  }
  static ImageTexelData LoadKtxFromFile(std::string filename)
  {
    gli::texture texture = gli::load(filename);
    if (!texture.empty())
      return LoadTexelDataFromGli(texture);
    else
      return ImageTexelData();
  }



  static gli::texture LoadTexelDataToGli(ImageTexelData texel_data)
  {
    gli::texture::format_type format;
    switch (texel_data.format)
    {
      case vk::Format::eR8G8B8A8Unorm:
      {
        format = gli::format::FORMAT_RGBA8_UNORM_PACK8;
      }break;
      case vk::Format::eR8G8B8A8Srgb:
      {
        format = gli::format::FORMAT_RGBA8_SRGB_PACK8;
      }break;
      case vk::Format::eR32G32B32A32Sfloat:
      {
        format = gli::format::FORMAT_RGBA32_SFLOAT_PACK32;
      }break;
      case vk::Format::eR16G16B16A16Sfloat:
      {
        format = gli::format::FORMAT_RGBA16_SFLOAT_PACK16;
      }break;
      default:
      {
        assert(0);
      }break;
    }
    //gli::target::target_type
    gli::texture texture(gli::target::TARGET_2D, format, gli::extent3d(texel_data.base_size.x, texel_data.base_size.y, texel_data.base_size.z), texel_data.layers_count, 1, texel_data.mips.size());

    for (size_t mip_level = 0; mip_level < texel_data.mips.size(); mip_level++)
    {
      auto &mip = texel_data.mips[mip_level];
      mip.size = { texture.extent(mip_level).x, texture.extent(mip_level).y, texture.extent(mip_level).z };
      for (size_t layer_index = 0; layer_index < texel_data.layers_count; layer_index++)
      {
        auto &layer = mip.layers[layer_index];
        size_t curr_offset = layer.offset;

        uint8_t *src_texels_ptr = texel_data.texels.data() + curr_offset;
        uint8_t *dst_texels_ptr = (uint8_t*)texture.data(layer_index, 0, mip_level);

        memcpy(dst_texels_ptr, src_texels_ptr, mip.size.x * mip.size.y * mip.size.z * texel_data.texel_size);
      }
    }
    return texture;
  }

  static void SaveKtxToFile(const ImageTexelData& data, std::string filename)
  {
    auto gli_data = legit::LoadTexelDataToGli(data);
    gli::save(gli_data, filename);
  }


  static size_t GetFormatSize(vk::Format format)
  {
    switch(format)
    {
      case vk::Format::eR32Uint:
        return sizeof(glm::uint);
      break;
      case vk::Format::eR8G8B8A8Unorm:
        return 4;
      break;
      case vk::Format::eR32G32B32A32Sfloat:
        return 4 * sizeof(float);
      break;
      case vk::Format::eR16G16B16A16Sfloat:
        return 2 * sizeof(float);
      break;
      default: {assert(!!"Forgot to handle this one");}
    }
    assert(0);
    return -1;
  }
  static legit::ImageTexelData CreateSimpleImageTexelData(glm::uint8 *pixels, int width, int height, vk::Format format = vk::Format::eR8G8B8A8Unorm)
  {
    legit::ImageTexelData texel_data;
    texel_data.base_size = glm::uvec3(width, height, 1);
    texel_data.format = format;
    texel_data.layers_count = 1;
    texel_data.mips.resize(1);
    texel_data.mips[0].size = texel_data.base_size;
    texel_data.mips[0].layers.resize(texel_data.layers_count);
    texel_data.mips[0].layers[0].offset = 0;
    texel_data.texel_size = GetFormatSize(format);
    texel_data.texels.resize(width * height * texel_data.texel_size);
    size_t total_size = width * height * texel_data.texel_size;
    memcpy(texel_data.texels.data(), pixels, total_size);
    return texel_data;
  }

  static void LoadTexelData(legit::Core *core, const ImageTexelData *texel_data, legit::ImageData *dst_image_data, legit::ImageUsageTypes dst_usage_type = legit::ImageUsageTypes::GraphicsShaderRead)
  {
    auto staging_buffer = std::unique_ptr<legit::Buffer>(new legit::Buffer(core->GetPhysicalDevice(), core->GetLogicalDevice(), texel_data->texels.size(), vk::BufferUsageFlagBits::eTransferSrc, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent));

    void *buffer_data = staging_buffer->Map();
    memcpy(buffer_data, texel_data->texels.data(), texel_data->texels.size());
    staging_buffer->Unmap();

    std::vector<vk::BufferImageCopy> copy_regions;
    for (uint32_t mip_level = 0; mip_level < uint32_t(texel_data->mips.size()); mip_level++)
    {
      const auto &mip = texel_data->mips[mip_level];

      for (uint32_t array_layer = 0; array_layer < uint32_t(mip.layers.size()); array_layer++)
      {
        const auto &layer = mip.layers[array_layer];
        auto image_subresource = vk::ImageSubresourceLayers()
          .setAspectMask(vk::ImageAspectFlagBits::eColor)
          .setMipLevel(mip_level)
          .setBaseArrayLayer(array_layer)
          .setLayerCount(1);

        auto copy_region = vk::BufferImageCopy()
          .setBufferOffset(layer.offset)
          .setBufferRowLength(0)
          .setBufferImageHeight(0)
          .setImageSubresource(image_subresource)
          .setImageOffset(vk::Offset3D(0, 0, 0))
          .setImageExtent(vk::Extent3D(mip.size.x, mip.size.y, mip.size.z));

        copy_regions.push_back(copy_region);
      }
    }

    legit::ExecuteOnceQueue transfer_queue(core);
    auto transfer_command_buffer = transfer_queue.BeginCommandBuffer();
    {
      AddTransitionBarrier(dst_image_data, legit::ImageUsageTypes::None, legit::ImageUsageTypes::TransferDst, transfer_command_buffer);
      transfer_command_buffer.copyBufferToImage(staging_buffer->GetHandle(), dst_image_data->GetHandle(), vk::ImageLayout::eTransferDstOptimal, copy_regions);
      AddTransitionBarrier(dst_image_data, legit::ImageUsageTypes::TransferDst, dst_usage_type, transfer_command_buffer);
    }
    transfer_queue.EndCommandBuffer();
  }
}