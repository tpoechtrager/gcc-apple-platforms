#include <string>
#include <vector>
int main() { std::vector<std::string> v{"alpha", "beta"}; v.push_back(v[0]+v[1]); return v.at(2) == "alphabeta" ? 0 : 1; }
