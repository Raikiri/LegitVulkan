namespace legit
{
  class Framebuffer
  {
  public:
    vk::Framebuffer GetHandle() const
    {
      return framebuffer.get();
    }
    Framebuffer(vk::Device logical_device, const std::vector<const ImageView*> &image_views, vk::Extent2D size, vk::RenderPass render_pass)
    {
      std::vector<vk::ImageView> image_view_handles;
      for (auto image_view : image_views)
        image_view_handles.push_back(image_view->GetHandle());

      auto framebuffer_info = vk::FramebufferCreateInfo()
        .setAttachmentCount(uint32_t(image_view_handles.size()))
        .setPAttachments(image_view_handles.data())
        .setRenderPass(render_pass)
        .setWidth(size.width)
        .setHeight(size.height)
        .setLayers(1);

      this->framebuffer = logical_device.createFramebufferUnique(framebuffer_info);
    }
  private:
    vk::UniqueFramebuffer framebuffer;
  };
}