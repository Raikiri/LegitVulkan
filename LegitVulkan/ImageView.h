namespace legit
{
  class Swapchain;
  class RenderTarget;

  class ImageView
  {
  public:
    vk::ImageView GetHandle() const
    {
      return image_view.get();
    }
    const legit::ImageData *GetImageData() const
    {
      return image_data;
    }
    uint32_t GetBaseMipLevel() const { return base_mip_level; }
    uint32_t GetMipLevelsCount() const { return mip_levels_count; }
    uint32_t GetBaseArrayLayer() const { return base_array_layer; }
    uint32_t GetArrayLayersCount() const { return array_layers_count; }
    glm::uvec3 GetBaseSize() const { return GetImageData()->GetMipSize(GetBaseMipLevel());}
    ImageView(vk::Device logical_device, legit::ImageData *image_data, uint32_t base_mip_level, uint32_t mip_levels_count, uint32_t base_array_layer, uint32_t array_layers_count)
    {
      this->image_data = image_data;
      this->base_mip_level = base_mip_level;
      this->mip_levels_count = mip_levels_count;
      this->base_array_layer = base_array_layer;
      this->array_layers_count = array_layers_count;

      vk::Format format = image_data->GetFormat();
      vk::ImageAspectFlags aspect_flags;


      auto subresource_range = vk::ImageSubresourceRange()
        .setAspectMask(image_data->GetAspectFlags())
        .setBaseMipLevel(base_mip_level)
        .setLevelCount(mip_levels_count)
        .setBaseArrayLayer(base_array_layer)
        .setLayerCount(array_layers_count);


      vk::ImageViewType view_type;
      if (image_data->GetType() == vk::ImageType::e1D)
        view_type = array_layers_count == 1u ? vk::ImageViewType::e1D : vk::ImageViewType::e1DArray;
      if (image_data->GetType() == vk::ImageType::e2D)
        view_type = array_layers_count == 1u ? vk::ImageViewType::e2D : vk::ImageViewType::e2DArray;
      if (image_data->GetType() == vk::ImageType::e3D)
      {
        assert(array_layers_count == 1u);
        view_type = vk::ImageViewType::e3D;
      }


      auto image_view_create_info = vk::ImageViewCreateInfo()
        .setImage(image_data->GetHandle())
        .setViewType(view_type)
        .setFormat(format)
        .setSubresourceRange(subresource_range);
      image_view = logical_device.createImageViewUnique(image_view_create_info);
    }
    ImageView(vk::Device logical_device, legit::ImageData *cubemap_image_data, uint32_t base_mip_level, uint32_t mip_levels_count)
    {
      this->image_data = cubemap_image_data;
      this->base_mip_level = base_mip_level;
      this->mip_levels_count = mip_levels_count;
      this->base_array_layer = 0;
      this->array_layers_count = 6;

      vk::Format format = image_data->GetFormat();
      vk::ImageAspectFlags aspect_flags;


      auto subresource_range = vk::ImageSubresourceRange()
        .setAspectMask(image_data->GetAspectFlags())
        .setBaseMipLevel(base_mip_level)
        .setLevelCount(mip_levels_count)
        .setBaseArrayLayer(base_array_layer)
        .setLayerCount(array_layers_count);


      vk::ImageViewType view_type = vk::ImageViewType::eCube;
      assert(image_data->GetType() == vk::ImageType::e2D);
      assert(image_data->GetArrayLayersCount() == 6);

      auto image_view_create_info = vk::ImageViewCreateInfo()
        .setImage(image_data->GetHandle())
        .setViewType(view_type)
        .setFormat(format)
        .setSubresourceRange(subresource_range);
      image_view = logical_device.createImageViewUnique(image_view_create_info);
    }
  private:
    vk::UniqueImageView image_view;
    legit::ImageData *image_data;
    uint32_t base_mip_level;
    uint32_t mip_levels_count;

    uint32_t base_array_layer;
    uint32_t array_layers_count;

    friend class legit::Swapchain;
    friend class legit::RenderTarget;
  };
}