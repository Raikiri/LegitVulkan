#include <chrono>
namespace legit
{
  class GpuProfiler
  {
  public:
    GpuProfiler(vk::PhysicalDevice physical_device, vk::Device logical_device, uint32_t max_timestamps_count) :
      logical_device(logical_device),
      timestamp_query(physical_device, logical_device, max_timestamps_count)
    {
      frame_index = 0;
    }
    size_t StartTask(std::string task_name, uint32_t task_color, vk::PipelineStageFlagBits pipeline_stage_flags)
    {
      timestamp_query.AddTimestamp(frame_command_buffer, profiler_tasks.size(), pipeline_stage_flags);

      legit::ProfilerTask task;
      task.color = task_color;
      task.name = task_name;
      task.start_time = -1.0;
      task.end_time = -1.0;
      size_t task_id = profiler_tasks.size();
      profiler_tasks.push_back(task);


      return task_id;
    }
    void EndTask(size_t task_id)
    {
      assert(profiler_tasks.size() == task_id + 1 && profiler_tasks.back().end_time < 0.0);
    }

    size_t StartFrame(vk::CommandBuffer command_buffer)
    {
      this->frame_command_buffer = command_buffer;
      profiler_tasks.clear();
      timestamp_query.ResetQueryPool(frame_command_buffer);
      return frame_index;
    }
    void EndFrame(size_t frame_id)
    {
      timestamp_query.AddTimestamp(frame_command_buffer, profiler_tasks.size(), vk::PipelineStageFlagBits::eBottomOfPipe);

      assert(frame_id == frame_index);
      frame_index++;
    }
    const std::vector<ProfilerTask> &GetProfilerTasks()
    {
      return profiler_tasks;
    }
  private:

    struct TaskHandleInfo
    {
      TaskHandleInfo(GpuProfiler *_profiler, size_t _taskId)
      {
        this->profiler = _profiler;
        this->task_id = _taskId;
      }
      void Reset()
      {
        profiler->EndTask(task_id);
      }
      GpuProfiler *profiler;
      size_t task_id;
    };
    struct FrameHandleInfo
    {
      FrameHandleInfo(GpuProfiler *_profiler, size_t _frameId)
      {
        this->profiler = _profiler;
        this->frame_id = _frameId;
      }
      void Reset()
      {
        profiler->EndFrame(frame_id);
      }
      GpuProfiler *profiler;
      size_t frame_id;
    };
  public:
    using ScopedTask = UniqueHandle<TaskHandleInfo, GpuProfiler>;
    ScopedTask StartScopedTask(std::string task_name, uint32_t task_color, vk::PipelineStageFlagBits pipeline_stage_flags)
    {
      return ScopedTask(TaskHandleInfo(this, StartTask(task_name, task_color, pipeline_stage_flags)), true);
    }
    using ScopedFrame = UniqueHandle<FrameHandleInfo, GpuProfiler>;
    ScopedFrame StartScopedFrame(vk::CommandBuffer command_buffer)
    {
      return ScopedFrame(FrameHandleInfo(this, StartFrame(command_buffer)), true);
    }

    const std::vector<legit::ProfilerTask> &GetProfilerData()
    {
      return profiler_tasks;
    }
    void GatherTimestamps()
    {
      if (profiler_tasks.size() > 0)
      {
        legit::TimestampQuery::QueryResult res = timestamp_query.QueryResults(logical_device);
        assert(res.size == this->profiler_tasks.size() + 1); //1 is because of end-of-frame timestamp

        for (size_t task_index = 0; task_index < profiler_tasks.size(); task_index++)
        {
          auto &task = profiler_tasks[task_index];
          task.start_time = res.data[task_index].time;
          task.end_time = res.data[task_index + 1].time;
        }
      }
    }
  private:
    vk::Device logical_device;
    TimestampQuery timestamp_query;
    size_t frame_index;
    std::vector<legit::ProfilerTask> profiler_tasks;
    vk::CommandBuffer frame_command_buffer;
    friend struct UniqueHandle<TaskHandleInfo, GpuProfiler>;
  };
}