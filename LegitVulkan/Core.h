#include <iostream>
#include <optional>
#include <vector>
#include <set>
namespace legit
{
  class Swapchain;
  class RenderGraph;
  class Core
  {
  public:    
    inline Core(
      Span<std::string> instance_extensions,
      Span<std::string> device_extensions,
      std::optional<WindowDesc> compatible_window_desc,
      bool enable_debugging,
      vk::PhysicalDeviceFeatures physical_device_features = {},
      void *physical_device_chain_features = nullptr);

    inline ~Core();
    inline void ClearCaches();
    inline std::unique_ptr<Swapchain> CreateSwapchain(WindowDesc window_desc, glm::uvec2 default_size, uint32_t images_count, vk::PresentModeKHR preferred_mode);


    template<typename Handle, typename Loader>
    static inline void SetObjectDebugName(vk::Device logical_device, Loader& loader, Handle obj_handle, std::string name)
    {
      auto name_info = vk::DebugUtilsObjectNameInfoEXT()
        .setObjectHandle(uint64_t(typename Handle::CType(obj_handle)))
        .setObjectType(obj_handle.objectType)
        .setPObjectName(name.c_str());
      if(loader.vkSetDebugUtilsObjectNameEXT)
        auto res = logical_device.setDebugUtilsObjectNameEXT(&name_info, loader);
    }

    template<typename T>
    void SetObjectDebugName(T obj_handle, std::string name)
    {
      SetObjectDebugName(logical_device.get(), loader, obj_handle, name);
    }
    
    inline void SetDebugName(legit::ImageData* image_data, std::string name);

    inline vk::CommandPool GetCommandPool();
    inline vk::Device GetLogicalDevice();
    inline vk::PhysicalDevice GetPhysicalDevice();
    inline legit::RenderGraph* GetRenderGraph();
    inline std::vector<vk::UniqueCommandBuffer> AllocateCommandBuffers(size_t count);
    inline vk::UniqueSemaphore CreateVulkanSemaphore();
    inline vk::UniqueFence CreateFence(bool state);
    inline void WaitForFence(vk::Fence fence);
    inline void ResetFence(vk::Fence fence);
    inline void WaitIdle();
    inline vk::Queue GetGraphicsQueue();
    inline vk::Queue GetPresentQueue();
    inline uint32_t GetDynamicMemoryAlignment();
    inline legit::DescriptorSetCache* GetDescriptorSetCache();
    inline legit::PipelineCache* GetPipelineCache();
    inline vk::detail::DispatchLoaderDynamic GetLoader();
    inline QueueFamilyIndices GetQueueFamilyIndices();
  private:

    static inline vk::UniqueInstance CreateInstance(Span<const char*> instance_extensions, Span<const char*> validation_layers);

    static inline vk::UniqueHandle<vk::DebugUtilsMessengerEXT, vk::detail::DispatchLoaderDynamic> CreateDebugUtilsMessenger(vk::Instance instance, vk::PFN_DebugUtilsMessengerCallbackEXT debug_callback, vk::detail::DispatchLoaderDynamic& loader);

    static inline vk::Bool32 DebugMessageCallback(
      vk::DebugUtilsMessageSeverityFlagBitsEXT       message_severity,
      vk::DebugUtilsMessageTypeFlagsEXT              message_types,
      const vk::DebugUtilsMessengerCallbackDataEXT * p_callback_data,
      void *p_user_data );

    friend class Swapchain;
    static inline vk::PhysicalDevice FindPhysicalDevice(vk::Instance instance);

    static inline QueueFamilyIndices FindQueueFamilyIndices(vk::PhysicalDevice physical_device, vk::SurfaceKHR surface);

    static inline vk::UniqueDevice CreateLogicalDevice(
      vk::PhysicalDevice physical_device,
      QueueFamilyIndices family_indices,
      Span<const char*> device_extensions,
      vk::PhysicalDeviceFeatures physical_device_features,
      void *physical_device_chain_features);
    static inline vk::Queue GetDeviceQueue(vk::Device logical_device, uint32_t queue_family_index);
    static inline vk::UniqueCommandPool CreateCommandPool(vk::Device logical_device, uint32_t family_index);

    vk::UniqueInstance instance;
    vk::detail::DispatchLoaderDynamic loader;
    vk::UniqueHandle<vk::DebugUtilsMessengerEXT, vk::detail::DispatchLoaderDynamic> debug_utils_messenger;
    vk::PhysicalDevice physical_device;
    vk::UniqueDevice logical_device;
    vk::UniqueCommandPool command_pool;
    vk::Queue graphics_queue;
    vk::Queue present_queue;

    std::unique_ptr<legit::DescriptorSetCache> descriptor_set_cache;
    std::unique_ptr<legit::PipelineCache> pipeline_cache;
    std::unique_ptr<legit::RenderGraph> render_graph;


    QueueFamilyIndices queue_family_indices;
  };
}