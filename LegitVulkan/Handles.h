#pragma once
namespace legit
{

  template<typename HandleInfo, typename Factory>
  struct UniqueHandle;

  template<typename HandleInfo, typename Factory>
  struct UniqueHandle
  {
    UniqueHandle()
    {
      is_attached = false;
    }
    UniqueHandle<HandleInfo, Factory> &operator = (UniqueHandle<HandleInfo, Factory> &other) = delete;
    UniqueHandle<HandleInfo, Factory> &operator = (const UniqueHandle<HandleInfo, Factory> &other) = delete;
    UniqueHandle<HandleInfo, Factory> &operator = (UniqueHandle<HandleInfo, Factory> &&other)
    {
      if (is_attached)
      {
        this->info.Reset();
      }
      this->is_attached = other.is_attached;
      other.is_attached = false;
      this->info = other.info;
      return *this;
    }
    UniqueHandle(UniqueHandle<HandleInfo, Factory> &&other)
    {
      is_attached = other.is_attached;
      other.is_attached = false;
      this->info = other.info;
    }
    ~UniqueHandle()
    {
      if (is_attached)
        info.Reset();
    }
    void Detach()
    {
      is_attached = false;
    }
    void Reset()
    {
      Detach();
      info.Reset();
    }
    bool IsAttached()
    {
      return is_attached;
    }
    const HandleInfo &Get() const
    {
      return info;
    }
    const HandleInfo *operator ->() const
    {
      return &info;
    }
  private:
    UniqueHandle(const HandleInfo &info, bool is_attached = true):
      info(info),
      is_attached(is_attached)
    {
    }
    friend Factory;
    bool is_attached;
    HandleInfo info;
  };
}