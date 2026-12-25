namespace legit
{
  class Swapchain;
  class RenderTarget;

  class ImageView
  {
  public:
    vk::ImageView GetHandle() const
    {
      return imageView.get();
    }
    const legit::ImageData *GetImageData() const
    {
      return imageData;
    }
    uint32_t GetBaseMipLevel() const { return baseMipLevel; }
    uint32_t GetMipLevelsCount() const { return mipLevelsCount; }
    uint32_t GetBaseArrayLayer() const { return baseArrayLayer; }
    uint32_t GetArrayLayersCount() const { return arrayLayersCount; }
    glm::uvec3 GetBaseSize() const { return GetImageData()->GetMipSize(GetBaseMipLevel());}
    ImageView(vk::Device logicalDevice, legit::ImageData *imageData, uint32_t baseMipLevel, uint32_t mipLevelsCount, uint32_t baseArrayLayer, uint32_t arrayLayersCount)
    {
      this->imageData = imageData;
      this->baseMipLevel = baseMipLevel;
      this->mipLevelsCount = mipLevelsCount;
      this->baseArrayLayer = baseArrayLayer;
      this->arrayLayersCount = arrayLayersCount;

      vk::Format format = imageData->GetFormat();
      vk::ImageAspectFlags aspectFlags;


      auto subresourceRange = vk::ImageSubresourceRange()
        .setAspectMask(imageData->GetAspectFlags())
        .setBaseMipLevel(baseMipLevel)
        .setLevelCount(mipLevelsCount)
        .setBaseArrayLayer(baseArrayLayer)
        .setLayerCount(arrayLayersCount);


      vk::ImageViewType viewType;
      if (imageData->GetType() == vk::ImageType::e1D)
        viewType = arrayLayersCount == 1u ? vk::ImageViewType::e1D : vk::ImageViewType::e1DArray;
      if (imageData->GetType() == vk::ImageType::e2D)
        viewType = arrayLayersCount == 1u ? vk::ImageViewType::e2D : vk::ImageViewType::e2DArray;
      if (imageData->GetType() == vk::ImageType::e3D)
      {
        assert(arrayLayersCount == 1u);
        viewType = vk::ImageViewType::e3D;
      }


      auto imageViewCreateInfo = vk::ImageViewCreateInfo()
        .setImage(imageData->GetHandle())
        .setViewType(viewType)
        .setFormat(format)
        .setSubresourceRange(subresourceRange);
      imageView = logicalDevice.createImageViewUnique(imageViewCreateInfo);
    }
    ImageView(vk::Device logicalDevice, legit::ImageData *cubemapImageData, uint32_t baseMipLevel, uint32_t mipLevelsCount)
    {
      this->imageData = cubemapImageData;
      this->baseMipLevel = baseMipLevel;
      this->mipLevelsCount = mipLevelsCount;
      this->baseArrayLayer = 0;
      this->arrayLayersCount = 6;

      vk::Format format = imageData->GetFormat();
      vk::ImageAspectFlags aspectFlags;


      auto subresourceRange = vk::ImageSubresourceRange()
        .setAspectMask(imageData->GetAspectFlags())
        .setBaseMipLevel(baseMipLevel)
        .setLevelCount(mipLevelsCount)
        .setBaseArrayLayer(baseArrayLayer)
        .setLayerCount(arrayLayersCount);


      vk::ImageViewType viewType = vk::ImageViewType::eCube;
      assert(imageData->GetType() == vk::ImageType::e2D);
      assert(imageData->GetArrayLayersCount() == 6);

      auto imageViewCreateInfo = vk::ImageViewCreateInfo()
        .setImage(imageData->GetHandle())
        .setViewType(viewType)
        .setFormat(format)
        .setSubresourceRange(subresourceRange);
      imageView = logicalDevice.createImageViewUnique(imageViewCreateInfo);
    }
  private:
    vk::UniqueImageView imageView;
    legit::ImageData *imageData;
    uint32_t baseMipLevel;
    uint32_t mipLevelsCount;

    uint32_t baseArrayLayer;
    uint32_t arrayLayersCount;

    friend class legit::Swapchain;
    friend class legit::RenderTarget;
  };
}