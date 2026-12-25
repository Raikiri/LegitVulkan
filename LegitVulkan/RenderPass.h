#pragma once
namespace vk
{
  static bool operator < (const vk::ClearValue &v0, const vk::ClearValue &v1)
  {
    return
      std::tie(v0.color.int32[0], v0.color.int32[1], v0.color.int32[2], v0.color.int32[3]) <
      std::tie(v1.color.int32[0], v1.color.int32[1], v1.color.int32[2], v1.color.int32[3]);
  }
}
namespace legit
{
  class RenderPass
  {
  public:
    vk::RenderPass GetHandle()
    {
      return render_pass.get();
    }
    size_t GetColorAttachmentsCount()
    {
      return color_attachment_descs.size();
    }
    struct AttachmentDesc
    {
      vk::Format format;
      vk::AttachmentLoadOp load_op;
      vk::ClearValue clear_value;
      bool operator <(const AttachmentDesc &other) const
      {
        return 
          std::tie(      format,       load_op,       clear_value) <
          std::tie(other.format, other.load_op, other.clear_value);
      }
    };
    RenderPass(vk::Device logical_device, std::vector<AttachmentDesc> _colorAttachments, AttachmentDesc _depthAttachment)
    {
      this->color_attachment_descs = _colorAttachments;
      this->depth_attachment_desc = _depthAttachment;

      /*auto subpassDependency = vk::SubpassDependency()
        .setSrcSubpass(VK_SUBPASS_EXTERNAL)
        .setDstSubpass(0);*/

      std::vector <vk::AttachmentReference> color_attachment_refs;

      uint32_t curr_attachment_index = 0;

      std::vector<vk::AttachmentDescription> attachment_descs;
      for (auto color_attachment_desc : color_attachment_descs)
      {
        /*auto srcAccessPattern = GetImageAccessPattern(colorAttachmentDesc.srcUsageType, true);
        auto dstAccessPattern = GetImageAccessPattern(colorAttachmentDesc.dstUsageType, false);*/

        color_attachment_refs.push_back(vk::AttachmentReference()
          .setAttachment(curr_attachment_index++)
          .setLayout(vk::ImageLayout::eColorAttachmentOptimal));

        auto attachment_desc = vk::AttachmentDescription()
          .setFormat(color_attachment_desc.format)
          .setSamples(vk::SampleCountFlagBits::e1)
          .setLoadOp(color_attachment_desc.load_op)
          .setStoreOp(vk::AttachmentStoreOp::eStore)
          .setStencilLoadOp(vk::AttachmentLoadOp::eDontCare)
          .setStencilStoreOp(vk::AttachmentStoreOp::eDontCare)
          /*.setInitialLayout(srcAccessPattern.layout)
          .setFinalLayout(dstAccessPattern.layout)*/
          .setInitialLayout(vk::ImageLayout::eColorAttachmentOptimal)
          .setFinalLayout(vk::ImageLayout::eColorAttachmentOptimal);
        attachment_descs.push_back(attachment_desc);

        /*subpassDependency.srcStageMask |= srcAccessPattern.stage;
        subpassDependency.srcAccessMask |= srcAccessPattern.accessMask;
        subpassDependency.dstStageMask |= dstAccessPattern.stage;
        subpassDependency.dstAccessMask |= dstAccessPattern.accessMask;*/

        /*auto subpassDependency1 = vk::SubpassDependency()
          .setSrcSubpass(VK_SUBPASS_EXTERNAL)
          .setSrcStageMask(vk::PipelineStageFlagBits::eComputeShader)
          .setSrcAccessMask(vk::AccessFlagBits::eShaderWrite)
          .setDstSubpass(0)
          .setDstStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput)
          .setDstAccessMask(vk::AccessFlagBits::eColorAttachmentRead | vk::AccessFlagBits::eColorAttachmentWrite);

        auto subpassDependency2 = vk::SubpassDependency()
          .setSrcSubpass(0)
          .setSrcStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput)
          .setSrcAccessMask(vk::AccessFlagBits::eColorAttachmentWrite)
          .setDstSubpass(VK_SUBPASS_EXTERNAL)
          .setDstStageMask(vk::PipelineStageFlagBits::eComputeShader)
          .setDstAccessMask(vk::AccessFlagBits::eShaderRead);*/
      }

      
      auto subpass = vk::SubpassDescription()
        .setPipelineBindPoint(vk::PipelineBindPoint::eGraphics)
        .setColorAttachmentCount(uint32_t(color_attachment_refs.size()))
        .setPColorAttachments(color_attachment_refs.data());

      vk::AttachmentDescription depth_desc;
      vk::AttachmentReference depth_ref;
      if (depth_attachment_desc.format != vk::Format::eUndefined)
      {
        /*auto srcAccessPattern = GetImageAccessPattern(depthAttachmentDesc.srcUsageType, true);
        auto dstAccessPattern = GetImageAccessPattern(depthAttachmentDesc.dstUsageType, false);*/

        depth_ref
          .setAttachment(curr_attachment_index++)
          .setLayout(vk::ImageLayout::eDepthStencilAttachmentOptimal);

        auto attachment_desc = vk::AttachmentDescription()
          .setFormat(depth_attachment_desc.format)
          .setSamples(vk::SampleCountFlagBits::e1)
          .setLoadOp(depth_attachment_desc.load_op)
          .setStoreOp(vk::AttachmentStoreOp::eStore)
          .setStencilLoadOp(vk::AttachmentLoadOp::eDontCare)
          .setStencilStoreOp(vk::AttachmentStoreOp::eDontCare)
          /*.setInitialLayout(srcAccessPattern.layout)
          .setFinalLayout(dstAccessPattern.layout)*/
          .setInitialLayout(vk::ImageLayout::eDepthStencilAttachmentOptimal)
          .setFinalLayout(vk::ImageLayout::eDepthStencilAttachmentOptimal);
        attachment_descs.push_back(attachment_desc);

        subpass
          .setPDepthStencilAttachment(&depth_ref);

        /*subpassDependency.srcStageMask |= srcAccessPattern.stage;
        subpassDependency.srcAccessMask |= srcAccessPattern.accessMask;
        subpassDependency.dstStageMask |= dstAccessPattern.stage;
        subpassDependency.dstAccessMask |= dstAccessPattern.accessMask;*/
      }

      auto render_pass_info = vk::RenderPassCreateInfo()
        .setAttachmentCount(uint32_t(attachment_descs.size()))
        .setPAttachments(attachment_descs.data())
        .setSubpassCount(1)
        .setPSubpasses(&subpass)
        .setDependencyCount(0)
        .setPDependencies(nullptr);
        //.setDependencyCount(1)
        //.setPDependencies(&subpassDependency);

      this->render_pass = logical_device.createRenderPassUnique(render_pass_info);
    }
  private:
    vk::UniqueRenderPass render_pass;
    std::vector<AttachmentDesc> color_attachment_descs;
    AttachmentDesc depth_attachment_desc;
  };
}