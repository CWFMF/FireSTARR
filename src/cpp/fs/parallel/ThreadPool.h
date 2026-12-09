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
    stopped_ = true;
    cv_.notify_all();
    // threads are all detached, so should just stop
    for (auto& t : threads_)
    {
      t.join();
    }
    threads_.clear();
  }

private:
  ThreadPool(const size_t num_threads = 32) noexcept : num_threads_(num_threads)
  {
    for (size_t i = 0; i < num_threads_; ++i)
    {
      threads_.emplace_back([&]() {
#ifdef DEBUG_PARALLEL
        // get once since reference will change value
        const auto n = i;
        size_t count{0};
#endif
        while (!stopped_)
        {
          std::packaged_task<void()> t;
          {
            std::unique_lock lk(mutex_);
            cv_.wait(lk, [&]() { return stopped_ || !tasks_.empty(); });
            if (stopped_ || tasks_.empty())
            {
              // loop forever, but do nothing this time
              continue;
            }
            t = std::move(tasks_.front());
            tasks_.pop_front();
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

private:
  void wait_for_futures(
    std::list<std::packaged_task<void()>>& tasks,
    std::vector<std::future<void>>& futures,
    std::function<void(const size_t)> when_done
  ) noexcept
  {
    {
      std::unique_lock lk{mutex_};
      for (auto& t : tasks)
      {
        tasks_.push_back(std::move(t));
        cv_.notify_one();
      }
    }
    // no need to remove from list
    for (size_t i = 0; i < futures.size(); ++i)
    {
      auto& f = futures[i];
      f.get();
      // call function that needs to happen when this future is done
      when_done(i);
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
    std::vector<std::future<void>> futures{};
    std::list<std::packaged_task<void()>> tasks{};
    for (const V& v : __from)
    {
      std::packaged_task<void()> t{[&](auto& cur, auto& value) {
        return [&]() { cur = std::move(__op(value)); };
      }(*__result, v)};
      futures.push_back(t.get_future());
      tasks.emplace_back(std::move(t));
      // move to next output location
      ++__result;
    }
    std::function do_nothing = [](const size_t) { };
    wait_for_futures(tasks, futures, do_nothing);
    return __result;
  }
  template <typename _ForwardIteratorSource, typename _UnaryOperation>
  void do_par_each(_ForwardIteratorSource& __from, _UnaryOperation __op)
  {
    using _ForwardIterator = decltype(__from.begin());
    using V = _ForwardIterator::value_type;
    std::vector<std::future<void>> futures{};
    std::list<std::packaged_task<void()>> tasks{};
    for (const V& v : __from)
    {
      // no return value to copy so just call with bind()
      std::packaged_task<void()> t{std::bind(__op, v)};
      futures.push_back(t.get_future());
      tasks.emplace_back(std::move(t));
    }
    std::function do_nothing = [](const size_t) { };
    wait_for_futures(tasks, futures, do_nothing);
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
    // NOTE: order of results is not specified, so __binary_op() can't change results based on order
    std::mutex m{};
    std::vector<std::future<void>> futures{};
    std::list<std::packaged_task<void()>> tasks{};
    std::vector<_Tp> results{};
    size_t i = 0;
    for (const V& v : __from)
    {
      // still use copy because pool threads expect void()
      std::packaged_task<void()> t{[&](const size_t n, auto& value) {
        return [&]() { results[n] = std::move(__unary_op(value)); };
      }(i, v)};
      futures.push_back(t.get_future());
      tasks.emplace_back(std::move(t));
      ++i;
    }
    results.resize(i);
    _Tp result = __init;
    std::function<void(size_t)> reduce = [&](const size_t) {
      result = __binary_op(result, results[i]);
    };
    wait_for_futures(tasks, futures, reduce);
    return result;
  }
  // void stop() noexcept
  // {
  //   stopped = true;
  //   cv.notify_all();
  // }
  static ThreadPool& instance() noexcept
  {
    static ThreadPool p{std::thread::hardware_concurrency()};
    return p;
  }

private:
  bool stopped_{false};
  size_t num_threads_{};
  // task list is static so static threads see it
  std::list<std::packaged_task<void()>> tasks_{};
  std::list<std::thread> threads_;
  std::condition_variable cv_{};
  mutex mutex_{};
};
}
#endif
