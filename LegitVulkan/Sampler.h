namespace legit
{
  class Sampler
  {
  public:
    vk::Sampler GetHandle() const
    {
      return sampler_handle.get();
    }
    
    bool operator <(const Sampler &other) const
    {
      return std::tie(sampler_handle.get()) < std::tie(other.sampler_handle.get());
    }
    Sampler(vk::Device logical_device, vk::SamplerAddressMode address_mode, vk::Filter min_mag_filter_type, vk::SamplerMipmapMode mip_filter_type, bool use_comparison = false, vk::BorderColor border_color = vk::BorderColor())
    {
      auto sampler_create_info = vk::SamplerCreateInfo()
        .setAddressModeU(address_mode)
        .setAddressModeV(address_mode)
        .setAddressModeW(address_mode)
        .setAnisotropyEnable(false)
        .setCompareEnable(use_comparison)
        .setCompareOp(use_comparison ? vk::CompareOp::eLessOrEqual : vk::CompareOp::eAlways)
        .setMagFilter(min_mag_filter_type)
        .setMinFilter(min_mag_filter_type)
        .setMaxLod(1e7f)
        .setMinLod(0.0f)
        .setMipmapMode(mip_filter_type)
        .setUnnormalizedCoordinates(false)
        .setBorderColor(border_color);

      sampler_handle = logical_device.createSamplerUnique(sampler_create_info);
    }
  private:
    vk::UniqueSampler sampler_handle;
  };
}