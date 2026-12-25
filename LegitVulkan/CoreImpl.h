#include <iostream>

#include <vector>
#include <set>
#include <span>

namespace legit
{
  static std::vector<const char *> GetCStrArray(const Span<std::string> &strings)
  {
    std::vector<const char *> res;
    for(const auto &string : strings)
    {
      res.push_back(string.c_str());
    }
    return res;
  }

  static bool CheckInstanceExtensions(std::vector<const char*> required_extensions)
  {
    auto supported_extensions = vk::enumerateInstanceExtensionProperties();
    std::set<std::string> supported_extensions_map;

    for (auto supported_extension : supported_extensions)
    {
      supported_extensions_map.insert(supported_extension.extensionName);
    }

    for (auto required_extension : required_extensions)
    {
      if (!supported_extensions_map.count(std::string(required_extension)))
      {
        std::cout << "[CRITICAL]: Unsupported Instance extension: " << required_extension << "\n";
        std::cout << "Supported Instance extensions:\n";
        for (auto supported_extension : supported_extensions)
        {
          std::cout << "  " << supported_extension.extensionName << "\n";
        }
        return false;
      }
    }
    return true;
  }

  static bool CheckValidationLayers(std::vector<const char*> required_layers)
  {
    auto supported_layers = vk::enumerateInstanceLayerProperties();
    std::set<std::string> supported_layers_set;
    for (auto supported_layer : supported_layers)
    {
      supported_layers_set.insert(supported_layer.layerName);
    }
    for (auto required_layer : required_layers)
    {
      if (!supported_layers_set.count(std::string(required_layer)))
      {
        std::cout << "[CRITICAL]: Unsupported ValidationLayer: " << required_layer << "\n";
        std::cout << "Supported ValidationLayers:\n";
        for (auto supported_layer : supported_layers)
        {
          std::cout << "  " << supported_layer.layerName << "\n";
        }
        return false;
      }
    }
    return true;
  }

  static bool CheckDeviceExtensions(vk::PhysicalDevice physical_device, std::vector<const char*> required_extensions)
  {
    auto supported_extensions = physical_device.enumerateDeviceExtensionProperties();
    std::set<std::string> supported_extensions_map;
    for (auto supported_extension : supported_extensions)
    {
      supported_extensions_map.insert(supported_extension.extensionName);
    }
    for (auto required_extension : required_extensions)
    {
      if (!supported_extensions_map.count(std::string(required_extension)))
      {
        std::cout << "[CRITICAL]: Unsupported PhysicalDevice extension: " << required_extension << "\n";
        std::cout << "Supported Device extensions:\n";
        for (auto supported_extension : supported_extensions)
        {
          std::cout << "  " << supported_extension.extensionName << "\n";
        }
        return false;
      }
    }
    return true;
  }

  Core::Core(
    Span<std::string> instance_extensions,
    Span<std::string> device_extensions,
    std::optional<WindowDesc> compatible_window_desc,
    bool enable_debugging,
    vk::PhysicalDeviceFeatures physical_device_features,
    void *physical_device_chain_features)
  {
    std::vector<const char*> res_intance_extensions = GetCStrArray(instance_extensions);
    std::vector<const char*> validation_layers;
    if (enable_debugging)
    {
      validation_layers.push_back("VK_LAYER_KHRONOS_validation");
    }
    
    bool enable_raytracing = false;
    for(const auto &extension : device_extensions)
    {
      if(extension == "VK_KHR_acceleration_structure")
      {
        enable_raytracing = true;
        break;
      }
    }

    std::vector<const char*> res_device_extensions = GetCStrArray(device_extensions);
    res_device_extensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    res_device_extensions.push_back("VK_EXT_shader_atomic_float");

    if (!CheckInstanceExtensions(res_intance_extensions))
    {
      throw std::runtime_error("[CRITICAL]: Instance extension unsupported");
    }
    if (!CheckValidationLayers(validation_layers))
    {
      std::cout << "[BAD BUT NOT CRITICAL]: Validation layer unsupported, falling back to not using validation\n";
      validation_layers.clear();
      enable_debugging = false;
    }
    else
    {
      res_intance_extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    }

    this->instance = CreateInstance(res_intance_extensions, validation_layers);
    VULKAN_HPP_DEFAULT_DISPATCHER.init(this->instance.get());
    
    //loader = vk::DispatchLoaderDynamic();
    loader = vk::detail::DispatchLoaderDynamic(instance.get(), vkGetInstanceProcAddr);

    

    if(enable_debugging)
      this->debug_utils_messenger = CreateDebugUtilsMessenger(instance.get(), DebugMessageCallback, loader);
    this->physical_device = FindPhysicalDevice(instance.get());
    
    if (!CheckDeviceExtensions(physical_device, res_device_extensions))
    {
      throw std::runtime_error("Device extension unsupported");
    }

    if(compatible_window_desc)
    {
      vk::UniqueSurfaceKHR compatible_surface;
      compatible_surface = CreateSurface(instance.get(), *compatible_window_desc);
      this->queue_family_indices = FindQueueFamilyIndices(physical_device, compatible_surface.get());
    }
  
      
    this->logical_device = CreateLogicalDevice(
      physical_device,
      queue_family_indices,
      res_device_extensions,
      physical_device_features,
      physical_device_chain_features);


    this->graphics_queue = GetDeviceQueue(logical_device.get(), queue_family_indices.graphics_family_index);
    this->present_queue = GetDeviceQueue(logical_device.get(), queue_family_indices.present_family_index);
    this->command_pool = CreateCommandPool(logical_device.get(), queue_family_indices.graphics_family_index);

    this->descriptor_set_cache.reset(new legit::DescriptorSetCache(logical_device.get(), enable_raytracing));
    this->pipeline_cache.reset(new legit::PipelineCache(logical_device.get(), this->descriptor_set_cache.get()));

    this->render_graph.reset(new legit::RenderGraph(physical_device, logical_device.get(), loader));
  }
  Core::~Core()
  {
  }
  void Core::ClearCaches()
  {
    this->descriptor_set_cache->Clear();
    this->pipeline_cache->Clear();
  }
  std::unique_ptr<Swapchain> Core::CreateSwapchain(WindowDesc window_desc, glm::uvec2 default_size, uint32_t images_count, vk::PresentModeKHR preferred_mode)
  {
    auto swapchain = std::unique_ptr<Swapchain>(new Swapchain(
      instance.get(),
      physical_device,
      logical_device.get(),
      window_desc,
      default_size,
      images_count,
      queue_family_indices,
      preferred_mode));
    return swapchain;
  }
    
  void Core::SetDebugName(legit::ImageData *image_data, std::string name)
  {
    SetObjectDebugName(image_data->GetHandle(), name);
    image_data->SetDebugName(name);
  }

  vk::CommandPool Core::GetCommandPool()
  {
    return command_pool.get();
  }
  vk::Device Core::GetLogicalDevice()
  {
    return logical_device.get();
  }
  vk::PhysicalDevice Core::GetPhysicalDevice()
  {
    return physical_device;
  }
  legit::RenderGraph *Core::GetRenderGraph()
  {
    return render_graph.get();
  }
  std::vector<vk::UniqueCommandBuffer> Core::AllocateCommandBuffers(size_t count)
  {
    auto command_buffer_allocate_info = vk::CommandBufferAllocateInfo()
      .setCommandPool(command_pool.get())
      .setLevel(vk::CommandBufferLevel::ePrimary)
      .setCommandBufferCount(uint32_t(count));
    
    return logical_device->allocateCommandBuffersUnique(command_buffer_allocate_info);
  }
  vk::UniqueSemaphore Core::CreateVulkanSemaphore()
  {
    auto semaphore_info = vk::SemaphoreCreateInfo();
    return logical_device->createSemaphoreUnique(semaphore_info);
  }
  vk::UniqueFence Core::CreateFence(bool state)
  {
    auto fence_info = vk::FenceCreateInfo();
    if(state)
      fence_info.setFlags(vk::FenceCreateFlagBits::eSignaled);
    return logical_device->createFenceUnique(fence_info);
  }
  void Core::WaitForFence(vk::Fence fence)
  {
    auto res = logical_device->waitForFences({ fence }, true, std::numeric_limits<uint64_t>::max());
  }
  void Core::ResetFence(vk::Fence fence)
  {
    logical_device->resetFences({ fence });
  }
  void Core::WaitIdle()
  {
    logical_device->waitIdle();
  }
  vk::Queue Core::GetGraphicsQueue()
  {
    return graphics_queue;
  }
  vk::Queue Core::GetPresentQueue()
  {
    return present_queue;
  }
  uint32_t Core::GetDynamicMemoryAlignment()
  {
    return uint32_t(physical_device.getProperties().limits.minUniformBufferOffsetAlignment);
  }
  legit::DescriptorSetCache *Core::GetDescriptorSetCache()
  {
    return descriptor_set_cache.get();
  }
  legit::PipelineCache *Core::GetPipelineCache()
  {
    return pipeline_cache.get();
  }
  
  vk::detail::DispatchLoaderDynamic Core::GetLoader()
  {
    return loader;
  }

  QueueFamilyIndices Core::GetQueueFamilyIndices()
  {
    return queue_family_indices;
  }

  vk::UniqueInstance Core::CreateInstance(Span<const char*> instance_extensions, Span<const char*> validation_layers)
  {
    auto app_info = vk::ApplicationInfo()
      .setPApplicationName("Legit app")
      .setApplicationVersion(VK_MAKE_VERSION(-1, 0, 0))
      .setPEngineName("Legit engine")
      .setEngineVersion(VK_MAKE_VERSION(-1, 0, 0))
      .setApiVersion(VK_API_VERSION_1_2);

    auto instance_create_info = vk::InstanceCreateInfo()
      .setPApplicationInfo(&app_info)
      .setPEnabledExtensionNames(instance_extensions)
      .setPEnabledLayerNames(validation_layers);

    return vk::createInstanceUnique(instance_create_info);
  }

  vk::UniqueHandle<vk::DebugUtilsMessengerEXT, vk::detail::DispatchLoaderDynamic> Core::CreateDebugUtilsMessenger(vk::Instance instance, vk::PFN_DebugUtilsMessengerCallbackEXT debug_callback, vk::detail::DispatchLoaderDynamic &loader)
  {
    auto messenger_create_info = vk::DebugUtilsMessengerCreateInfoEXT()
      .setMessageSeverity(vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning | vk::DebugUtilsMessageSeverityFlagBitsEXT::eError/* | vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo*/)
      .setMessageType(vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral | vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance | vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation)
      .setPfnUserCallback(debug_callback)
      .setPUserData(nullptr); // Optional

    return instance.createDebugUtilsMessengerEXTUnique(messenger_create_info, nullptr, loader);
  }

  
  vk::Bool32 Core::DebugMessageCallback(
    vk::DebugUtilsMessageSeverityFlagBitsEXT       message_severity,
    vk::DebugUtilsMessageTypeFlagsEXT              message_types,
    const vk::DebugUtilsMessengerCallbackDataEXT * p_callback_data,
    void *p_user_data )
  {
    std::cerr << "validation layer: " << p_callback_data->pMessage << std::endl;

    return VK_FALSE;
  }

  vk::PhysicalDevice Core::FindPhysicalDevice(vk::Instance instance)
  {
    std::vector<vk::PhysicalDevice> physical_devices = instance.enumeratePhysicalDevices();
    std::cout << "Found " << physical_devices.size() << " physical device(s)\n";
    vk::PhysicalDevice physical_device = nullptr;
    for (const auto& device : physical_devices) 
    {
      vk::PhysicalDeviceProperties device_properties = device.getProperties();
      std::cout << "  Physical device found: " << device_properties.deviceName;
      vk::PhysicalDeviceFeatures device_features = device.getFeatures();

      if(device_properties.deviceType == vk::PhysicalDeviceType::eDiscreteGpu)
      {
        physical_device = device;
        std::cout << " <-- Using this device";
      }
      
      /*vk::PhysicalDeviceFeatures2 deviceFeatures2 = {};
      vk::PhysicalDeviceVulkan12Features deviceVulkan12Features = {};
      deviceFeatures2.pNext = &deviceVulkan12Features;
      device.getFeatures2(&deviceFeatures2);*/
      
      std::cout << "\n";
    }
    if(!physical_device)
      throw std::runtime_error("Failed to find physical device");
    return physical_device;
  }

  QueueFamilyIndices Core::FindQueueFamilyIndices(vk::PhysicalDevice physical_device, vk::SurfaceKHR surface)
  {
    std::vector<vk::QueueFamilyProperties> queue_families = physical_device.getQueueFamilyProperties();

    QueueFamilyIndices queue_family_indices;
    queue_family_indices.graphics_family_index = uint32_t(-1);
    queue_family_indices.present_family_index = uint32_t(-1);
    for (uint32_t family_index = 0; family_index < queue_families.size(); family_index++)
    {
      if (queue_families[family_index].queueFlags & vk::QueueFlagBits::eGraphics && queue_families[family_index].queueCount > 0 && queue_family_indices.graphics_family_index == uint32_t(-1))
        queue_family_indices.graphics_family_index = family_index;

      if(physical_device.getSurfaceSupportKHR(family_index, surface) && queue_families[family_index].queueCount > 0 && queue_family_indices.present_family_index == uint32_t(-1))
        queue_family_indices.present_family_index = family_index;
    }
    if(queue_family_indices.graphics_family_index == uint32_t(-1))
      throw std::runtime_error("Failed to find appropriate queue families");
    return queue_family_indices;
  }

  vk::UniqueDevice Core::CreateLogicalDevice(
    vk::PhysicalDevice physical_device,
    QueueFamilyIndices family_indices,
    Span<const char*> device_extensions,
    vk::PhysicalDeviceFeatures physical_device_features,
    void *physical_device_chain_features
  )
  {
    std::set<uint32_t> unique_queue_family_indices = { family_indices.graphics_family_index, family_indices.present_family_index };

    std::vector<vk::DeviceQueueCreateInfo> queue_create_infos;
    float queue_priority = 1.0f;
    for (uint32_t queue_family : unique_queue_family_indices) {
      auto queue_create_info = vk::DeviceQueueCreateInfo()
        .setQueueFamilyIndex(queue_family)
        .setQueueCount(1)
        .setPQueuePriorities(&queue_priority);

      queue_create_infos.push_back(queue_create_info);
    }

    auto device_create_info = vk::DeviceCreateInfo()
      .setQueueCreateInfoCount(uint32_t(queue_create_infos.size()))
      .setPQueueCreateInfos(queue_create_infos.data())
      .setPEnabledFeatures(&physical_device_features)
      .setPEnabledExtensionNames(device_extensions)
      .setPNext(physical_device_chain_features);

    return physical_device.createDeviceUnique(device_create_info);
  }
  vk::Queue Core::GetDeviceQueue(vk::Device logical_device, uint32_t queue_family_index)
  {
    return logical_device.getQueue(queue_family_index, 0);
  }
  vk::UniqueCommandPool Core::CreateCommandPool(vk::Device logical_device, uint32_t family_index)
  {
    auto command_pool_info = vk::CommandPoolCreateInfo()
      //.setFlags(vk::CommandPoolCreateFlagBits::eTransient)
      .setFlags(vk::CommandPoolCreateFlagBits::eResetCommandBuffer)
      .setQueueFamilyIndex(family_index);
    return logical_device.createCommandPoolUnique(command_pool_info);
  }
}