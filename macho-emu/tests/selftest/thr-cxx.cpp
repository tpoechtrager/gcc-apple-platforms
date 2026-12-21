// libc++ with threads (LIBCXX=1): std::thread, std::mutex and std::condition_variable as a producer and consumers,
// exceptions thrown and caught in several threads at once, function-local statics and thread_local objects with
// destructors used from many threads. The exit code is the number of failed checks.
#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

static int failed;

static void check(const char* name, bool ok) {
  std::printf("%s %s\n", ok ? "ok  " : "FAIL", name);
  if (!ok)
    failed++;
}

static void producer_consumer() {
  std::mutex m;
  std::condition_variable cv, cv_space;
  std::queue<int> q;
  bool done = false;
  std::atomic<long> sum{0};
  std::atomic<int> got{0};
  const int items = 4000, consumers = 4;
  std::vector<std::thread> cs;

  for (int i = 0; i < consumers; i++)
    cs.emplace_back([&] {
      for (;;) {
        int v;
        {
          std::unique_lock<std::mutex> l(m);
          cv.wait(l, [&] { return !q.empty() || done; });
          if (q.empty())
            return;
          v = q.front();
          q.pop();
        }
        cv_space.notify_one();
        sum += v;
        got++;
      }
    });

  std::thread p([&] {
    for (int i = 1; i <= items; i++) {
      std::unique_lock<std::mutex> l(m);
      cv_space.wait(l, [&] { return q.size() < 16; });
      q.push(i);
      cv.notify_one();
    }

    std::lock_guard<std::mutex> l(m);
    done = true;
    cv.notify_all();
  });

  p.join();
  for (auto& c : cs)
    c.join();
  check("producer and consumers", got == items && sum == (long)items * (items + 1) / 2);
}

struct Err : std::runtime_error {
  int code;
  Err(const std::string& s, int c) : std::runtime_error(s), code(c) {}
};

static void deep(int n, int id) {
  if (n == 0)
    throw Err("deep " + std::to_string(id), id);
  try {
    deep(n - 1, id);
  } catch (const Err& e) {
    if (n % 5 == 0)
      throw;
    throw Err(e.what(), e.code);
  }
}

static void exceptions_in_threads() {
  const int nt = 8, rounds = 300;
  std::atomic<int> caught{0}, wrong{0};
  std::atomic<bool> go{false};
  std::vector<std::thread> ts;

  for (int t = 0; t < nt; t++)
    ts.emplace_back([&, t] {
      while (!go)
        ;
      for (int i = 0; i < rounds; i++) {
        try {
          deep(10 + t, t);
          wrong++;
        } catch (const Err& e) {
          if (e.code == t && std::string(e.what()) == "deep " + std::to_string(t))
            caught++;
          else
            wrong++;
        } catch (...) {
          wrong++;
        }
      }
    });

  go = true;
  for (auto& t : ts)
    t.join();
  check("exceptions in 8 threads", caught == nt * rounds && wrong == 0);
}

static std::atomic<int> inits{0};
struct Slow {
  int v;
  Slow() : v(42) {
    inits++;
    std::this_thread::yield();
  }
};

static Slow& instance() {
  static Slow s; // initialized once, the other threads wait for it
  return s;
}

static std::atomic<int> tl_made{0}, tl_gone{0};
struct Tl {
  int v;
  Tl() : v(7) { tl_made++; }
  ~Tl() { tl_gone++; }
};

static void statics_and_thread_locals() {
  const int nt = 16;
  std::atomic<int> bad{0};
  std::atomic<bool> go{false};
  std::vector<std::thread> ts;

  for (int t = 0; t < nt; t++)
    ts.emplace_back([&] {
      while (!go)
        ;
      if (instance().v != 42)
        bad++;
      thread_local Tl tl;
      if (tl.v != 7)
        bad++;
    });

  go = true;
  for (auto& t : ts)
    t.join();
  check("function-local static initialized once", inits == 1 && bad == 0);
  check("thread_local destructors ran", tl_made == nt && tl_gone == nt);
}

int main() {
  producer_consumer();
  exceptions_in_threads();
  statics_and_thread_locals();
  return failed;
}
