/* SPDX-License-Identifier: AGPL-3.0-or-later */
#ifndef FS_PARALLEL_THREAD_POOL_H
#define FS_PARALLEL_THREAD_POOL_H
#include "../stdafx.h"
#include <condition_variable>
#include <mutex>
namespace fs::parallel
{
class ThreadPool
{
public:
  ~ThreadPool() noexcept
  {
    stopped = true;
    cv.notify_all();
    // threads are all detached, so should just stop
    for (auto& t : threads)
    {
      t.join();
    }
    threads.clear();
  }

private:
  ThreadPool(const size_t num_threads = 32) noexcept : num_threads_(num_threads)
  {
    for (size_t i = 0; i < num_threads_; ++i)
    {
      threads.emplace_back([&]() {
#ifdef DEBUG_PARALLEL
        // get once since reference will change value
        const auto n = i;
        size_t count{0};
#endif
        while (!stopped)
        {
          std::packaged_task<void()> t;
          {
            std::unique_lock lk(mutex_);
            cv.wait(lk, [&]() { return stopped || !tasks.empty(); });
            if (stopped || tasks.empty())
            {
              // loop forever, but do nothing this time
              continue;
            }
            t = std::move(tasks.front());
            tasks.pop_front();
          }
          t();
#ifdef DEBUG_PARALLEL
          ++count;
#endif
        }
#ifdef DEBUG_PARALLEL
        cout << std::format("thread {:03d} did {:05d} jobs\n", n, count);
#endif
      });
      // threads.back().detach();
    }
  }

public:
  template <class _Tp, class _ForwardIteratorSource, class __OutputIterator, class _UnaryOperation>
  __OutputIterator do_transform(
    _ForwardIteratorSource __from,
    __OutputIterator __result,
    _UnaryOperation __op
  )
  {
    using _ForwardIterator = decltype(__from.begin());
    using V = _ForwardIterator::value_type;
    std::list<std::future<void>> futures{};
    {
      {
        for (const V& v : __from)
        {
          std::packaged_task<void()> t{[&](auto& cur, auto& value) {
            return [&]() { cur = std::move(__op(value)); };
          }(*__result, v)};
          futures.push_back(t.get_future());
          {   // task includes copying to output
            std::unique_lock lk{mutex_};
            tasks.emplace_back(std::move(t));
          }
          // move to next output location
          ++__result;
          cv.notify_one();
        }
      }
    }
    while (0 < futures.size())
    {
      auto f = std::move(futures.front());
      futures.pop_front();
      // already copied
      f.get();
    }
    return __result;
  }
  template <typename _ForwardIteratorSource, typename _UnaryOperation>
  void do_par_each(_ForwardIteratorSource& __from, _UnaryOperation __op)
  {
    using _ForwardIterator = decltype(__from.begin());
    using V = _ForwardIterator::value_type;
    std::list<std::future<void>> futures{};
    {
      {
        for (const V& v : __from)
        {
          // no return value to copy so just call with bind()
          std::packaged_task<void()> t{std::bind(__op, v)};
          futures.push_back(t.get_future());
          {   // task includes copying to output
            std::unique_lock lk{mutex_};
            tasks.emplace_back(std::move(t));
          }
          // move to next output location
          cv.notify_one();
        }
      }
    }
    // still need to wait for results
    while (0 < futures.size())
    {
      auto f = std::move(futures.front());
      futures.pop_front();
      // already copied
      f.get();
    }
  }
  template <
    typename _ForwardIteratorSource,
    class _Tp,
    class _BinaryOperation,
    class _UnaryOperation>
  _Tp do_transform_reduce(
    const _ForwardIteratorSource& __from,
    _Tp __init,
    _BinaryOperation __binary_op,
    _UnaryOperation __unary_op
  )
  {
    using _ForwardIterator = decltype(__from.begin());
    using V = _ForwardIterator::value_type;
    std::list<_Tp> results{};
    // pre-allocate
    results.resize(static_cast<size_t>(std::distance(__from.begin(), __from.end())));
    auto __result = results.begin();
    std::list<std::future<void>> futures{};
    {
      {
        for (const V& v : __from)
        {
          // still use copy because pool threads expect void()
          std::packaged_task<void()> t{[&](auto& cur, auto& value) {
            return [&]() { cur = std::move(__unary_op(value)); };
          }(*__result, v)};
          futures.push_back(t.get_future());
          {   // task includes copying to output
            std::unique_lock lk{mutex_};
            tasks.emplace_back(std::move(t));
          }
          // move to next output location
          ++__result;
          cv.notify_one();
        }
      }
    }
    _Tp r = __init;
    while (0 < futures.size())
    {
      auto f = std::move(futures.front());
      futures.pop_front();
      // already copied
      f.get();
      auto cur = std::move(results.front());
      results.pop_front();
      r = __binary_op(r, cur);
    }
    return r;
    // return __result;
  }
  // void stop() noexcept
  // {
  //   stopped = true;
  //   cv.notify_all();
  // }
  static ThreadPool& instance() noexcept
  {
    static ThreadPool p{};
    return p;
  }

private:
  bool stopped{false};
  size_t num_threads_{};
  // task list is static so static threads see it
  std::list<std::packaged_task<void()>> tasks{};
  std::list<std::thread> threads;
  std::condition_variable cv{};
  mutex mutex_{};
};
}
#endif
