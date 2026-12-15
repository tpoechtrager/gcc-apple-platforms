// Threads with the C++ library: std::thread, std::mutex, std::condition_variable, std::atomic and thread_local
// with several threads. The output does not depend on the schedule.
#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

static std::mutex m;
static long counter;
static std::atomic<long> acounter;
static thread_local int tl = 10;
static thread_local std::vector<int> tlv;
static std::atomic<int> tl_errors;

int main()
{
  const int N = 4, ROUNDS = 5000;
  std::vector<std::thread> ts;
  for (int i = 0; i < N; i++)
    ts.emplace_back([&, i] {
      for (int r = 0; r < ROUNDS; r++)
        {
          { std::lock_guard<std::mutex> g(m); counter++; }
          long old = acounter.load();
          while (!acounter.compare_exchange_weak(old, old + 1)) { }
          tl++;
          if (r % 500 == 0) std::this_thread::yield();
        }
      tlv.assign(100, i);
      std::this_thread::yield();
      if (tl != 10 + ROUNDS || tlv.size() != 100 || tlv[99] != i) tl_errors++;
    });
  for (auto &t : ts) t.join();
  std::printf("counter %ld atomic %ld tl %d errors %d\n", counter, acounter.load(), tl, tl_errors.load());

  // producer and consumer
  std::mutex qm;
  std::condition_variable cv;
  std::queue<int> q;
  bool done = false;
  long sum = 0;
  std::thread cons([&] {
    std::unique_lock<std::mutex> l(qm);
    for (;;)
      {
        cv.wait(l, [&] { return !q.empty() || done; });
        while (!q.empty()) { sum += q.front(); q.pop(); }
        if (done) break;
      }
  });
  std::thread prod([&] {
    for (int i = 1; i <= 300; i++)
      {
        { std::lock_guard<std::mutex> l(qm); q.push(i); }
        cv.notify_one();
      }
    { std::lock_guard<std::mutex> l(qm); done = true; }
    cv.notify_all();
  });
  prod.join();
  cons.join();
  std::printf("sum %ld\n", sum);

  // recursive mutex, try_lock, exception from a thread function caught inside
  std::recursive_mutex rm;
  int depth = 0;
  std::thread rt([&] {
    try {
      std::lock_guard<std::recursive_mutex> a(rm);
      std::lock_guard<std::recursive_mutex> b(rm);
      depth = 2;
      throw 7;
    } catch (int v) { depth += v; }
  });
  rt.join();
  std::printf("recursive %d try_lock %d\n", depth, (int) m.try_lock());
  return counter == N * ROUNDS && acounter == N * ROUNDS && tl == 10 && !tl_errors && sum == 300 * 301 / 2 && depth == 9 ? 0 : 1;
}
