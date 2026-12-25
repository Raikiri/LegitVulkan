namespace legit
{
  class Core;
  struct DepthSettings
  {
    static DepthSettings DepthTest()
    {
      DepthSettings settings;
      settings.depth_func = vk::CompareOp::eLess;
      settings.write_enable = true;
      return settings;
    }
    static DepthSettings DepthTestReadonly()
    {
      DepthSettings settings;
      settings.depth_func = vk::CompareOp::eLess;
      settings.write_enable = false;
      return settings;
    }
    static DepthSettings Disabled()
    {
      DepthSettings settings;
      settings.depth_func = vk::CompareOp::eAlways;
      settings.write_enable = false;
      return settings;
    }
    static DepthSettings Always()
    {
      DepthSettings settings;
      settings.depth_func = vk::CompareOp::eAlways;
      settings.write_enable = true;
      return settings;
    }
    vk::CompareOp depth_func;
    bool write_enable;
    bool operator < (const DepthSettings &other) const
    {
      return std::tie(depth_func, write_enable) < std::tie(other.depth_func, other.write_enable);
    }
  };

  struct BlendSettings
  {
    static BlendSettings Opaque()
    {
      BlendSettings blend_settings;
      blend_settings.blend_state = vk::PipelineColorBlendAttachmentState()
        .setColorWriteMask(vk::ColorComponentFlagBits::eA | vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB)
        .setBlendEnable(false);
      return blend_settings;
    }
    static BlendSettings Add()
    {
      BlendSettings blend_settings;
      blend_settings.blend_state = vk::PipelineColorBlendAttachmentState()
        .setBlendEnable(true)
        .setAlphaBlendOp(vk::BlendOp::eAdd)
        .setColorBlendOp(vk::BlendOp::eAdd)
        .setColorWriteMask(vk::ColorComponentFlagBits::eA | vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB)
        .setSrcColorBlendFactor(vk::BlendFactor::eOne)
        .setDstColorBlendFactor(vk::BlendFactor::eOne)
        .setSrcAlphaBlendFactor(vk::BlendFactor::eOne)
        .setDstAlphaBlendFactor(vk::BlendFactor::eOne);
      return blend_settings;
    }
    static BlendSettings Mixed()
    {
      BlendSettings blend_settings;
      blend_settings.blend_state = vk::PipelineColorBlendAttachmentState()
        .setBlendEnable(true)
        .setAlphaBlendOp(vk::BlendOp::eAdd)
        .setColorBlendOp(vk::BlendOp::eAdd)
        .setColorWriteMask(vk::ColorComponentFlagBits::eA | vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB)
        .setSrcColorBlendFactor(vk::BlendFactor::eOne)
        .setDstColorBlendFactor(vk::BlendFactor::eOneMinusSrcAlpha)
        .setSrcAlphaBlendFactor(vk::BlendFactor::eOne)
        .setDstAlphaBlendFactor(vk::BlendFactor::eOneMinusSrcAlpha);
      return blend_settings;
    }
    static BlendSettings AlphaBlend()
    {
      BlendSettings blend_settings;
      blend_settings.blend_state = vk::PipelineColorBlendAttachmentState()
        .setBlendEnable(true)
        .setAlphaBlendOp(vk::BlendOp::eAdd)
        .setColorBlendOp(vk::BlendOp::eAdd)
        .setColorWriteMask(vk::ColorComponentFlagBits::eA | vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB)
        .setSrcColorBlendFactor(vk::BlendFactor::eSrcAlpha)
        .setDstColorBlendFactor(vk::BlendFactor::eOneMinusSrcAlpha)
        .setSrcAlphaBlendFactor(vk::BlendFactor::eOne)
        .setDstAlphaBlendFactor(vk::BlendFactor::eOneMinusSrcAlpha);
      return blend_settings;
    }
    bool operator < (const BlendSettings &other) const
    {
      return 
        std::tie(      blend_state.blendEnable,       blend_state.alphaBlendOp,       blend_state.colorBlendOp,       blend_state.srcColorBlendFactor,       blend_state.dstColorBlendFactor) <
        std::tie(other.blend_state.blendEnable, other.blend_state.alphaBlendOp, other.blend_state.colorBlendOp, other.blend_state.srcColorBlendFactor, other.blend_state.dstColorBlendFactor);
    }
    vk::PipelineColorBlendAttachmentState blend_state;
  };

  class GraphicsPipeline
  {
  public:
    enum struct BlendModes
    {
      Opaque
    };
    enum struct DepthStencilModes
    {
      DepthNone,
      DepthLess
    };

    vk::Pipeline GetHandle()
    {
      return pipeline.get();
    }
    vk::PipelineLayout GetLayout()
    {
      return pipeline_layout;
    }
    GraphicsPipeline(
      vk::Device logical_device,
      vk::ShaderModule vertex_shader, vk::ShaderModule fragment_shader,
      const legit::VertexDeclaration &vertex_decl,
      vk::PipelineLayout pipeline_layout,
      DepthSettings depth_settings,
      vk::CullModeFlags cull_mode,
      const std::vector<BlendSettings> &attachment_blend_settings,
      vk::PrimitiveTopology primitive_topology,
      vk::RenderPass render_pass)
    {
      this->pipeline_layout = pipeline_layout;
      auto vertex_stage_create_info = vk::PipelineShaderStageCreateInfo()
        .setStage(vk::ShaderStageFlagBits::eVertex)
        .setModule(vertex_shader)
        .setPName("main");

      auto fragment_stage_create_info = vk::PipelineShaderStageCreateInfo()
        .setStage(vk::ShaderStageFlagBits::eFragment)
        .setModule(fragment_shader)
        .setPName("main");

      vk::PipelineShaderStageCreateInfo shader_stage_infos[] = { vertex_stage_create_info, fragment_stage_create_info };

      auto vertex_input_info = vk::PipelineVertexInputStateCreateInfo()
        .setVertexBindingDescriptionCount(uint32_t(vertex_decl.GetBindingDescriptors().size()))
        .setPVertexBindingDescriptions(vertex_decl.GetBindingDescriptors().data())
        .setVertexAttributeDescriptionCount(uint32_t(vertex_decl.GetVertexAttributes().size()))
        .setPVertexAttributeDescriptions(vertex_decl.GetVertexAttributes().data());

      auto input_assembly_info = vk::PipelineInputAssemblyStateCreateInfo()
        .setTopology(primitive_topology)
        .setPrimitiveRestartEnable(false);

      auto rasterization_state_info = vk::PipelineRasterizationStateCreateInfo()
        .setDepthClampEnable(false)
        .setPolygonMode(vk::PolygonMode::eFill)
        .setLineWidth(1.0f)
        .setCullMode(cull_mode)
        .setFrontFace(vk::FrontFace::eCounterClockwise)
        .setDepthBiasEnable(false);

      auto multisample_state_info = vk::PipelineMultisampleStateCreateInfo()
        .setSampleShadingEnable(false)
        .setRasterizationSamples(vk::SampleCountFlagBits::e1);

      std::vector<vk::PipelineColorBlendAttachmentState> color_blend_attachment_states;
      for (const auto &blend_settings : attachment_blend_settings)
      {
        color_blend_attachment_states.push_back(blend_settings.blend_state);
      }

      auto color_blend_state_info = vk::PipelineColorBlendStateCreateInfo()
        .setLogicOpEnable(false)
        .setAttachmentCount(uint32_t(color_blend_attachment_states.size()))
        .setPAttachments(color_blend_attachment_states.data());

      auto depth_stencil_state = vk::PipelineDepthStencilStateCreateInfo()
        .setStencilTestEnable(false)
        //if depth test is disabled, it also disables depth writes. hence if writes are enabled, also must enable depth test
        .setDepthTestEnable((depth_settings.depth_func == vk::CompareOp::eAlways && !depth_settings.write_enable) ? false : true)
        .setDepthCompareOp(depth_settings.depth_func)
        .setDepthWriteEnable(depth_settings.write_enable)
        .setDepthBoundsTestEnable(false);

      vk::DynamicState dynamic_states[] = { vk::DynamicState::eViewport, vk::DynamicState::eScissor };
      auto dynamic_state_info = vk::PipelineDynamicStateCreateInfo()
        .setDynamicStateCount(2)
        .setPDynamicStates(dynamic_states);

      auto viewport_state = vk::PipelineViewportStateCreateInfo()
        .setScissorCount(1)
        .setViewportCount(1);
      auto pipeline_create_info = vk::GraphicsPipelineCreateInfo()
        .setStageCount(2)
        .setPStages(shader_stage_infos)
        .setPVertexInputState(&vertex_input_info)
        .setPInputAssemblyState(&input_assembly_info)
        .setPRasterizationState(&rasterization_state_info)
        .setPViewportState(&viewport_state)
        .setPMultisampleState(&multisample_state_info)
        .setPDepthStencilState(&depth_stencil_state)
        .setPColorBlendState(&color_blend_state_info)
        .setPDynamicState(&dynamic_state_info)
        .setLayout(pipeline_layout)
        .setRenderPass(render_pass)
        .setSubpass(0)
        .setBasePipelineHandle(nullptr) //use later
        .setBasePipelineIndex(-1);

      pipeline = logical_device.createGraphicsPipelineUnique(nullptr, pipeline_create_info).value;
    }
  private:
    vk::PipelineLayout pipeline_layout;
    vk::UniquePipeline pipeline;
    friend class Core;
  };

  class ComputePipeline
  {
  public:
    vk::Pipeline GetHandle()
    {
      return pipeline.get();
    }
    vk::PipelineLayout GetLayout()
    {
      return pipeline_layout;
    }
    ComputePipeline(
      vk::Device logical_device,
      vk::ShaderModule compute_shader,
      vk::PipelineLayout pipeline_layout)
    {
      this->pipeline_layout = pipeline_layout;
      auto compute_stage_create_info = vk::PipelineShaderStageCreateInfo()
        .setStage(vk::ShaderStageFlagBits::eCompute)
        .setModule(compute_shader)
        .setPName("main");

      auto viewport_state = vk::PipelineViewportStateCreateInfo()
        .setScissorCount(1)
        .setViewportCount(1);
      auto pipeline_create_info = vk::ComputePipelineCreateInfo()
        .setFlags(vk::PipelineCreateFlags())
        .setStage(compute_stage_create_info)
        .setLayout(pipeline_layout)
        .setBasePipelineHandle(nullptr) //use later
        .setBasePipelineIndex(-1);

      pipeline = logical_device.createComputePipelineUnique(nullptr, pipeline_create_info).value;
    }
  private:
    vk::PipelineLayout pipeline_layout;
    vk::UniquePipeline pipeline;
    friend class Core;
  };
}