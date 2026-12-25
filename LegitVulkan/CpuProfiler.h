#pragma once
#include "Handles.h"
#include "../LegitProfiler/ProfilerTask.h"
#include <vector>
#include <chrono>
#include <assert.h>
namespace legit
{
  class CpuProfiler
  {
  public:
    CpuProfiler()
    {
      frame_index = 0;
    }
    size_t StartTask(std::string task_name, uint32_t task_color)
    {
      legit::ProfilerTask task;
      task.color = task_color;
      task.name = task_name;
      task.start_time = GetCurrFrameTimeSeconds();
      task.end_time = -1.0;
      size_t task_id = profiler_tasks.size();
      profiler_tasks.push_back(task);
      return task_id;
    }
    ProfilerTask EndTask(size_t task_id)
    {
      assert(profiler_tasks.size() == task_id + 1 && profiler_tasks.back().end_time < 0.0);
      profiler_tasks.back().end_time = GetCurrFrameTimeSeconds();
      return profiler_tasks.back();
    }

    size_t StartFrame()
    {
      profiler_tasks.clear();
      frame_start_time = hrc::now();
      return frame_index;
    }
    void EndFrame(size_t frame_id)
    {
      assert(frame_id == frame_index);
      frame_index++;
    }
    const std::vector<ProfilerTask> &GetProfilerTasks()
    {
      return profiler_tasks;
    }
  private:
    double GetCurrFrameTimeSeconds()
    {
      return double(std::chrono::duration_cast<std::chrono::microseconds>(hrc::now() - frame_start_time).count()) / 1e6;
    }

    struct TaskHandleInfo
    {
      TaskHandleInfo(CpuProfiler *_profiler, size_t _taskId)
      {
        this->profiler = _profiler;
        this->task_id = _taskId;
      }
      void Reset()
      {
        profiler->EndTask(task_id);
      }
      CpuProfiler *profiler;
      size_t task_id;
    };
    struct FrameHandleInfo
    {
      FrameHandleInfo(CpuProfiler *_profiler, size_t _frameId)
      {
        this->profiler = _profiler;
        this->frame_id = _frameId;
      }
      void Reset()
      {
        profiler->EndFrame(frame_id);
      }
      CpuProfiler *profiler;
      size_t frame_id;
    };
  public:
    using ScopedTask = UniqueHandle<TaskHandleInfo, CpuProfiler>;
    ScopedTask StartScopedTask(std::string task_name, uint32_t task_color)
    {
      return ScopedTask(TaskHandleInfo(this, StartTask(task_name, task_color)), true);
    }
    using ScopedFrame = UniqueHandle<FrameHandleInfo, CpuProfiler>;
    ScopedFrame StartScopedFrame()
    {
      return ScopedFrame(FrameHandleInfo(this, StartFrame()), true);
    }
  private:
    using hrc = std::chrono::high_resolution_clock;
    size_t frame_index;
    std::vector<legit::ProfilerTask> profiler_tasks;
    hrc::time_point frame_start_time;
    friend struct UniqueHandle<TaskHandleInfo, CpuProfiler>;
  };
}