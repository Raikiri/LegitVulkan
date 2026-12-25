#pragma once
#include <map>
#include "RenderPass.h"
namespace legit
{
  class RenderPassCache
  {
  public:
    RenderPassCache(vk::Device _logicalDevice) : logical_device(_logicalDevice)
    {
    }
    struct RenderPassKey
    {
      RenderPassKey()
      {
      }
      std::vector<legit::RenderPass::AttachmentDesc> color_attachment_descs;
      legit::RenderPass::AttachmentDesc depth_attachment_desc;

      bool operator < (const RenderPassKey &other) const
      {
        return std::tie(color_attachment_descs, depth_attachment_desc) < std::tie(other.color_attachment_descs, other.depth_attachment_desc);
      }
    };

    legit::RenderPass *GetRenderPass(const RenderPassKey &key)
    {
      auto &render_pass = render_pass_cache[key];
      if (!render_pass)
      {
        render_pass = std::unique_ptr<legit::RenderPass>(new legit::RenderPass(logical_device, key.color_attachment_descs, key.depth_attachment_desc));
      }
      return render_pass.get();
    }
  private:
    std::map<RenderPassKey, std::unique_ptr<legit::RenderPass>> render_pass_cache;
    vk::Device logical_device;
  };

  class FramebufferCache
  {
  public:
    struct PassInfo
    {
      const legit::Framebuffer *framebuffer;
      const legit::RenderPass *render_pass;
      
      vk::Viewport viewport;
      vk::Rect2D scissor_rect;
    };

    struct Attachment
    {
      const legit::ImageView *image_view;
      vk::ClearValue clear_value;
    };

    PassInfo BeginPass(vk::CommandBuffer command_buffer, const std::vector<Attachment> color_attachments, Attachment *depth_attachment, legit::RenderPass *render_pass, vk::Extent2D render_area_extent, vk::SubpassContents contents = vk::SubpassContents::eInline)
    {
      PassInfo pass_info = GetPassInfo(color_attachments,  depth_attachment, render_pass, render_area_extent);


      FramebufferKey framebuffer_key;

      std::vector<vk::ClearValue> clear_values;

      size_t attachments_used = 0;
      for (auto attachment : color_attachments)
      {
        clear_values.push_back(attachment.clear_value);
      }
      if (depth_attachment)
      {
        clear_values.push_back(depth_attachment->clear_value);
      }


      vk::Rect2D rect = vk::Rect2D(vk::Offset2D(), render_area_extent);
      auto pass_begin_info = vk::RenderPassBeginInfo()
        .setRenderPass(render_pass->GetHandle())
        .setFramebuffer(pass_info.framebuffer->GetHandle())
        .setRenderArea(rect)
        .setClearValueCount(uint32_t(clear_values.size()))
        .setPClearValues(clear_values.data());

      command_buffer.beginRenderPass(pass_begin_info, contents);
      if(contents != vk::SubpassContents::eSecondaryCommandBuffers)
      {
        command_buffer.setViewport(0, { pass_info.viewport });
        command_buffer.setScissor(0, { pass_info.scissor_rect });
      }

      return pass_info;
    }

    void EndPass(vk::CommandBuffer command_buffer)
    {
      command_buffer.endRenderPass();
    }
    
    PassInfo GetPassInfo(const std::vector<Attachment> color_attachments, Attachment *depth_attachment, legit::RenderPass *render_pass, vk::Extent2D render_area_extent)
    {
      PassInfo pass_info;
      FramebufferKey framebuffer_key;
      size_t attachments_used = 0;
      for (auto attachment : color_attachments)
      {
        framebuffer_key.color_attachment_views[attachments_used++] = attachment.image_view;
      }
      if (depth_attachment)
      {
        framebuffer_key.depth_attachment_view = depth_attachment->image_view;
      }

      pass_info.render_pass = render_pass;

      framebuffer_key.extent = render_area_extent;
      framebuffer_key.render_pass = render_pass->GetHandle();
      legit::Framebuffer *framebuffer = GetFramebuffer(framebuffer_key);
      pass_info.framebuffer = framebuffer;
        
      pass_info.viewport = vk::Viewport()
        .setWidth(float(render_area_extent.width))
        .setHeight(float(render_area_extent.height))
        .setMinDepth(0.0f)
        .setMaxDepth(1.0f);
        
      pass_info.scissor_rect = vk::Rect2D(vk::Offset2D(), render_area_extent);


      return pass_info;
    }


    FramebufferCache(vk::Device _logicalDevice) : logical_device(_logicalDevice)
    {
    }
  private:


    struct FramebufferKey
    {
      FramebufferKey()
      {
        std::fill(color_attachment_views.begin(), color_attachment_views.end(), nullptr);
        depth_attachment_view = nullptr;
        render_pass = nullptr;
      }
      std::array<const legit::ImageView *, 8> color_attachment_views;
      const legit::ImageView *depth_attachment_view;
      vk::Extent2D extent;
      vk::RenderPass render_pass;
      bool operator < (const FramebufferKey  &other) const
      {
        return std::tie(color_attachment_views, depth_attachment_view, extent.width, extent.height) < std::tie(other.color_attachment_views, other.depth_attachment_view, other.extent.width, other.extent.height);
      }
    };


    legit::Framebuffer *GetFramebuffer(FramebufferKey key)
    {
      auto &framebuffer = framebuffer_cache[key];

      if (!framebuffer)
      {
        std::vector<const legit::ImageView *> image_views;
        for (auto image_view : key.color_attachment_views)
        {
          if (image_view)
            image_views.push_back(image_view);
        }
        if (key.depth_attachment_view)
          image_views.push_back(key.depth_attachment_view);

        framebuffer = std::unique_ptr<legit::Framebuffer>(new legit::Framebuffer(logical_device, image_views, key.extent, key.render_pass));
      }
      return framebuffer.get();
    }

    std::map<FramebufferKey, std::unique_ptr<legit::Framebuffer>> framebuffer_cache;

    vk::Device logical_device;
  };
}