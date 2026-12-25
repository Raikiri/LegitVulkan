#include <map>
namespace legit
{
  class PipelineCache
  {
  public:
    PipelineCache(vk::Device _logicalDevice, DescriptorSetCache *_descriptorSetCache) :
      logical_device(_logicalDevice),
      descriptor_set_cache(_descriptorSetCache)
    {
    }
    struct PipelineInfo
    {
      vk::PipelineLayout pipeline_layout;
      legit::ShaderProgram *shader_program = nullptr;
      legit::Shader *compute_shader = nullptr;
      std::vector<vk::DescriptorSetLayout> descriptor_set_layouts;
    };

    PipelineInfo BindGraphicsPipeline(
      vk::CommandBuffer command_buffer,
      vk::RenderPass render_pass,
      legit::DepthSettings depth_settings,
      const std::vector<legit::BlendSettings> &attachment_blend_settings,
      legit::VertexDeclaration vertex_declaration,
      vk::PrimitiveTopology topology,
      legit::ShaderProgram *shader_program)
    {
      return BindGraphicsPipeline(command_buffer, render_pass, depth_settings, vk::CullModeFlagBits::eNone, attachment_blend_settings, vertex_declaration, topology, shader_program);
    }
    
    PipelineInfo BindGraphicsPipeline(
      vk::CommandBuffer command_buffer,
      vk::RenderPass render_pass,
      legit::DepthSettings depth_settings,
      vk::CullModeFlags cull_mode,
      const std::vector<legit::BlendSettings> &attachment_blend_settings,
      legit::VertexDeclaration vertex_declaration,
      vk::PrimitiveTopology topology,
      legit::ShaderProgram *shader_program)
    {
      GraphicsPipelineKey pipeline_key;
      pipeline_key.vertex_shader_module = shader_program->vertex_shader->GetModule()->GetHandle();
      pipeline_key.vertex_shader_hash = shader_program->vertex_shader->GetModule()->GetHash();
      pipeline_key.fragment_shader_module = shader_program->fragment_shader->GetModule()->GetHandle();
      pipeline_key.fragment_shader_hash = shader_program->fragment_shader->GetModule()->GetHash();
      pipeline_key.vertex_decl = vertex_declaration;
      pipeline_key.depth_settings = depth_settings;
      pipeline_key.cull_mode = cull_mode;
      pipeline_key.attachment_blend_settings = attachment_blend_settings;
      pipeline_key.topology = topology;

      PipelineInfo pipeline_info;

      legit::Shader *target_shader = shader_program->vertex_shader;

      PipelineLayoutKey pipeline_layout_key;
      for (auto &set_layout_key : shader_program->combined_descriptor_set_layout_keys)
      {
        pipeline_layout_key.set_layouts.push_back(descriptor_set_cache->GetDescriptorSetLayout(set_layout_key));
      }

      pipeline_key.pipeline_layout = GetPipelineLayout(pipeline_layout_key);

      pipeline_key.render_pass = render_pass;

      legit::GraphicsPipeline *pipeline = GetGraphicsPipeline(pipeline_key);

      command_buffer.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline->GetHandle());

      pipeline_info.pipeline_layout = pipeline->GetLayout();
      pipeline_info.shader_program = shader_program;
      return pipeline_info;
    }


    PipelineInfo BindComputePipeline(
      vk::CommandBuffer command_buffer,
      legit::Shader *compute_shader)
    {
      ComputePipelineKey pipeline_key;
      pipeline_key.compute_shader = compute_shader->GetModule()->GetHandle();

      PipelineInfo pipeline_info;
      legit::Shader *target_shader = compute_shader;

      PipelineLayoutKey pipeline_layout_key;
      pipeline_layout_key.set_layouts.resize(compute_shader->GetSetsCount());
      for (size_t set_index = 0; set_index < pipeline_layout_key.set_layouts.size(); set_index++)
      {
        vk::DescriptorSetLayout set_layout_handle = nullptr;
        auto compute_set_info = compute_shader->GetSetInfo(set_index);
        if (!compute_set_info->IsEmpty())
          set_layout_handle = descriptor_set_cache->GetDescriptorSetLayout(*compute_set_info);

        pipeline_layout_key.set_layouts[set_index] = set_layout_handle;
      }
      pipeline_key.pipeline_layout = GetPipelineLayout(pipeline_layout_key);

      legit::ComputePipeline *pipeline = GetComputePipeline(pipeline_key);

      command_buffer.bindPipeline(vk::PipelineBindPoint::eCompute, pipeline->GetHandle());
      pipeline_info.compute_shader = compute_shader;
      pipeline_info.pipeline_layout = pipeline->GetLayout();
      return pipeline_info;
    }
    void Clear()
    {
      this->compute_pipeline_cache.clear();
      this->graphics_pipeline_cache.clear();
      this->pipeline_layout_cache.clear();
    }
  private:
    struct PipelineLayoutKey
    {
      std::vector<vk::DescriptorSetLayout> set_layouts;
      bool operator < (const PipelineLayoutKey &other) const
      {
        return
          std::tie(set_layouts) < std::tie(other.set_layouts);
      }
    };

    vk::UniquePipelineLayout CreatePipelineLayout(const std::vector<vk::DescriptorSetLayout> &set_layouts/*, push constant ranges*/)
    {
      auto pipeline_layout_info = vk::PipelineLayoutCreateInfo()
        .setPushConstantRangeCount(0)
        .setPPushConstantRanges(nullptr)
        .setSetLayoutCount(uint32_t(set_layouts.size()))
        .setPSetLayouts(set_layouts.data());

      return logical_device.createPipelineLayoutUnique(pipeline_layout_info);
    }

    vk::PipelineLayout GetPipelineLayout(const PipelineLayoutKey &key)
    {
      auto &pipeline_layout = pipeline_layout_cache[key];
      if (!pipeline_layout)
        pipeline_layout = CreatePipelineLayout(key.set_layouts);
      return pipeline_layout.get();
    }

    struct GraphicsPipelineKey
    {
      GraphicsPipelineKey()
      {
        vertex_shader_module = nullptr;
        fragment_shader_module = nullptr;
        render_pass = nullptr;
      }
      vk::ShaderModule vertex_shader_module;
      uint32_t vertex_shader_hash;
      vk::ShaderModule fragment_shader_module;
      uint32_t fragment_shader_hash;
      legit::VertexDeclaration vertex_decl;
      vk::PipelineLayout pipeline_layout;
      vk::Extent2D extent;
      vk::RenderPass render_pass;
      legit::DepthSettings depth_settings;
      vk::CullModeFlags cull_mode;
      std::vector<legit::BlendSettings> attachment_blend_settings;
      vk::PrimitiveTopology topology;
      bool operator < (const GraphicsPipelineKey &other) const
      {
        return
          std::tie(vertex_shader_module, vertex_shader_hash, fragment_shader_module, fragment_shader_hash, vertex_decl, pipeline_layout, render_pass, depth_settings, cull_mode, attachment_blend_settings, topology) <
          std::tie(other.vertex_shader_module, other.vertex_shader_hash, other.fragment_shader_module, other.fragment_shader_hash, other.vertex_decl, other.pipeline_layout, other.render_pass, other.depth_settings, other.cull_mode, other.attachment_blend_settings, topology);
      }
    };

    legit::GraphicsPipeline *GetGraphicsPipeline(const GraphicsPipelineKey &key)
    {
      auto &pipeline = graphics_pipeline_cache[key];
      if (!pipeline)
        pipeline = std::unique_ptr<legit::GraphicsPipeline>(new legit::GraphicsPipeline(
          logical_device,
          key.vertex_shader_module,
          key.fragment_shader_module,
          key.vertex_decl,
          key.pipeline_layout,
          key.depth_settings,
          key.cull_mode,
          key.attachment_blend_settings,
          key.topology,
          key.render_pass));
      return pipeline.get();
    }
    

    struct ComputePipelineKey
    {
      ComputePipelineKey()
      {
        compute_shader = nullptr;
      }
      vk::ShaderModule compute_shader;
      vk::PipelineLayout pipeline_layout;
      bool operator < (const ComputePipelineKey &other) const
      {
        return
          std::tie(compute_shader, pipeline_layout) <
          std::tie(other.compute_shader, other.pipeline_layout);
      }
    };

    legit::ComputePipeline *GetComputePipeline(const ComputePipelineKey &key)
    {
      auto &pipeline = compute_pipeline_cache[key];
      if (!pipeline)
        pipeline = std::unique_ptr<legit::ComputePipeline>(new legit::ComputePipeline(logical_device, key.compute_shader, key.pipeline_layout));
      return pipeline.get();
    }

    std::map<GraphicsPipelineKey, std::unique_ptr<legit::GraphicsPipeline>> graphics_pipeline_cache;
    std::map<ComputePipelineKey, std::unique_ptr<legit::ComputePipeline>> compute_pipeline_cache;
    std::map<PipelineLayoutKey, vk::UniquePipelineLayout> pipeline_layout_cache;
    legit::DescriptorSetCache *descriptor_set_cache;

    vk::Device logical_device;
  };
}