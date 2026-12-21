// A C++ program that uses the libc++ of the runtime directory (LIBCXX=1): strings, containers, streams,
// formatting, exceptions, RTTI, threads and files. It prints one line per check and the exit code is the
// number of failed checks.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <typeinfo>
#include <unordered_map>
#include <vector>

static int failed;

static void check(const char* name, bool ok) {
  std::cout << (ok ? "ok   " : "FAIL ") << name << "\n";
  if (!ok)
    failed++;
}

struct Base {
  virtual ~Base() {}
  virtual int id() const { return 1; }
};
struct Derived : Base {
  int id() const override { return 2; }
};

struct MyError : std::runtime_error {
  using std::runtime_error::runtime_error;
};
static int destroyed;
struct Guard {
  ~Guard() { destroyed++; }
};

// Throws from the bottom of a chain of frames that own objects.
static int deep(int n) {
  Guard g;
  if (n == 0)
    throw MyError("deep");
  return deep(n - 1) + 1;
}

int main() {
  std::string s = "hello";
  s += ", world";
  check("string", s == "hello, world" && s.find("world") == 7);

  std::vector<int> v = {5, 3, 9, 1, 7};
  std::sort(v.begin(), v.end());
  check("vector sort", v == std::vector<int>({1, 3, 5, 7, 9}));

  std::map<std::string, int> m;
  m["a"] = 1;
  m["b"] = 2;
  std::unordered_map<int, std::string> um{{1, "x"}, {2, "y"}};
  check("map", m.size() == 2 && m.at("b") == 2 && um[2] == "y");

  std::ostringstream os;
  os << 42 << ' ' << 3.5 << ' ' << std::hex << 255 << ' ' << std::string("s");
  check("ostringstream", os.str() == "42 3.5 ff s");

  std::istringstream is("17 2.25 word");
  int i;
  double d;
  std::string w;
  is >> i >> d >> w;
  check("istringstream", i == 17 && d == 2.25 && w == "word");

  check("to_string", std::to_string(-12345) == "-12345" && std::to_string(1.5).compare(0, 3, "1.5") == 0);
  check("stoi/stod", std::stoi("  123x") == 123 && std::stod("2.5e2") == 250.0);

  bool caught = false;
  try {
    throw std::runtime_error("boom");
  } catch (const std::exception& e) {
    caught = std::string(e.what()) == "boom";
  }
  check("exception", caught);

  caught = false;
  try {
    (void)std::vector<int>().at(3);
  } catch (const std::out_of_range&) {
    caught = true;
  }
  check("out_of_range", caught);

  caught = false;
  try {
    deep(5);
  } catch (const std::exception& e) { // a base class of MyError
    caught = std::string(e.what()) == "deep";
  }
  check("throw across frames, catch by base", caught && destroyed == 6);

  caught = false;
  try {
    try {
      throw MyError("inner");
    } catch (const std::runtime_error&) {
      throw; // rethrow
    }
  } catch (const MyError& e) {
    caught = std::string(e.what()) == "inner";
  }
  check("rethrow", caught);

  std::unique_ptr<Base> b(new Derived);
  check("rtti", b->id() == 2 && dynamic_cast<Derived*>(b.get()) && typeid(Derived) == typeid(Derived));

  std::function<int(int)> f = [](int x) { return x * 3; };
  auto sp = std::make_shared<int>(7);
  auto sp2 = sp;
  check("function, shared_ptr", f(4) == 12 && sp.use_count() == 2);

  std::mutex mu;
  std::condition_variable cv;
  bool ready = false;
  std::atomic<int> sum{0};
  std::thread t([&] {
    for (int k = 0; k < 100; k++)
      sum += k;
    std::lock_guard<std::mutex> lk(mu);
    ready = true;
    cv.notify_one();
  });
  {
    std::unique_lock<std::mutex> lk(mu);
    cv.wait(lk, [&] { return ready; });
  }
  t.join();
  check("thread", sum == 4950);

  auto t0 = std::chrono::steady_clock::now();
  std::this_thread::sleep_for(std::chrono::milliseconds(2));
  check("chrono", std::chrono::steady_clock::now() >= t0);

  std::string path = std::filesystem::temp_directory_path().string() + "/libcxx-selftest.txt";
  {
    std::ofstream out(path);
    out << "line1\nline2\n";
  }
  std::ifstream in(path);
  std::string l1, l2;
  std::getline(in, l1);
  std::getline(in, l2);
  check("fstream", l1 == "line1" && l2 == "line2" && std::filesystem::file_size(path) == 12);
  check("filesystem", std::filesystem::exists(path) && std::filesystem::remove(path) && !std::filesystem::exists(path));

  std::regex re("([a-z]+)([0-9]+)");
  std::smatch sm;
  std::string subject = "abc123";
  check("regex", std::regex_match(subject, sm, re) && sm[2] == "123");

  std::mt19937 gen(5);
  std::random_device rd;
  (void)rd();
  check("random", gen() == 953453411u);

  std::wstring ws = L"wide";
  ws += L"r";
  std::wostringstream wos;
  wos << ws << L' ' << 7;
  check("wstring", wos.str() == L"wider 7");

  std::cout << "libcxx: done, " << failed << " failed" << std::endl;
  return failed;
}
