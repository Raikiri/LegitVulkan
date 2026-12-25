namespace legit
{
  class Swapchain
  {
  public:
    vk::Format GetFormat()
    {
      return this->surface_format.format;
    }
    vk::Extent2D GetSize()
    {
      return extent;
    }
    size_t GetImagesCount()
    {
      return this->images.size();
    }
    ImageView* GetImageView(size_t image_index)
    {
      assert(image_index < this->images.size());
      return this->images[image_index].image_view.get();
    }
    vk::ResultValue<uint32_t> AcquireNextImage(vk::Semaphore signal_semaphore)
    {
      return logical_device.acquireNextImageKHR(swapchain.get(), std::numeric_limits<uint64_t>::max(), signal_semaphore, nullptr);
    }
    vk::SwapchainKHR GetHandle()
    {
      return swapchain.get();
    }
  private:
    Swapchain(vk::Instance instance, vk::PhysicalDevice physical_device, vk::Device logical_device, WindowDesc window_desc, glm::uvec2 default_size, uint32_t desired_images_count, QueueFamilyIndices queue_family_indices, vk::PresentModeKHR preferred_mode)
    {
      this->logical_device = logical_device;
      this->surface = legit::CreateSurface(instance, window_desc);
      
      if (queue_family_indices.present_family_index == uint32_t(-1) || !physical_device.getSurfaceSupportKHR(queue_family_indices.present_family_index, surface.get()))
        throw std::runtime_error("Window surface is incompatible with device");

      this->surface_details = GetSurfaceDetails(physical_device, surface.get());

      this->surface_format = FindSwapchainSurfaceFormat(surface_details.formats);
      this->present_mode = FindSwapchainPresentMode(surface_details.present_modes, preferred_mode);
      this->extent = FindSwapchainExtent(surface_details.capabilities, vk::Extent2D(default_size.x, default_size.y));

      uint32_t image_count = std::max(surface_details.capabilities.minImageCount, desired_images_count);
      if (surface_details.capabilities.maxImageCount > 0 && image_count > surface_details.capabilities.maxImageCount)
        image_count = surface_details.capabilities.maxImageCount;

      auto swapchain_create_info = vk::SwapchainCreateInfoKHR()
        .setSurface(surface.get())
        .setMinImageCount(image_count)
        .setImageFormat(surface_format.format)
        .setImageColorSpace(surface_format.colorSpace)
        .setImageExtent(extent)
        .setImageArrayLayers(1)
        .setImageUsage(vk::ImageUsageFlagBits::eColorAttachment)
        .setPreTransform(surface_details.capabilities.currentTransform)
        .setCompositeAlpha(vk::CompositeAlphaFlagBitsKHR::eOpaque)
        .setPresentMode(present_mode)
        .setClipped(true)
        .setOldSwapchain(nullptr);

      uint32_t family_indices[] = { queue_family_indices.graphics_family_index, queue_family_indices.present_family_index };

      if (queue_family_indices.graphics_family_index != queue_family_indices.present_family_index)
      {
        swapchain_create_info
          .setImageSharingMode(vk::SharingMode::eConcurrent)
          .setQueueFamilyIndexCount(2)
          .setPQueueFamilyIndices(family_indices);
      }
      else 
      {
        swapchain_create_info
          .setImageSharingMode(vk::SharingMode::eExclusive);
      }
      this->swapchain = logical_device.createSwapchainKHRUnique(swapchain_create_info);

      std::vector<vk::Image> swapchain_images = logical_device.getSwapchainImagesKHR(swapchain.get());

      this->images.clear();
      
      
      for (size_t image_index = 0; image_index < swapchain_images.size(); image_index++)
      {
        Image newbie;
        newbie.image_data = std::unique_ptr<ImageData>(new ImageData(swapchain_images[image_index], vk::ImageType::e2D, glm::vec3(extent.width, extent.height, 1), 1, 1, surface_format.format, legit::ImageUsageTypes::Unknown));
        newbie.image_view = std::unique_ptr<ImageView>(new ImageView(logical_device, newbie.image_data.get(), 0, 1, 0, 1));

        this->images.emplace_back(std::move(newbie));
      }
    }

    struct SurfaceDetails
    {
      vk::SurfaceCapabilitiesKHR capabilities;
      std::vector<vk::SurfaceFormatKHR> formats;
      std::vector<vk::PresentModeKHR> present_modes;
    };
    static SurfaceDetails GetSurfaceDetails(vk::PhysicalDevice physical_device, vk::SurfaceKHR surface)
    {
      SurfaceDetails surface_details;
      surface_details.capabilities = physical_device.getSurfaceCapabilitiesKHR(surface);
      surface_details.formats = physical_device.getSurfaceFormatsKHR(surface);
      surface_details.present_modes = physical_device.getSurfacePresentModesKHR(surface);

      return surface_details;
    }
    static vk::SurfaceFormatKHR FindSwapchainSurfaceFormat(const std::vector<vk::SurfaceFormatKHR>& available_formats)
    {
      vk::SurfaceFormatKHR best_format = { vk::Format::eB8G8R8A8Srgb, vk::ColorSpaceKHR::eSrgbNonlinear };
      if (available_formats.size() == 1 && available_formats[0].format == vk::Format::eUndefined)
      {
        return best_format;
      }

      for (const auto& available_format : available_formats)
      {
        if (available_format.format == best_format.format && available_format.colorSpace == best_format.colorSpace)
          return available_format;
      }
      throw std::runtime_error("No suitable format found");
      return best_format;
    }

    static vk::PresentModeKHR FindSwapchainPresentMode(const std::vector<vk::PresentModeKHR> available_present_modes, vk::PresentModeKHR preferred_mode)
    {
      for (const auto& available_present_mode : available_present_modes)
      {
        //if (availablePresentMode == vk::PresentModeKHR::eMailbox)
        if (available_present_mode == preferred_mode)
          return available_present_mode;
      }

      return vk::PresentModeKHR::eFifo;
    }

    static vk::Extent2D FindSwapchainExtent(const vk::SurfaceCapabilitiesKHR& capabilities, vk::Extent2D window_size)
    {
      if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
      {
        return capabilities.currentExtent;
      }
      else
      {
        vk::Extent2D actual_extent = window_size;

        actual_extent.width = std::max(capabilities.minImageExtent.width, std::min(capabilities.maxImageExtent.width, actual_extent.width));
        actual_extent.height = std::max(capabilities.minImageExtent.height, std::min(capabilities.maxImageExtent.height, actual_extent.height));

        return actual_extent;
      }
    }

    vk::Device logical_device;
    vk::SurfaceFormatKHR surface_format;
    vk::PresentModeKHR present_mode;
    vk::Extent2D extent;
    
    struct Image
    {
      std::unique_ptr<legit::ImageData> image_data;
      std::unique_ptr<legit::ImageView> image_view;
    };
    std::vector<Image> images;

    vk::UniqueSurfaceKHR surface;
    vk::UniqueSwapchainKHR swapchain;
    SurfaceDetails surface_details;

    friend class Core;
  };
}