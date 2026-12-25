namespace legit
{
  struct TimestampQuery
  {

    TimestampQuery(vk::PhysicalDevice physical_device, vk::Device logical_device, uint32_t _maxTimestampsCount)
    {
      auto query_pool_info = vk::QueryPoolCreateInfo()
        .setQueryType(vk::QueryType::eTimestamp)
        .setQueryCount(_maxTimestampsCount);
      this->query_pool = logical_device.createQueryPoolUnique(query_pool_info);
      this->timestamp_datum.resize(_maxTimestampsCount);
      this->query_results.resize(_maxTimestampsCount);
      this->curr_timestamp_index = 0;
      this->timestamp_period = physical_device.getProperties().limits.timestampPeriod;
      //this->timestampMask = physicalDevice.getProperties().limits.time
    }
    void ResetQueryPool(vk::CommandBuffer command_buffer)
    {
      command_buffer.resetQueryPool(query_pool.get(), 0, uint32_t(timestamp_datum.size()));
      curr_timestamp_index = 0;
    }
    void AddTimestamp(vk::CommandBuffer command_buffer, size_t timestamp_name, vk::PipelineStageFlagBits pipeline_stage)
    {
      assert(curr_timestamp_index < timestamp_datum.size());
      command_buffer.writeTimestamp(pipeline_stage, query_pool.get(), curr_timestamp_index);
      timestamp_datum[curr_timestamp_index].timestamp_name = timestamp_name;
      curr_timestamp_index++;
    }
    struct QueryResult
    {
      struct TimestampData
      {
        size_t timestamp_name;
        double time;
      };

      const TimestampData *data;
      size_t size;
    };
    QueryResult QueryResults(vk::Device logical_device)
    {
      std::fill(query_results.begin(), query_results.end(), 0);
      auto query_res = logical_device.getQueryPoolResults(query_pool.get(), 0, curr_timestamp_index, query_results.size() * sizeof(std::uint64_t), query_results.data(), sizeof(std::uint64_t), vk::QueryResultFlagBits::e64 | vk::QueryResultFlagBits::eWait);
      //assert(queryRes == vk::Result::eSuccess);
      if (query_res == vk::Result::eSuccess)
      {
        for (uint32_t timestamp_index = 0; timestamp_index < curr_timestamp_index; timestamp_index++)
        {
          timestamp_datum[timestamp_index].time = (query_results[timestamp_index] - query_results[0]) * double(timestamp_period / 1e9); //in seconds
        }
      }

      QueryResult res;
      res.data = timestamp_datum.data();
      res.size = curr_timestamp_index;
      return res;
    }
  private:
    std::vector<uint64_t> query_results;
    std::vector<QueryResult::TimestampData> timestamp_datum;
    vk::UniqueQueryPool query_pool;
    uint32_t curr_timestamp_index;
    float timestamp_period;
    uint64_t timestamp_mask;
  };
}