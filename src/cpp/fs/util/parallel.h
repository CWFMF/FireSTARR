/* SPDX-License-Identifier: AGPL-3.0-or-later */
#ifndef FS_PARALLEL_H
#define FS_PARALLEL_H
#include "../stdafx.h"
#include <condition_variable>
#include <mutex>
#define USE_FUTURES
// #undef USE_FUTURES
#ifdef USE_FUTURES
#include <future>
#endif
namespace fs
{
namespace parallel
{
/**
 * \brief Provides the ability to limit number of threads running at once.
 */
class Semaphore
{
public:
  /**
   * \brief Create a Semaphore that limits number of concurrent things running
   * \param n Number of concurrent things running
   */
  explicit Semaphore(const int n);
  Semaphore(const Semaphore& rhs) = delete;
  Semaphore(Semaphore&& rhs) = delete;
  Semaphore& operator=(const Semaphore& rhs) = delete;
  Semaphore& operator=(Semaphore&& rhs) = delete;
  void set_limit(int limit);
  size_t limit();
  /**
   * \brief Notify something that's waiting so it can run
   */
  void notify();
  /**
   * \brief Wait until allowed to run
   */
  void wait();

private:
  /**
   * \brief Mutex for parallel access
   */
  std::mutex mutex_;
  /**
   * \brief Condition variable to use for checking count
   */
  std::condition_variable cv_;
  /**
   * \brief Variable to keep count of threads in use
   */
  int used_;
  /**
   * \brief Limit for number of threads
   */
  int limit_;
};
/**
 * \brief Indicates a section of code that is limited to a certain number of threads running at
 * once.
 */
class CriticalSection
{
  /**
   * \brief Semaphore that this keeps track of access for
   */
  Semaphore& s_;

public:
  /**
   * \brief Constructor
   * \param ss Semaphore to wait on
   */
  explicit CriticalSection(Semaphore& ss);
  CriticalSection(const CriticalSection& rhs) = delete;
  CriticalSection(CriticalSection&& rhs) = delete;
  CriticalSection& operator=(const CriticalSection& rhs) = delete;
  CriticalSection& operator=(CriticalSection&& rhs) = delete;
  ~CriticalSection() noexcept;
};
/**
 * \brief Semaphore used to limit how many things run at once
 */
extern Semaphore task_limiter;
}
template <typename T, typename F>
void do_for_each(T& for_list, F fct)
{
  std::for_each(
#if !defined(__APPLE__) || !defined(__clang__)
    // apple clang doesn't support this?
    std::execution::seq,
#endif
    for_list.begin(),
    for_list.end(),
    fct
  );
}
template <typename T, typename F>
void do_par_each(T& for_list, F fct)
{
#ifdef USE_FUTURES
  // HACK: std::execution::par isn't spawning threads
  // do all calls that should be parallel through this and then figure out the solution in one place
  // assume _Tp must be the return type for _UnaryOperation if used as init value
  using namespace parallel;
  // using _ForwardIterator = decltype(container.begin());
  std::list<std::packaged_task<void()>> tasks{};
  std::list<std::future<void>> results{};
  std::list<std::thread> threads{};
  // using binary_op = decltype(__binary_op);
  // using unary_op = decltype(__unary_op);
  for (const auto& v : for_list)
  {
    tasks.emplace_back([&]() { return fct(v); });
    results.push_back(tasks.back().get_future());
  }
  mutex m{};
  const size_t num_threads = std::thread::hardware_concurrency();
  // const size_t num_threads = 2;
  for (size_t i = 0; i < num_threads; ++i)
  {
    // stop making threads if everything is done
    if (tasks.empty())
    {
      break;
    }
    threads.emplace_back([&]() {
#ifdef DEBUG_PARALLEL
      // get once since reference will change value
      const auto n = i;
      size_t count{0};
#endif
      while (!tasks.empty())
      {
        std::packaged_task<void()> t;
        {
          std::unique_lock lk(m);
          if (tasks.empty())
          {
            break;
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
  for (auto& t : threads)
  {
    t.join();
  }
  while (0 < results.size())
  {
    auto f = std::move(results.front());
    results.pop_front();
    // no output, but make sure future is done
    f.get();
  }
#else
  std::for_each(
#if !defined(__APPLE__) || !defined(__clang__)
    // apple clang doesn't support this?
    std::execution::par_unseq,
#endif
    for_list.begin(),
    for_list.end(),
    fct
  );
#endif
}
///////////////////////////////////////////////////////////////
// mangled version of std::transform_reduce() that calls .begin() and .end()
template <typename _ForwardIteratorSource, class _Tp, class _BinaryOperation, class _UnaryOperation>
_Tp do_transform_reduce(
  const _ForwardIteratorSource& container,
  _Tp __init,
  _BinaryOperation __binary_op,
  _UnaryOperation __unary_op
)
{
#ifdef USE_FUTURES
  // HACK: std::execution::par isn't spawning threads
  // do all calls that should be parallel through this and then figure out the solution in one place
  // assume _Tp must be the return type for _UnaryOperation if used as init value
  using namespace parallel;
  // using _ForwardIterator = decltype(container.begin());
  std::list<std::packaged_task<_Tp()>> tasks{};
  std::list<std::future<_Tp>> results{};
  std::list<std::thread> threads{};
  // using binary_op = decltype(__binary_op);
  // using unary_op = decltype(__unary_op);
  for (const auto& v : container)
  {
    tasks.emplace_back([&]() { return __unary_op(v); });
    results.push_back(std::move(tasks.back().get_future()));
  }
  mutex m{};
  const size_t num_threads = std::thread::hardware_concurrency();
  // const size_t num_threads = 2;
  for (size_t i = 0; i < num_threads; ++i)
  {
    // stop making threads if everything is done
    if (tasks.empty())
    {
      break;
    }
    threads.emplace_back([&]() {
#ifdef DEBUG_PARALLEL
      // get once since reference will change value
      const auto n = i;
      size_t count{0};
#endif
      while (!tasks.empty())
      {
        std::packaged_task<_Tp()> t;
        {
          std::unique_lock lk(m);
          if (tasks.empty())
          {
            break;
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
  for (auto& t : threads)
  {
    t.join();
  }
  _Tp result = __init;
  while (0 < results.size())
  {
    auto f = std::move(results.front());
    results.pop_front();
    _Tp r = f.get();
    result = __binary_op(result, r);
  }
  return result;
#else
  // to help compiler determine type
  using _ForwardIterator = decltype(container.begin());
  return std::transform_reduce(
#if !defined(__APPLE__) || !defined(__clang__)
    // apple clang doesn't support this?
    std::execution::par_unseq,
#endif
    static_cast<_ForwardIterator>(container.begin()),
    static_cast<_ForwardIterator>(container.end()),
    __init,
    __binary_op,
    __unary_op
  );
#endif
}
///////////////////////////////////////////////////////////////
// mangled version of std::transform_reduce() that calls .begin() and .end()
// template <typename _ForwardIteratorSource, typename _ForwardIteratorSink, class _UnaryOperation>
// void do_transform(
//   const _ForwardIteratorSource& container,
//   _ForwardIteratorSink ret,
//   _UnaryOperation __unary_op
// )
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
  // template <class V, class Iterator>
  //  apply(Iterator& __from) noexcept
  template <class _Tp, class _ForwardIteratorSource, class __OutputIterator, class _UnaryOperation>
  __OutputIterator do_transform(
    _ForwardIteratorSource __from,
    __OutputIterator __result,
    _UnaryOperation __op
  )
  {
    using _ForwardIterator = decltype(__from.begin());
    using V = _ForwardIterator::value_type;
    std::list<std::future<void>> results{};
    {
      {
        for (const V& v : __from)
        {
          std::packaged_task<void()> t{[&](auto& cur, auto& value) {
            return [&]() { cur = std::move(__op(value)); };
          }(*__result, v)};
          results.push_back(t.get_future());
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
    while (0 < results.size())
    {
      auto f = std::move(results.front());
      results.pop_front();
      // already copied
      f.get();
    }
    return __result;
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
template <class _Tp, class _ForwardIteratorSource, class __OutputIterator, class _UnaryOperation>
__OutputIterator do_transform(
  _ForwardIteratorSource __from,
  __OutputIterator __result,
  _UnaryOperation __op
)
{
  // using _Tp = decltype(*__result);
  // to help compiler determine type
#ifdef USE_FUTURES
  // HACK: std::execution::par isn't spawning threads
  // do all calls that should be parallel through this and then figure out the solution in one
  // place assume _Tp must be the return type for _UnaryOperation if used as init value
  using namespace parallel;
  return ThreadPool::instance().do_transform<_Tp>(__from, __result, __op);
#else
  using _ForwardIterator = decltype(__from.begin());
  return std::transform(
#if !defined(__APPLE__) || !defined(__clang__)
    // apple clang doesn't support this?
    std::execution::par_unseq,
#endif
    static_cast<_ForwardIterator>(__from.begin()),
    static_cast<_ForwardIterator>(__from.end()),
    static_cast<__OutputIterator>(__result),
    static_cast<_UnaryOperation>(__op)
  );
#endif
}
template <typename M, class F>
const M merge_maps_generic(const M& lhs, const M& rhs, F f)
{
  using value_type = typename M::value_type;
  using key_type = typename M::key_type;
  using mapped_type = typename M::mapped_type;
  std::function<mapped_type(const mapped_type&, const mapped_type&)> fct_merge = f;
  M out{};
  auto it_lhs = lhs.begin();
  auto it_rhs = rhs.begin();
  auto end_lhs = lhs.end();
  auto end_rhs = rhs.end();
  while (true)
  {
    if (end_lhs == it_lhs)
    {
      while (end_rhs != it_rhs)
      {
        out.emplace(*it_rhs);
        ++it_rhs;
      }
      break;
    }
    if (end_rhs == it_rhs)
    {
      while (end_lhs != it_lhs)
      {
        out.emplace(*it_lhs);
        ++it_lhs;
      }
      break;
    }
    // at end of neither so pick lower value
    const value_type& pair0 = *it_lhs;
    const value_type& pair1 = *it_rhs;
    const key_type& k0 = pair0.first;
    const key_type& k1 = pair1.first;
    const mapped_type& m0 = pair0.second;
    const mapped_type& m1 = pair1.second;
    if (k0 < k1)
    {
      out.emplace(pair0);
      ++it_lhs;
    }
    else if (k0 > k1)
    {
      out.emplace(pair1);
      ++it_rhs;
    }
    else
    {
      assert(k0 == k1);
      const mapped_type merged = fct_merge(m0, m1);
      out.emplace(pair<const key_type, const mapped_type>(k0, merged));
      ++it_lhs;
      ++it_rhs;
    }
  }
  return out;
}
}
#endif
