/* SPDX-License-Identifier: AGPL-3.0-or-later */
#include "Semaphore.h"
#include "../log/Log.h"
namespace fs::parallel
{
// // HACK: assume using half the CPUs probably means that faster cores are being used?
// constexpr MathSize PCT_CPU = 0.5;
Semaphore task_limiter{static_cast<int>(std::thread::hardware_concurrency())};
Semaphore::Semaphore(const int n) : used_{0}, limit_{n} { }
void Semaphore::set_limit(int limit)
{
  logging::debug("Changing Semaphore limit from {:d} to {:d}", limit_, limit);
  // NOTE: won't drop threads if set lower but won't give out more until below limit
  limit_ = limit;
}
size_t Semaphore::limit() { return static_cast<size_t>(limit_); }
void Semaphore::notify()
{
  std::unique_lock<std::mutex> l(mutex_);
  --used_;
  cv_.notify_one();
}
void Semaphore::wait()
{
  std::unique_lock<std::mutex> l(mutex_);
  cv_.wait(l, [this] { return used_ <= limit_; });
  ++used_;
}
CriticalSection::CriticalSection(Semaphore& ss) : s_{ss} { s_.wait(); }
CriticalSection::~CriticalSection() noexcept
{
  try
  {
    s_.notify();
  }
  catch (const std::exception& ex)
  {
    exit(logging::fatal(ex));
  }
}
}   // namespace fs::parallel
