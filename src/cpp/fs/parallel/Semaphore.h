/* SPDX-License-Identifier: AGPL-3.0-or-later */
#ifndef FS_PARALLEL_SEMAPHORE_H
#define FS_PARALLEL_SEMAPHORE_H
#include <condition_variable>
#include <mutex>
namespace fs::parallel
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
}   // namespace fs::parallel
#endif
