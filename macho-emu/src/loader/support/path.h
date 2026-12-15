#pragma once
#include <string>

std::string abspath(const std::string& p); // like Python's os.path.abspath
std::string dirnameOf(const std::string& p);

// The absolute path of the running loader ("" when unknown): /proc/self/exe on Linux,
// _NSGetExecutablePath on macOS.
std::string selfExePath();
std::string joinPath(const std::string& a, const std::string& b);
