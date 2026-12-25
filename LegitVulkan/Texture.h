namespace legit
{
  struct Texture
  {
    Texture(legit::Core *core, vk::ImageCreateInfo image_create_info, std::string debug_name) :
      image_create_info(image_create_info),
      debug_name(debug_name)
    {
      image.reset(new legit::Image(core->GetPhysicalDevice(), core->GetLogicalDevice(), image_create_info, vk::MemoryPropertyFlagBits::eDeviceLocal));
      CreateImageViews(core, image_create_info, debug_name);
      core->SetObjectDebugName(image->GetImageData()->GetHandle(), debug_name + "[image]");
    }
    Texture(legit::Core *core, vk::ImageCreateInfo image_create_info, vk::CommandBuffer command_buffer, legit::ImageUsageTypes base_usage_type, std::string debug_name) :
      image_create_info(image_create_info),
      debug_name(debug_name)
    {
      image.reset(new legit::Image(core->GetPhysicalDevice(), core->GetLogicalDevice(), image_create_info, command_buffer, base_usage_type, vk::MemoryPropertyFlagBits::eDeviceLocal));
      CreateImageViews(core, image_create_info, debug_name);
      core->SetObjectDebugName(image->GetImageData()->GetHandle(), debug_name + "[image]");
    }
    glm::uvec3 GetBaseSize() {return glm::uvec3(image_create_info.extent.width, image_create_info.extent.height, image_create_info.extent.depth);}
    legit::Image *GetImage() {return image.get();}
    const legit::ImageView *GetImageView() const {return image_view.get();}
    const legit::ImageView *GetMipImageView(uint32_t mip_level) const{return mip_image_views[mip_level].get();};
    size_t GetMipsCount() const{return mip_image_views.size();}
  private:
    void CreateImageViews(legit::Core *core, vk::ImageCreateInfo image_create_info, std::string debug_name)
    {
      mip_image_views.resize(image_create_info.mipLevels);
      if(image_create_info.flags & vk::ImageCreateFlagBits::eCubeCompatible)
      {
        assert(image_create_info.imageType == vk::ImageType::e2D);
        assert(image_create_info.arrayLayers == 6);
        image_view.reset(new legit::ImageView(core->GetLogicalDevice(), image->GetImageData(), 0, image_create_info.mipLevels));
        core->SetObjectDebugName(image_view->GetHandle(), debug_name + "[cube view complete]");
        for(uint32_t mip_level = 0; mip_level < image_create_info.mipLevels; mip_level++)
        {
          mip_image_views[mip_level].reset(new legit::ImageView(core->GetLogicalDevice(), image->GetImageData(), mip_level, 1u));
          core->SetObjectDebugName(mip_image_views[mip_level]->GetHandle(), debug_name + "[cube view mip " + std::to_string(mip_level) + "]");
        }
      }else
      {
        image_view.reset(new legit::ImageView(core->GetLogicalDevice(), image->GetImageData(), 0, image_create_info.mipLevels, 0u, image_create_info.arrayLayers));
        core->SetObjectDebugName(image_view->GetHandle(), debug_name + "[image view complete]");
        for(uint32_t mip_level = 0; mip_level < image_create_info.mipLevels; mip_level++)
        {
          mip_image_views[mip_level].reset(new legit::ImageView(core->GetLogicalDevice(), image->GetImageData(), mip_level, 1u, 0u, image_create_info.arrayLayers));
          core->SetObjectDebugName(mip_image_views[mip_level]->GetHandle(), debug_name + "[image view mip " + std::to_string(mip_level) + "]");
        }
      }
    }
    std::string debug_name;
    vk::ImageCreateInfo image_create_info;
    std::unique_ptr<legit::Image> image;
    std::unique_ptr<legit::ImageView> image_view;
    std::vector<std::unique_ptr<legit::ImageView> > mip_image_views;
  };
}