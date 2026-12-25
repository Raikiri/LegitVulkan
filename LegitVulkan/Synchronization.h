namespace legit
{
  //srcAccessPattern.stage = vk::PipelineStageFlagBits::eTransfer; //memory from this stage
  //srcAccessPattern.accessMask = vk::AccessFlagBits::eTransferWrite; //of this type
  //has to become available 
  //dstAccessPattern.stage = vk::PipelineStageFlagBits::eVertexInput; //in order to be made visible for this stage
  //dstAccessPattern.accessMask = vk::AccessFlags::eVertexAttributeRead; //for this memory type

  //before trying to read any dstAccessMask from dstStage(or later), make sure that writes to any srcAccessMask from srcStage (or earlier) have completed.

  // it doesn�t make sense to mask access bits that correspond to reads (e.g. eShaderRead) in the source access mask.
  // Reading from memory from different stages without a write issued in between is well-defined and requires no barrier

  //we can only consider 1 previous pass that used the same image because that pass could not execute unless memory of this texture was made available before it.
  //since the purpose of the left side of the barrier is to only make memory available, it should only be done if the previous pass writes this memory, otherwise it's already available

  enum struct QueueFamilyTypes
  {
    Graphics,
    Transfer,
    Compute,
    Present,
    Undefined
  };
  struct ImageAccessPattern
  {
    vk::PipelineStageFlags stage;
    vk::AccessFlags access_mask;
    vk::ImageLayout layout;
    QueueFamilyTypes queue_family_type;
  };
  struct ImageSubresourceBarrier
  {
    ImageAccessPattern access_pattern;
    ImageAccessPattern dst_access_pattern;
  };

  enum struct ImageUsageTypes
  {
    GraphicsShaderRead,
    GraphicsShaderReadWrite,
    ComputeShaderRead,
    ComputeShaderReadWrite,
    TransferDst,
    TransferSrc,
    ColorAttachment,
    DepthAttachment,
    Present,
    None,
    Unknown //means it can be anything
  };

  static ImageAccessPattern GetSrcImageAccessPattern(ImageUsageTypes usage_type)
  {
    ImageAccessPattern access_pattern;
    switch (usage_type)
    {
      case ImageUsageTypes::GraphicsShaderRead:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eFragmentShader;
        access_pattern.access_mask = vk::AccessFlags();
        access_pattern.layout = vk::ImageLayout::eShaderReadOnlyOptimal;
        access_pattern.queue_family_type = QueueFamilyTypes::Graphics;
      }break;
      case ImageUsageTypes::GraphicsShaderReadWrite:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eVertexShader | vk::PipelineStageFlagBits::eFragmentShader;
        access_pattern.access_mask = vk::AccessFlagBits::eShaderWrite;
        access_pattern.layout = vk::ImageLayout::eGeneral;
        access_pattern.queue_family_type = QueueFamilyTypes::Graphics;
      }break;
      case ImageUsageTypes::ComputeShaderRead:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eComputeShader;
        access_pattern.access_mask = vk::AccessFlags();
        access_pattern.layout = vk::ImageLayout::eShaderReadOnlyOptimal;
        access_pattern.queue_family_type = QueueFamilyTypes::Compute;
      }break;
      case ImageUsageTypes::ComputeShaderReadWrite:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eComputeShader;
        access_pattern.access_mask = vk::AccessFlagBits::eShaderWrite;
        access_pattern.layout = vk::ImageLayout::eGeneral;
        access_pattern.queue_family_type = QueueFamilyTypes::Compute;
      }break;
      case ImageUsageTypes::TransferDst:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eTransfer;
        access_pattern.access_mask = vk::AccessFlagBits::eTransferWrite;
        access_pattern.layout = vk::ImageLayout::eTransferDstOptimal;
        access_pattern.queue_family_type = QueueFamilyTypes::Transfer;
      }break;
      case ImageUsageTypes::TransferSrc:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eTransfer;
        access_pattern.access_mask = vk::AccessFlags();
        access_pattern.layout = vk::ImageLayout::eTransferSrcOptimal;
        access_pattern.queue_family_type = QueueFamilyTypes::Transfer;
      }break;
      case ImageUsageTypes::ColorAttachment:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eColorAttachmentOutput;
        access_pattern.access_mask = vk::AccessFlagBits::eColorAttachmentWrite;
        access_pattern.layout = vk::ImageLayout::eColorAttachmentOptimal;
        access_pattern.queue_family_type = QueueFamilyTypes::Graphics;
      }break;
      case ImageUsageTypes::DepthAttachment:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eLateFragmentTests;
        access_pattern.access_mask = vk::AccessFlagBits::eDepthStencilAttachmentWrite;
        access_pattern.layout = vk::ImageLayout::eDepthStencilAttachmentOptimal;
        access_pattern.queue_family_type = QueueFamilyTypes::Graphics;
      }break;
      case ImageUsageTypes::Present:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eBottomOfPipe;
        access_pattern.access_mask = vk::AccessFlags();
        access_pattern.layout = vk::ImageLayout::ePresentSrcKHR;
        access_pattern.queue_family_type = QueueFamilyTypes::Present;
      }break;
      case ImageUsageTypes::None:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eTopOfPipe;
        access_pattern.access_mask = vk::AccessFlags();
        access_pattern.layout = vk::ImageLayout::eUndefined;
        access_pattern.queue_family_type = QueueFamilyTypes::Undefined;
      }break;
      case ImageUsageTypes::Unknown:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eBottomOfPipe;
        access_pattern.access_mask = vk::AccessFlags();
        access_pattern.layout = vk::ImageLayout::eUndefined;
        access_pattern.queue_family_type = QueueFamilyTypes::Undefined;
      }break;
    };
    return access_pattern;
  }

  static ImageAccessPattern GetDstImageAccessPattern(ImageUsageTypes usage_type)
  {
    ImageAccessPattern access_pattern;
    switch (usage_type)
    {
      case ImageUsageTypes::GraphicsShaderRead:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eVertexShader;
        access_pattern.access_mask = vk::AccessFlagBits::eShaderRead;
        access_pattern.layout = vk::ImageLayout::eShaderReadOnlyOptimal;
        access_pattern.queue_family_type = QueueFamilyTypes::Graphics;
      }break;
      case ImageUsageTypes::GraphicsShaderReadWrite:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eVertexShader | vk::PipelineStageFlagBits::eFragmentShader;
        access_pattern.access_mask = vk::AccessFlagBits::eShaderRead | vk::AccessFlagBits::eShaderWrite;
        access_pattern.layout = vk::ImageLayout::eGeneral;
        access_pattern.queue_family_type = QueueFamilyTypes::Graphics;
      }break;
      case ImageUsageTypes::ComputeShaderRead:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eComputeShader;
        access_pattern.access_mask = vk::AccessFlagBits::eShaderRead;
        access_pattern.layout = vk::ImageLayout::eShaderReadOnlyOptimal;
        access_pattern.queue_family_type = QueueFamilyTypes::Compute;
      }break;
      case ImageUsageTypes::ComputeShaderReadWrite:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eComputeShader;
        access_pattern.access_mask = vk::AccessFlagBits::eShaderWrite | vk::AccessFlagBits::eShaderRead;
        access_pattern.layout = vk::ImageLayout::eGeneral;
        access_pattern.queue_family_type = QueueFamilyTypes::Compute;
      }break;
      case ImageUsageTypes::TransferDst:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eTransfer;
        access_pattern.access_mask = vk::AccessFlagBits::eTransferWrite;
        access_pattern.layout = vk::ImageLayout::eTransferDstOptimal;
        access_pattern.queue_family_type = QueueFamilyTypes::Transfer;
      }break;
      case ImageUsageTypes::TransferSrc:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eTransfer;
        access_pattern.access_mask = vk::AccessFlagBits::eTransferRead;
        access_pattern.layout = vk::ImageLayout::eTransferSrcOptimal;
        access_pattern.queue_family_type = QueueFamilyTypes::Transfer;
      }break;
      case ImageUsageTypes::ColorAttachment:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eColorAttachmentOutput;
        access_pattern.access_mask = vk::AccessFlagBits::eColorAttachmentRead | vk::AccessFlagBits::eColorAttachmentWrite;
        access_pattern.layout = vk::ImageLayout::eColorAttachmentOptimal;
        access_pattern.queue_family_type = QueueFamilyTypes::Graphics;
      }break;
      case ImageUsageTypes::DepthAttachment:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eLateFragmentTests | vk::PipelineStageFlagBits::eEarlyFragmentTests;
        access_pattern.access_mask = vk::AccessFlagBits::eDepthStencilAttachmentRead | vk::AccessFlagBits::eDepthStencilAttachmentWrite;
        access_pattern.layout = vk::ImageLayout::eDepthStencilAttachmentOptimal;
        access_pattern.queue_family_type = QueueFamilyTypes::Graphics;
      }break;
      case ImageUsageTypes::Present:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eBottomOfPipe;
        access_pattern.access_mask = vk::AccessFlags();
        access_pattern.layout = vk::ImageLayout::ePresentSrcKHR;
        access_pattern.queue_family_type = QueueFamilyTypes::Present;
      }break;
      case ImageUsageTypes::None:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eBottomOfPipe;
        access_pattern.access_mask = vk::AccessFlags();
        access_pattern.layout = vk::ImageLayout::eUndefined;
        access_pattern.queue_family_type = QueueFamilyTypes::Undefined;
      }break;
      case ImageUsageTypes::Unknown:
      {
        assert(0);
        access_pattern.stage = vk::PipelineStageFlagBits::eTopOfPipe;
        access_pattern.access_mask = vk::AccessFlags();
        access_pattern.layout = vk::ImageLayout::eUndefined;
        access_pattern.queue_family_type = QueueFamilyTypes::Undefined;
      }break;
    };
    return access_pattern;
  }

  static bool IsImageBarrierNeeded(ImageUsageTypes src_usage_type, ImageUsageTypes dst_usage_type)
  {
    if (src_usage_type == ImageUsageTypes::GraphicsShaderRead && dst_usage_type == ImageUsageTypes::GraphicsShaderRead)
      return false;
    return true;
  }

  struct BufferAccessPattern
  {
    vk::PipelineStageFlags stage;
    vk::AccessFlags access_mask;
    QueueFamilyTypes queue_family_type;
  };
  struct BufferBarrier
  {
    ImageAccessPattern src_access_pattern;
    ImageAccessPattern dst_access_pattern;
  };

  enum struct BufferUsageTypes
  {
    VertexBuffer,
    GraphicsShaderReadWrite,
    ComputeShaderReadWrite,
    TransferDst,
    TransferSrc,
    DrawIndirect,
    DispatchIndirect,
    None,
    Unknown
  };

  static BufferAccessPattern GetSrcBufferAccessPattern(BufferUsageTypes usage_type)
  {
    BufferAccessPattern access_pattern;
    switch (usage_type)
    {
      case BufferUsageTypes::VertexBuffer:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eVertexInput;
        access_pattern.access_mask = vk::AccessFlags();
        access_pattern.queue_family_type = QueueFamilyTypes::Graphics;
      }break;
      case BufferUsageTypes::GraphicsShaderReadWrite:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eVertexShader | vk::PipelineStageFlagBits::eFragmentShader;
        access_pattern.access_mask = vk::AccessFlagBits::eShaderWrite;
        access_pattern.queue_family_type = QueueFamilyTypes::Graphics;
      }break;
      case BufferUsageTypes::ComputeShaderReadWrite:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eComputeShader;
        access_pattern.access_mask = vk::AccessFlagBits::eShaderWrite;
        access_pattern.queue_family_type = QueueFamilyTypes::Compute;
      }break;
      case BufferUsageTypes::TransferDst:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eTransfer;
        access_pattern.access_mask = vk::AccessFlagBits::eTransferWrite;
        access_pattern.queue_family_type = QueueFamilyTypes::Transfer;
      }break;
      case BufferUsageTypes::TransferSrc:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eTransfer;
        access_pattern.access_mask = vk::AccessFlags();
        access_pattern.queue_family_type = QueueFamilyTypes::Transfer;
      }break;
      case BufferUsageTypes::DrawIndirect:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eDrawIndirect;
        access_pattern.access_mask = vk::AccessFlagBits::eIndirectCommandRead;
        access_pattern.queue_family_type = QueueFamilyTypes::Graphics;
      }break;
      case BufferUsageTypes::DispatchIndirect:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eDrawIndirect;
        access_pattern.access_mask = vk::AccessFlagBits::eIndirectCommandRead;
        access_pattern.queue_family_type = QueueFamilyTypes::Compute;
      }break;
      case BufferUsageTypes::None:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eTopOfPipe;
        access_pattern.access_mask = vk::AccessFlags();
        access_pattern.queue_family_type = QueueFamilyTypes::Undefined;
      }break;
      case BufferUsageTypes::Unknown:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eBottomOfPipe;
        access_pattern.access_mask = vk::AccessFlags();
        access_pattern.queue_family_type = QueueFamilyTypes::Undefined;
      }break;
    };
    return access_pattern;
  }

  static BufferAccessPattern GetDstBufferAccessPattern(BufferUsageTypes usage_type)
  {
    BufferAccessPattern access_pattern;
    switch (usage_type)
    {
      case BufferUsageTypes::VertexBuffer:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eVertexInput;
        access_pattern.access_mask = vk::AccessFlagBits::eVertexAttributeRead;
        access_pattern.queue_family_type = QueueFamilyTypes::Graphics;
      }break;
      case BufferUsageTypes::GraphicsShaderReadWrite:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eVertexShader | vk::PipelineStageFlagBits::eFragmentShader;
        access_pattern.access_mask = vk::AccessFlagBits::eShaderWrite | vk::AccessFlagBits::eShaderRead;
        access_pattern.queue_family_type = QueueFamilyTypes::Graphics;
      }break;
      case BufferUsageTypes::ComputeShaderReadWrite:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eComputeShader;
        access_pattern.access_mask = vk::AccessFlagBits::eShaderWrite | vk::AccessFlagBits::eShaderRead;
        access_pattern.queue_family_type = QueueFamilyTypes::Compute;
      }break;
      case BufferUsageTypes::TransferDst:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eTransfer;
        access_pattern.access_mask = vk::AccessFlagBits::eTransferWrite;
        access_pattern.queue_family_type = QueueFamilyTypes::Transfer;
      }break;
      case BufferUsageTypes::TransferSrc:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eTransfer;
        access_pattern.access_mask = vk::AccessFlagBits::eTransferRead;
        access_pattern.queue_family_type = QueueFamilyTypes::Transfer;
      }break;
      case BufferUsageTypes::DrawIndirect:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eDrawIndirect;
        access_pattern.access_mask = vk::AccessFlagBits::eIndirectCommandRead;
        access_pattern.queue_family_type = QueueFamilyTypes::Graphics;
      }break;
      case BufferUsageTypes::DispatchIndirect:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eDrawIndirect;
        access_pattern.access_mask = vk::AccessFlagBits::eIndirectCommandRead;
        access_pattern.queue_family_type = QueueFamilyTypes::Compute;
      }break;
      case BufferUsageTypes::None:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eBottomOfPipe;
        access_pattern.access_mask = vk::AccessFlags();
        access_pattern.queue_family_type = QueueFamilyTypes::Undefined;
      }break;
      case BufferUsageTypes::Unknown:
      {
        access_pattern.stage = vk::PipelineStageFlagBits::eBottomOfPipe;
        access_pattern.access_mask = vk::AccessFlags();
        access_pattern.queue_family_type = QueueFamilyTypes::Undefined;
      }break;
    };
    return access_pattern;
  }

  static bool IsBufferBarrierNeeded(BufferUsageTypes src_usage_type, BufferUsageTypes dst_usage_type)
  {
    //could be smarter
    return true;
  }
}