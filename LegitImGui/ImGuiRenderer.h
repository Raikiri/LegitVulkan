class ImGuiRenderer
{
public:
  ImGuiRenderer(legit::Core *_core, GLFWwindow *window)
  {
    this->core = _core;

    imgui_context = ImGui::CreateContext();
    ImGuiIO& im_gui_io = ImGui::GetIO();
    im_gui_io.BackendFlags |= ImGuiBackendFlags_HasMouseCursors;
    im_gui_io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;       // Enable Keyboard Controls
    //io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
    im_gui_io.ConfigFlags |= ImGuiConfigFlags_IsSRGB;
    im_gui_io.ConfigWindowsResizeFromEdges = true;
    //imGuiIO.ConfigFlags |= ImGuiConfigFlags_;
    //imGuiIO.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    // TODO: Set optional io.ConfigFlags values, e.g. 'io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard' to enable keyboard controls.
    // TODO: Fill optional fields of the io structure later.
    // TODO: Load TTF/OTF fonts if you don't want to use the default font.
    glfwSetScrollCallback(window, [](GLFWwindow* window, double x_offset, double y_offset)
    {
      ImGui::GetIO().MouseWheel = float(y_offset);
      ImGui::GetIO().MouseWheelH = float(x_offset);
    });
    SetupStyle();
    ImFontConfig config;
    config.OversampleH = 4;
    config.OversampleV = 4;
    //imGuiIO.Fonts->AddFontFromFileTTF("../data/Fonts/DroidSansMono.ttf", 18.0f, &config);
    im_gui_io.Fonts->AddFontFromFileTTF("../data/Fonts/Ruda-Bold.ttf", 15.0f, &config);

    LoadImguiFont();

    image_space_sampler.reset(new legit::Sampler(core->GetLogicalDevice(), vk::SamplerAddressMode::eClampToEdge, vk::Filter::eLinear, vk::SamplerMipmapMode::eNearest));
    ReloadShaders();

    glfwSetWindowUserPointer(window, &(this->input_state));
    InitCallbacks(window);
  }
  ~ImGuiRenderer()
  {
    ImGui::DestroyContext(imgui_context);
  }

  void SetupStyle()
  {
    ImGui::GetStyle().FrameRounding = 4.0f;
    ImGui::GetStyle().GrabRounding = 4.0f;
    
    ImVec4* colors = ImGui::GetStyle().Colors;
    colors[ImGuiCol_Text] = ImVec4(0.95f, 0.96f, 0.98f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.36f, 0.42f, 0.47f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.11f, 0.15f, 0.17f, 0.37f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.15f, 0.18f, 0.22f, 0.16f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.20f, 0.25f, 0.29f, 0.57f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.12f, 0.20f, 0.28f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.09f, 0.12f, 0.14f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.21f, 0.27f, 0.31f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.28f, 0.56f, 1.00f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.28f, 0.56f, 1.00f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.55f, 0.73f, 1.00f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.20f, 0.25f, 0.29f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.28f, 0.56f, 1.00f, 1.00f);
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.02f, 0.02f, 0.02f, 0.39f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.18f, 0.22f, 0.25f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.09f, 0.21f, 0.31f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.07f, 0.10f, 0.15f, 0.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.19f, 0.41f, 0.78f, 1.00f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.20f, 0.25f, 0.29f, 0.80f);
    colors[ImGuiCol_Header] = ImVec4(0.20f, 0.25f, 0.29f, 0.55f);
    colors[ImGuiCol_Border] = ImVec4(0.08f, 0.10f, 0.12f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.09f, 0.12f, 0.14f, 0.65f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.08f, 0.10f, 0.12f, 1.00f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.15f, 0.18f, 0.22f, 1.00f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.20f, 0.25f, 0.29f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.20f, 0.25f, 0.29f, 0.55f);
    colors[ImGuiCol_Separator] = ImVec4(0.20f, 0.25f, 0.29f, 1.00f);



    colors[ImGuiCol_WindowBg] = ImVec4(0.11f, 0.15f, 0.17f, 0.20f);





    auto *style = &ImGui::GetStyle();

    /*colors[ImGuiCol_Text] = ImVec4(1.000f, 1.000f, 1.000f, 1.000f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.500f, 0.500f, 0.500f, 1.000f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.180f, 0.180f, 0.180f, 1.000f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.280f, 0.280f, 0.280f, 0.000f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.313f, 0.313f, 0.313f, 1.000f);
    colors[ImGuiCol_Border] = ImVec4(0.266f, 0.266f, 0.266f, 1.000f);
    colors[ImGuiCol_BorderShadow] = ImVec4(0.000f, 0.000f, 0.000f, 0.000f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.160f, 0.160f, 0.160f, 1.000f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.200f, 0.200f, 0.200f, 1.000f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.280f, 0.280f, 0.280f, 1.000f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.148f, 0.148f, 0.148f, 1.000f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.148f, 0.148f, 0.148f, 1.000f);
    colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.148f, 0.148f, 0.148f, 1.000f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.195f, 0.195f, 0.195f, 1.000f);
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.160f, 0.160f, 0.160f, 1.000f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.277f, 0.277f, 0.277f, 1.000f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.300f, 0.300f, 0.300f, 1.000f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(1.000f, 0.391f, 0.000f, 1.000f);
    colors[ImGuiCol_CheckMark] = ImVec4(1.000f, 1.000f, 1.000f, 1.000f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.391f, 0.391f, 0.391f, 1.000f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(1.000f, 0.391f, 0.000f, 1.000f);
    colors[ImGuiCol_Button] = ImVec4(1.000f, 1.000f, 1.000f, 0.000f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(1.000f, 1.000f, 1.000f, 0.156f);
    colors[ImGuiCol_ButtonActive] = ImVec4(1.000f, 1.000f, 1.000f, 0.391f);
    colors[ImGuiCol_Header] = ImVec4(0.313f, 0.313f, 0.313f, 1.000f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.469f, 0.469f, 0.469f, 1.000f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.469f, 0.469f, 0.469f, 1.000f);
    colors[ImGuiCol_Separator] = colors[ImGuiCol_Border];
    colors[ImGuiCol_SeparatorHovered] = ImVec4(0.391f, 0.391f, 0.391f, 1.000f);
    colors[ImGuiCol_SeparatorActive] = ImVec4(1.000f, 0.391f, 0.000f, 1.000f);
    colors[ImGuiCol_ResizeGrip] = ImVec4(1.000f, 1.000f, 1.000f, 0.250f);
    colors[ImGuiCol_ResizeGripHovered] = ImVec4(1.000f, 1.000f, 1.000f, 0.670f);
    colors[ImGuiCol_ResizeGripActive] = ImVec4(1.000f, 0.391f, 0.000f, 1.000f);
    colors[ImGuiCol_Tab] = ImVec4(0.098f, 0.098f, 0.098f, 1.000f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.352f, 0.352f, 0.352f, 1.000f);
    colors[ImGuiCol_TabActive] = ImVec4(0.195f, 0.195f, 0.195f, 1.000f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(0.098f, 0.098f, 0.098f, 1.000f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.195f, 0.195f, 0.195f, 1.000f);
    //colors[ImGuiCol_DockingPreview] = ImVec4(1.000f, 0.391f, 0.000f, 0.781f);
    //colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.180f, 0.180f, 0.180f, 1.000f);
    colors[ImGuiCol_PlotLines] = ImVec4(0.469f, 0.469f, 0.469f, 1.000f);
    colors[ImGuiCol_PlotLinesHovered] = ImVec4(1.000f, 0.391f, 0.000f, 1.000f);
    colors[ImGuiCol_PlotHistogram] = ImVec4(0.586f, 0.586f, 0.586f, 1.000f);
    colors[ImGuiCol_PlotHistogramHovered] = ImVec4(1.000f, 0.391f, 0.000f, 1.000f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(1.000f, 1.000f, 1.000f, 0.156f);
    colors[ImGuiCol_DragDropTarget] = ImVec4(1.000f, 0.391f, 0.000f, 1.000f);
    colors[ImGuiCol_NavHighlight] = ImVec4(1.000f, 0.391f, 0.000f, 1.000f);
    colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.000f, 0.391f, 0.000f, 1.000f);
    colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.000f, 0.000f, 0.000f, 0.586f);
    colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.000f, 0.000f, 0.000f, 0.586f);*/

    /*style->WindowPadding = ImVec2(15, 15);
    style->WindowRounding = 5.0f;
    style->FramePadding = ImVec2(5, 5);
    style->FrameRounding = 4.0f;
    style->ItemSpacing = ImVec2(12, 8);
    style->ItemInnerSpacing = ImVec2(8, 6);
    style->IndentSpacing = 25.0f;
    style->ScrollbarSize = 15.0f;
    style->ScrollbarRounding = 9.0f;
    style->GrabMinSize = 5.0f;
    style->GrabRounding = 3.0f;

    style->Colors[ImGuiCol_Text] = ImVec4(0.80f, 0.80f, 0.83f, 1.00f);
    style->Colors[ImGuiCol_TextDisabled] = ImVec4(0.24f, 0.23f, 0.29f, 1.00f);
    style->Colors[ImGuiCol_WindowBg] = ImVec4(0.06f, 0.05f, 0.07f, 1.00f);
    style->Colors[ImGuiCol_ChildWindowBg] = ImVec4(0.07f, 0.07f, 0.09f, 1.00f);
    style->Colors[ImGuiCol_PopupBg] = ImVec4(0.07f, 0.07f, 0.09f, 1.00f);
    style->Colors[ImGuiCol_Border] = ImVec4(0.80f, 0.80f, 0.83f, 0.88f);
    style->Colors[ImGuiCol_BorderShadow] = ImVec4(0.92f, 0.91f, 0.88f, 0.00f);
    style->Colors[ImGuiCol_FrameBg] = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
    style->Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.24f, 0.23f, 0.29f, 1.00f);
    style->Colors[ImGuiCol_FrameBgActive] = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
    style->Colors[ImGuiCol_TitleBg] = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
    style->Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(1.00f, 0.98f, 0.95f, 0.75f);
    style->Colors[ImGuiCol_TitleBgActive] = ImVec4(0.07f, 0.07f, 0.09f, 1.00f);
    style->Colors[ImGuiCol_MenuBarBg] = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
    style->Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
    style->Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.80f, 0.80f, 0.83f, 0.31f);
    style->Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
    style->Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.06f, 0.05f, 0.07f, 1.00f);
    //style->Colors[ImGuiCol_ComboBg] = ImVec4(0.19f, 0.18f, 0.21f, 1.00f);
    style->Colors[ImGuiCol_CheckMark] = ImVec4(0.80f, 0.80f, 0.83f, 0.31f);
    style->Colors[ImGuiCol_SliderGrab] = ImVec4(0.80f, 0.80f, 0.83f, 0.31f);
    style->Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.06f, 0.05f, 0.07f, 1.00f);
    style->Colors[ImGuiCol_Button] = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
    style->Colors[ImGuiCol_ButtonHovered] = ImVec4(0.24f, 0.23f, 0.29f, 1.00f);
    style->Colors[ImGuiCol_ButtonActive] = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
    style->Colors[ImGuiCol_Header] = ImVec4(0.10f, 0.09f, 0.12f, 1.00f);
    style->Colors[ImGuiCol_HeaderHovered] = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
    style->Colors[ImGuiCol_HeaderActive] = ImVec4(0.06f, 0.05f, 0.07f, 1.00f);
    //style->Colors[ImGuiCol_Column] = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
    //style->Colors[ImGuiCol_ColumnHovered] = ImVec4(0.24f, 0.23f, 0.29f, 1.00f);
    //style->Colors[ImGuiCol_ColumnActive] = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
    style->Colors[ImGuiCol_ResizeGrip] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    style->Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.56f, 0.56f, 0.58f, 1.00f);
    style->Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.06f, 0.05f, 0.07f, 1.00f);
    //style->Colors[ImGuiCol_CloseButton] = ImVec4(0.40f, 0.39f, 0.38f, 0.16f);
    //style->Colors[ImGuiCol_CloseButtonHovered] = ImVec4(0.40f, 0.39f, 0.38f, 0.39f);
    //style->Colors[ImGuiCol_CloseButtonActive] = ImVec4(0.40f, 0.39f, 0.38f, 1.00f);
    style->Colors[ImGuiCol_PlotLines] = ImVec4(0.40f, 0.39f, 0.38f, 0.63f);
    style->Colors[ImGuiCol_PlotLinesHovered] = ImVec4(0.25f, 1.00f, 0.00f, 1.00f);
    style->Colors[ImGuiCol_PlotHistogram] = ImVec4(0.40f, 0.39f, 0.38f, 0.63f);
    style->Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(0.25f, 1.00f, 0.00f, 1.00f);
    style->Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.25f, 1.00f, 0.00f, 0.43f);
    style->Colors[ImGuiCol_ModalWindowDarkening] = ImVec4(1.00f, 0.98f, 0.95f, 0.73f);*/
  }

  void RecreateSwapchainResources(vk::Extent2D viewport_extent, size_t in_flight_frames_count)
  {
    this->viewport_extent = viewport_extent;
    frame_resources.clear();

    frame_resources.resize(in_flight_frames_count);

    for (size_t frame_index = 0; frame_index < in_flight_frames_count; frame_index++)
    {
      frame_resources[frame_index].reset(new FrameResources(core, 150000, 150000));
    }
  }

  void RenderFrame(const legit::InFlightQueue::FrameInfo &frame_info, GLFWwindow *window, ImDrawData* draw_data)
  {
    auto frame_resources = this->frame_resources[frame_info.frame_index].get();
    assert(frame_resources);

    UploadBuffers(frame_resources->im_gui_vertex_buffer.get(), frame_resources->im_gui_index_buffer.get(), draw_data);
    auto vertex_buffer = frame_resources->im_gui_vertex_buffer->GetHandle();
    auto index_buffer = frame_resources->im_gui_index_buffer->GetHandle();
    core->GetRenderGraph()->AddPass(
      legit::RenderGraph::RenderPassDesc()
        .SetColorAttachments({ frame_info.swapchain_image_view_proxy_id }, vk::AttachmentLoadOp::eLoad)
        .SetRenderAreaExtent(viewport_extent)
        .SetProfilerInfo(legit::Colors::peter_river, "ImGuiPass")
        .SetRecordFunc([this, frame_info, draw_data, vertex_buffer, index_buffer](legit::RenderGraph::RenderPassContext pass_context)
    {
      auto pipeine_info = this->core->GetPipelineCache()->BindGraphicsPipeline(
        pass_context.GetCommandBuffer(), 
        pass_context.GetRenderPass()->GetHandle(), 
        legit::DepthSettings::Disabled(), 
        { legit::BlendSettings::AlphaBlend() }, 
        GetImGuiVertexDeclaration(), 
        vk::PrimitiveTopology::eTriangleList, 
        im_gui_shader.program.get());
      {
        /*glm::vec2 tileSize(0.1f, 0.1f);
        glm::vec2 tilePadding(0.02f, 0.02f);

        glm::vec2 currMin = tilePadding;
        for (auto debugProxyId : debugProxies)
        {
          const legit::DescriptorSetLayoutKey *vertexDataSetInfo = debugRendererShader.program->GetSetInfo(VertexDataSetIndex);
          auto vertexData = memoryPool->BeginSet(vertexDataSetInfo);
          {
            auto quadDataBuffer = memoryPool->GetUniformBufferData<DebugRendererShader::QuadData>("QuadData");
            quadDataBuffer->minmax = glm::vec4(currMin.x, currMin.y, currMin.x + tileSize.x, currMin.y + tileSize.y);
          }
          memoryPool->EndSet();
          auto vertexDataSet = this->core->GetDescriptorSetCache()->GetDescriptorSet(*vertexDataSetInfo, vertexData.uniformBufferBindings, {}, {});

          const legit::DescriptorSetLayoutKey *fragmentDataSetInfo = debugRendererShader.program->GetSetInfo(FragmentDataSetIndex);
          std::vector<legit::ImageSamplerBinding> imageSamplerBindings;
          imageSamplerBindings.push_back(fragmentDataSetInfo->MakeImageSamplerBinding("srcSampler", passContext.GetImageView(debugProxyId), imageSpaceSampler.get()));

          auto fragmentDataSet = this->core->GetDescriptorSetCache()->GetDescriptorSet(*fragmentDataSetInfo, {}, {}, { imageSamplerBindings });

          //passContext.GetCommandBuffer().bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeineInfo.pipelineLayout, VertexDataSetIndex, { vertexDataSet, fragmentDataSet }, { vertexDataOffset });
          passContext.GetCommandBuffer().bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeineInfo.pipelineLayout, VertexDataSetIndex, { vertexDataSet }, { vertexData.dynamicOffset });
          passContext.GetCommandBuffer().bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeineInfo.pipelineLayout, FragmentDataSetIndex, { fragmentDataSet }, {});

          passContext.GetCommandBuffer().draw(4, 1, 0, 0);

          currMin.x += tileSize.x + tilePadding.x;
          if (currMin.x + tileSize.x > 1.0f)
          {
            currMin.x = tilePadding.x;
            currMin.y += tileSize.y + tilePadding.y;
          }
        }*/
        const legit::DescriptorSetLayoutKey *shader_data_set_info = im_gui_shader.program->GetSetInfo(shader_data_set_index);
        auto shader_data = frame_info.memory_pool->BeginSet(shader_data_set_info);
        {
          auto shader_data_buffer = frame_info.memory_pool->GetUniformBufferData<ImGuiShader::ImGuiShaderData>("ImGuiShaderData");
          shader_data_buffer->proj_matrix = glm::ortho(0.0f, float(viewport_extent.width), 0.0f, float(viewport_extent.height));
        }
        frame_info.memory_pool->EndSet();

        auto shader_data_set = this->core->GetDescriptorSetCache()->GetDescriptorSet(*shader_data_set_info, shader_data.uniform_buffer_bindings, {}, {});

        const legit::DescriptorSetLayoutKey *draw_call_set_info = im_gui_shader.program->GetSetInfo(draw_call_data_set_index);
        
        uint32_t list_index_offset = 0;
        uint32_t list_vertex_offset = 0;
        for (int cmd_list_index = 0; cmd_list_index < draw_data->CmdListsCount; cmd_list_index++)
        {
          const ImDrawList* cmd_list = draw_data->CmdLists[cmd_list_index];
          const ImDrawVert* vertex_buffer_data = cmd_list->VtxBuffer.Data;  // vertex buffer generated by Dear ImGui
          const ImDrawIdx* index_buffer_data = cmd_list->IdxBuffer.Data;   // index buffer generated by Dear ImGui

          for (int cmd_index = 0; cmd_index < cmd_list->CmdBuffer.Size; cmd_index++)
          {
            const ImDrawCmd* draw_cmd = &cmd_list->CmdBuffer[cmd_index];
            if (draw_cmd->UserCallback)
            {
              draw_cmd->UserCallback(cmd_list, draw_cmd);
            }
            else
            {
              // The texture for the draw call is specified by pcmd->TextureId.
              // The vast majority of draw calls will use the Dear ImGui texture atlas, which value you have set yourself during initialization.

              legit::ImageView *tex_image_view = (legit::ImageView *)draw_cmd->GetTexID();
              legit::ImageSamplerBinding tex_binding = draw_call_set_info->MakeImageSamplerBinding("tex", tex_image_view, image_space_sampler.get());

              auto draw_call_set = this->core->GetDescriptorSetCache()->GetDescriptorSet(*draw_call_set_info, {}, {}, { tex_binding });

              pass_context.GetCommandBuffer().bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeine_info.pipeline_layout, shader_data_set_index,
                { shader_data_set, draw_call_set },
                { shader_data.dynamic_offset });


              // We are using scissoring to clip some objects. All low-level graphics API should supports it.
              // - If your engine doesn't support scissoring yet, you may ignore this at first. You will get some small glitches
              //   (some elements visible outside their bounds) but you can fix that once everything else works!
              // - Clipping coordinates are provided in imGui coordinates space (from draw_data->DisplayPos to draw_data->DisplayPos + draw_data->DisplaySize)
              //   In a single viewport application, draw_data->DisplayPos will always be (0,0) and draw_data->DisplaySize will always be == io.DisplaySize.
              //   However, in the interest of supporting multi-viewport applications in the future (see 'viewport' branch on github),
              //   always subtract draw_data->DisplayPos from clipping bounds to convert them to your viewport space.
              // - Note that pcmd->ClipRect contains Min+Max bounds. Some graphics API may use Min+Max, other may use Min+Size (size being Max-Min)
              //ImVec2 pos = draw_data->DisplayPos;
              //MyEngineScissor((int)(pcmd->ClipRect.x - pos.x), (int)(pcmd->ClipRect.y - pos.y), (int)(pcmd->ClipRect.z - pos.x), (int)(pcmd->ClipRect.w - pos.y));

              // Render 'pcmd->ElemCount/3' indexed triangles.
              // By default the indices ImDrawIdx are 16-bits, you can change them to 32-bits in imconfig.h if your engine doesn't support 16-bits indices.
              //MyEngineDrawIndexedTriangles(pcmd->ElemCount, sizeof(ImDrawIdx) == 2 ? GL_UNSIGNED_SHORT : GL_UNSIGNED_INT, idx_buffer, vtx_buffer);

              pass_context.GetCommandBuffer().bindVertexBuffers(0, { vertex_buffer }, { 0 });
              pass_context.GetCommandBuffer().bindIndexBuffer(index_buffer, 0, sizeof(ImDrawIdx) == 2 ? vk::IndexType::eUint16 : vk::IndexType::eUint32);
              pass_context.GetCommandBuffer().drawIndexed(draw_cmd->ElemCount, 1, list_index_offset + draw_cmd->IdxOffset, list_vertex_offset + draw_cmd->VtxOffset, 0);
            }
          }
          list_index_offset += cmd_list->IdxBuffer.Size;
          list_vertex_offset += cmd_list->VtxBuffer.Size;
        }
      }
    }));
  }

  void ProcessInput(GLFWwindow *window)
  {
    bool is_window_focused = glfwGetWindowAttrib(window, GLFW_FOCUSED);

    auto &imgui_io = ImGui::GetIO();

    glm::f64vec2 mouse_pos;
    glfwGetCursorPos(window, &mouse_pos.x, &mouse_pos.y);

    imgui_io.MousePos = ImVec2(float(mouse_pos.x), float(mouse_pos.y));             // set the mouse position

    //imguiIO.MouseWheel = inputState.mouseWheel;
    //inputState.mouseWheel = 0.0f;

    // Setup time step
    double curr_time = glfwGetTime();
    imgui_io.DeltaTime = input_state.last_update_time > 0.0 ? (float)(curr_time - input_state.last_update_time) : (float)(1.0f / 60.0f);
    input_state.last_update_time = curr_time;
    
    imgui_io.AddKeyEvent(ImGuiMod_Ctrl,  (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) || (glfwGetKey(window, GLFW_KEY_RIGHT_CONTROL) == GLFW_PRESS));
    imgui_io.AddKeyEvent(ImGuiMod_Shift, (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT)   == GLFW_PRESS) || (glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT)   == GLFW_PRESS));
    imgui_io.AddKeyEvent(ImGuiMod_Alt,   (glfwGetKey(window, GLFW_KEY_LEFT_ALT)     == GLFW_PRESS) || (glfwGetKey(window, GLFW_KEY_RIGHT_ALT)     == GLFW_PRESS));
    imgui_io.AddKeyEvent(ImGuiMod_Super, (glfwGetKey(window, GLFW_KEY_LEFT_SUPER)   == GLFW_PRESS) || (glfwGetKey(window, GLFW_KEY_RIGHT_SUPER)   == GLFW_PRESS));
    /*for (int i = 0; i < 3; i++)
    {
      imguiIO.MouseDown[i] = inputState.mouseButtonsPressed[i] || glfwGetMouseButton(window, i) != 0;    // If a mouse press event came, always pass it as "mouse held this frame", so we don't miss click-release events that are shorter than 1 frame.
      inputState.mouseButtonsPressed[i] = false;
    }*/

    // Hide OS mouse cursor if ImGui is drawing it
    glfwSetInputMode(window, GLFW_CURSOR, imgui_io.MouseDrawCursor ? GLFW_CURSOR_HIDDEN : GLFW_CURSOR_NORMAL);
  }
  void ReloadShaders()
  {
    im_gui_shader.vertex.reset(new legit::Shader(core->GetLogicalDevice(), "../data/Shaders/spirv/ImGui/ImGui.vert.spv"));
    im_gui_shader.fragment.reset(new legit::Shader(core->GetLogicalDevice(), "../data/Shaders/spirv/ImGui/ImGui.frag.spv"));
    im_gui_shader.program.reset(new legit::ShaderProgram(im_gui_shader.vertex.get(), im_gui_shader.fragment.get()));
  }
private:
  //from https://github.com/ocornut/imgui/blob/02af06ea5f57696b93f0dfe77a9e2525522ba76e/backends/imgui_impl_glfw.cpp
  static ImGuiKey GetImGuiKey(int glfw_key)
  {
    switch (glfw_key)
    {
        case GLFW_KEY_TAB: return ImGuiKey_Tab;
        case GLFW_KEY_LEFT: return ImGuiKey_LeftArrow;
        case GLFW_KEY_RIGHT: return ImGuiKey_RightArrow;
        case GLFW_KEY_UP: return ImGuiKey_UpArrow;
        case GLFW_KEY_DOWN: return ImGuiKey_DownArrow;
        case GLFW_KEY_PAGE_UP: return ImGuiKey_PageUp;
        case GLFW_KEY_PAGE_DOWN: return ImGuiKey_PageDown;
        case GLFW_KEY_HOME: return ImGuiKey_Home;
        case GLFW_KEY_END: return ImGuiKey_End;
        case GLFW_KEY_INSERT: return ImGuiKey_Insert;
        case GLFW_KEY_DELETE: return ImGuiKey_Delete;
        case GLFW_KEY_BACKSPACE: return ImGuiKey_Backspace;
        case GLFW_KEY_SPACE: return ImGuiKey_Space;
        case GLFW_KEY_ENTER: return ImGuiKey_Enter;
        case GLFW_KEY_ESCAPE: return ImGuiKey_Escape;
        case GLFW_KEY_APOSTROPHE: return ImGuiKey_Apostrophe;
        case GLFW_KEY_COMMA: return ImGuiKey_Comma;
        case GLFW_KEY_MINUS: return ImGuiKey_Minus;
        case GLFW_KEY_PERIOD: return ImGuiKey_Period;
        case GLFW_KEY_SLASH: return ImGuiKey_Slash;
        case GLFW_KEY_SEMICOLON: return ImGuiKey_Semicolon;
        case GLFW_KEY_EQUAL: return ImGuiKey_Equal;
        case GLFW_KEY_LEFT_BRACKET: return ImGuiKey_LeftBracket;
        case GLFW_KEY_BACKSLASH: return ImGuiKey_Backslash;
        case GLFW_KEY_WORLD_1: return ImGuiKey_Oem102;
        case GLFW_KEY_WORLD_2: return ImGuiKey_Oem102;
        case GLFW_KEY_RIGHT_BRACKET: return ImGuiKey_RightBracket;
        case GLFW_KEY_GRAVE_ACCENT: return ImGuiKey_GraveAccent;
        case GLFW_KEY_CAPS_LOCK: return ImGuiKey_CapsLock;
        case GLFW_KEY_SCROLL_LOCK: return ImGuiKey_ScrollLock;
        case GLFW_KEY_NUM_LOCK: return ImGuiKey_NumLock;
        case GLFW_KEY_PRINT_SCREEN: return ImGuiKey_PrintScreen;
        case GLFW_KEY_PAUSE: return ImGuiKey_Pause;
        case GLFW_KEY_KP_0: return ImGuiKey_Keypad0;
        case GLFW_KEY_KP_1: return ImGuiKey_Keypad1;
        case GLFW_KEY_KP_2: return ImGuiKey_Keypad2;
        case GLFW_KEY_KP_3: return ImGuiKey_Keypad3;
        case GLFW_KEY_KP_4: return ImGuiKey_Keypad4;
        case GLFW_KEY_KP_5: return ImGuiKey_Keypad5;
        case GLFW_KEY_KP_6: return ImGuiKey_Keypad6;
        case GLFW_KEY_KP_7: return ImGuiKey_Keypad7;
        case GLFW_KEY_KP_8: return ImGuiKey_Keypad8;
        case GLFW_KEY_KP_9: return ImGuiKey_Keypad9;
        case GLFW_KEY_KP_DECIMAL: return ImGuiKey_KeypadDecimal;
        case GLFW_KEY_KP_DIVIDE: return ImGuiKey_KeypadDivide;
        case GLFW_KEY_KP_MULTIPLY: return ImGuiKey_KeypadMultiply;
        case GLFW_KEY_KP_SUBTRACT: return ImGuiKey_KeypadSubtract;
        case GLFW_KEY_KP_ADD: return ImGuiKey_KeypadAdd;
        case GLFW_KEY_KP_ENTER: return ImGuiKey_KeypadEnter;
        case GLFW_KEY_KP_EQUAL: return ImGuiKey_KeypadEqual;
        case GLFW_KEY_LEFT_SHIFT: return ImGuiKey_LeftShift;
        case GLFW_KEY_LEFT_CONTROL: return ImGuiKey_LeftCtrl;
        case GLFW_KEY_LEFT_ALT: return ImGuiKey_LeftAlt;
        case GLFW_KEY_LEFT_SUPER: return ImGuiKey_LeftSuper;
        case GLFW_KEY_RIGHT_SHIFT: return ImGuiKey_RightShift;
        case GLFW_KEY_RIGHT_CONTROL: return ImGuiKey_RightCtrl;
        case GLFW_KEY_RIGHT_ALT: return ImGuiKey_RightAlt;
        case GLFW_KEY_RIGHT_SUPER: return ImGuiKey_RightSuper;
        case GLFW_KEY_MENU: return ImGuiKey_Menu;
        case GLFW_KEY_0: return ImGuiKey_0;
        case GLFW_KEY_1: return ImGuiKey_1;
        case GLFW_KEY_2: return ImGuiKey_2;
        case GLFW_KEY_3: return ImGuiKey_3;
        case GLFW_KEY_4: return ImGuiKey_4;
        case GLFW_KEY_5: return ImGuiKey_5;
        case GLFW_KEY_6: return ImGuiKey_6;
        case GLFW_KEY_7: return ImGuiKey_7;
        case GLFW_KEY_8: return ImGuiKey_8;
        case GLFW_KEY_9: return ImGuiKey_9;
        case GLFW_KEY_A: return ImGuiKey_A;
        case GLFW_KEY_B: return ImGuiKey_B;
        case GLFW_KEY_C: return ImGuiKey_C;
        case GLFW_KEY_D: return ImGuiKey_D;
        case GLFW_KEY_E: return ImGuiKey_E;
        case GLFW_KEY_F: return ImGuiKey_F;
        case GLFW_KEY_G: return ImGuiKey_G;
        case GLFW_KEY_H: return ImGuiKey_H;
        case GLFW_KEY_I: return ImGuiKey_I;
        case GLFW_KEY_J: return ImGuiKey_J;
        case GLFW_KEY_K: return ImGuiKey_K;
        case GLFW_KEY_L: return ImGuiKey_L;
        case GLFW_KEY_M: return ImGuiKey_M;
        case GLFW_KEY_N: return ImGuiKey_N;
        case GLFW_KEY_O: return ImGuiKey_O;
        case GLFW_KEY_P: return ImGuiKey_P;
        case GLFW_KEY_Q: return ImGuiKey_Q;
        case GLFW_KEY_R: return ImGuiKey_R;
        case GLFW_KEY_S: return ImGuiKey_S;
        case GLFW_KEY_T: return ImGuiKey_T;
        case GLFW_KEY_U: return ImGuiKey_U;
        case GLFW_KEY_V: return ImGuiKey_V;
        case GLFW_KEY_W: return ImGuiKey_W;
        case GLFW_KEY_X: return ImGuiKey_X;
        case GLFW_KEY_Y: return ImGuiKey_Y;
        case GLFW_KEY_Z: return ImGuiKey_Z;
        case GLFW_KEY_F1: return ImGuiKey_F1;
        case GLFW_KEY_F2: return ImGuiKey_F2;
        case GLFW_KEY_F3: return ImGuiKey_F3;
        case GLFW_KEY_F4: return ImGuiKey_F4;
        case GLFW_KEY_F5: return ImGuiKey_F5;
        case GLFW_KEY_F6: return ImGuiKey_F6;
        case GLFW_KEY_F7: return ImGuiKey_F7;
        case GLFW_KEY_F8: return ImGuiKey_F8;
        case GLFW_KEY_F9: return ImGuiKey_F9;
        case GLFW_KEY_F10: return ImGuiKey_F10;
        case GLFW_KEY_F11: return ImGuiKey_F11;
        case GLFW_KEY_F12: return ImGuiKey_F12;
        case GLFW_KEY_F13: return ImGuiKey_F13;
        case GLFW_KEY_F14: return ImGuiKey_F14;
        case GLFW_KEY_F15: return ImGuiKey_F15;
        case GLFW_KEY_F16: return ImGuiKey_F16;
        case GLFW_KEY_F17: return ImGuiKey_F17;
        case GLFW_KEY_F18: return ImGuiKey_F18;
        case GLFW_KEY_F19: return ImGuiKey_F19;
        case GLFW_KEY_F20: return ImGuiKey_F20;
        case GLFW_KEY_F21: return ImGuiKey_F21;
        case GLFW_KEY_F22: return ImGuiKey_F22;
        case GLFW_KEY_F23: return ImGuiKey_F23;
        case GLFW_KEY_F24: return ImGuiKey_F24;
        default: return ImGuiKey_None;
    }
  }

  void InitCallbacks(GLFWwindow *window)
  {
    ImGuiIO& imgui_io = ImGui::GetIO();
    /*imguiIO.SetClipboardTextFn = [this]() {};
    imguiIO.GetClipboardTextFn = GetClipboardText;*/
/*#ifdef _WIN32
    imguiIO.ImeWindowHandle = glfwGetWin32Window(window);
#endif*/
    glfwSetMouseButtonCallback(window, MouseButtonCallback);
    glfwSetScrollCallback(window, ScrollCallback);
    glfwSetKeyCallback(window, KeyCallback);
    glfwSetCharCallback(window, CharCallback);
  }

  static void KeyCallback(GLFWwindow* window, int key, int, int action, int mods)
  {
    InputState *input_state = (InputState*)glfwGetWindowUserPointer(window);

    ImGuiIO& imgui_io = ImGui::GetIO();
    bool is_down = (action != GLFW_RELEASE);
    imgui_io.AddKeyEvent(GetImGuiKey(key), action != GLFW_RELEASE);

    (void)mods; // Modifiers are not reliable across systems

  }

  static void CharCallback(GLFWwindow* window, unsigned int c)
  {
    InputState *input_state = (InputState*)glfwGetWindowUserPointer(window);

    ImGuiIO& imgui_io = ImGui::GetIO();
    if (c > 0 && c < 0x10000)
      imgui_io.AddInputCharacter((unsigned short)c);
  }

  static void MouseButtonCallback(GLFWwindow *window, int button, int action, int /*mods*/)
  {
    InputState *input_state = (InputState*)glfwGetWindowUserPointer(window);

    ImGuiIO& imgui_io = ImGui::GetIO();
    if (button < 512)
    {
      imgui_io.MouseDown[button] = (action != GLFW_RELEASE);
    }
  }

  static void ScrollCallback(GLFWwindow *window, double x_offset, double y_offset)
  {
    InputState *input_state = (InputState*)glfwGetWindowUserPointer(window);

    ImGuiIO& imgui_io = ImGui::GetIO();
    imgui_io.MouseWheel += float(y_offset);
    imgui_io.MouseWheelH += float(x_offset);
  }

  /*static const char* GetClipboardText()
  {
    return glfwGetClipboardString(g_Window);
  }

  static void SetClipboardText(const char* text)
  {
    glfwSetClipboardString(g_Window, text);
  }*/

  void UploadBuffers(legit::Buffer *vertex_buffer, legit::Buffer *index_buffer, ImDrawData* draw_data)
  {
    ImDrawVert *vert_buf_memory = (ImDrawVert*)vertex_buffer->Map();
    ImDrawIdx *index_buf_memory = (ImDrawIdx*)index_buffer->Map();

    for (int cmd_list_index = 0; cmd_list_index < draw_data->CmdListsCount; cmd_list_index++)
    {
      const ImDrawList* cmd_list = draw_data->CmdLists[cmd_list_index];

      memcpy(vert_buf_memory, cmd_list->VtxBuffer.Data, cmd_list->VtxBuffer.Size * sizeof(ImDrawVert));
      memcpy(index_buf_memory, cmd_list->IdxBuffer.Data, cmd_list->IdxBuffer.Size * sizeof(ImDrawIdx));

      vert_buf_memory += cmd_list->VtxBuffer.Size;
      index_buf_memory += cmd_list->IdxBuffer.Size;
    }
    index_buffer->Unmap();
    vertex_buffer->Unmap();
  }

  struct InputState
  {
    float mouse_wheel = 0.0f;
    double last_update_time = 0.0;
    bool mouse_buttons_pressed[3] = { 0 };
  }input_state;
  #pragma pack(push, 1)
  struct ImGuiVertex
  {
    glm::vec2 pos;
    glm::vec2 uv;
    glm::uint32_t color;
  };
  #pragma pack(pop)
  struct FrameResources
  {
    FrameResources(legit::Core *core, size_t max_vertices_count, size_t max_indices_count)
    {
      im_gui_index_buffer = std::unique_ptr<legit::Buffer>(new legit::Buffer(core->GetPhysicalDevice(), core->GetLogicalDevice(), sizeof(glm::uint32_t) * max_indices_count, vk::BufferUsageFlagBits::eIndexBuffer, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent));
      im_gui_vertex_buffer = std::unique_ptr<legit::Buffer>(new legit::Buffer(core->GetPhysicalDevice(), core->GetLogicalDevice(), sizeof(ImGuiVertex) * max_vertices_count, vk::BufferUsageFlagBits::eVertexBuffer, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent));
    }

    std::unique_ptr<legit::Buffer> im_gui_index_buffer;
    std::unique_ptr<legit::Buffer> im_gui_vertex_buffer;
  };
  std::vector<std::unique_ptr<FrameResources> > frame_resources;

  void LoadImguiFont()
  {
    ImGuiIO& im_gui_io = ImGui::GetIO();

    int width, height;
    unsigned char* pixels = nullptr;
    im_gui_io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

    auto texel_data = legit::CreateSimpleImageTexelData(pixels, width, height);
    auto font_create_desc = legit::Image::CreateInfo2d(texel_data.base_size, uint32_t(texel_data.mips.size()), 1, texel_data.format, vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferDst);

    this->font_image = std::unique_ptr<legit::Image>(new legit::Image(core->GetPhysicalDevice(), core->GetLogicalDevice(), font_create_desc));
    legit::LoadTexelData(core, &texel_data, font_image->GetImageData());
    this->font_image_view = std::unique_ptr<legit::ImageView>(new legit::ImageView(core->GetLogicalDevice(), font_image->GetImageData(), 0, font_image->GetImageData()->GetMipsCount(), 0, 1));

    im_gui_io.Fonts->TexID = (void*)font_image_view.get();
  }

  const static uint32_t shader_data_set_index = 0;
  const static uint32_t draw_call_data_set_index = 1;

  static legit::VertexDeclaration GetImGuiVertexDeclaration()
  {
    legit::VertexDeclaration vertex_decl;
    vertex_decl.AddVertexInputBinding(0, sizeof(ImDrawVert));
    vertex_decl.AddVertexAttribute(0, offsetof(ImDrawVert, pos), legit::VertexDeclaration::AttribTypes::vec2, 0);
    vertex_decl.AddVertexAttribute(0, offsetof(ImDrawVert, uv), legit::VertexDeclaration::AttribTypes::vec2, 1);
    vertex_decl.AddVertexAttribute(0, offsetof(ImDrawVert, col), legit::VertexDeclaration::AttribTypes::color32, 2);

    return vertex_decl;
  }

  struct ImGuiShader
  {
    #pragma pack(push, 1)
    struct ImGuiShaderData
    {
      glm::mat4 proj_matrix;
    };
    #pragma pack(pop)

    std::unique_ptr<legit::Shader> vertex;
    std::unique_ptr<legit::Shader> fragment;
    std::unique_ptr<legit::ShaderProgram> program;
  } im_gui_shader;

  vk::Extent2D viewport_extent;

  std::unique_ptr<legit::ImageView> font_image_view;
  std::unique_ptr<legit::Image> font_image;

  std::unique_ptr<legit::Sampler> image_space_sampler;
  ImGuiContext *imgui_context;
  legit::Core *core;
};