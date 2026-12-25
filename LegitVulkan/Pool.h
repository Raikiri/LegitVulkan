#pragma once
namespace Utils
{
  template<typename T>
  struct Pool
  {
    struct Id
    {
      Id(size_t val) : as_int(val) {}
      Id() : as_int(size_t(-1)) {}
      bool operator == (const Id &other) const { return this->as_int == other.as_int; }
      size_t as_int;
    };
    struct Iterator
    {
      Iterator(Id id, Pool<T> &pool) :
        id(id),
        pool(pool)
      {
        Skip();
      }
      T &operator *()
      {
        return pool.Get(id);
      }
      void operator++()
      {
        id.as_int++;
        Skip();
      }
      bool operator != (const Iterator &other)
      {
        return this->id.as_int != other.id.as_int;
      }
    private:
      void Skip()
      {
        for (; id.as_int < pool.GetSize() && !pool.IsPresent(id); id.as_int++);
      }
      Id id;
      Pool<T> &pool;
    };

    Iterator begin()
    {
      return Iterator({ 0 }, *this);
    }
    Iterator end()
    {
      return Iterator({ GetSize() }, *this);
    }

    Id Add(T &&elem)
    {
      if (free_ids.size() > 0)
      {
        Id id = { free_ids.back() };
        free_ids.pop_back();
        data[id.as_int] = std::move(elem);
        is_present[id.as_int] = true;
        return id;
      }
      else
      {
        Id id = { data.size() };
        data.emplace_back(std::move(elem));
        is_present.push_back(true);
        return id;
      }
    }
    void Release(const Id &id)
    {
      assert(is_present[id.as_int]);
      is_present[id.as_int] = false;
      free_ids.push_back(id);
    }
    const T& Get(const Id &id) const
    {
      assert(id.as_int != size_t(-1));
      assert(id.as_int < data.size());
      assert(is_present[id.as_int]);
      return data[id.as_int];
    }
    T& Get(const Id &id)
    {
      assert(id.as_int != size_t(-1));
      assert(id.as_int < data.size());
      assert(is_present[id.as_int]);
      return data[id.as_int];
    }
    size_t GetSize()
    {
      return data.size();
    }
    bool IsPresent(Id id)
    {
      return is_present[id.as_int];
    }
  private:
    std::vector<T> data;
    std::vector<bool> is_present;
    std::vector<Id> free_ids;
  };
}