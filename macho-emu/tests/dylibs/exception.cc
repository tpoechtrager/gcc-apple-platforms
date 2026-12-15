#include <stdexcept>
int main() { try { throw std::runtime_error("failure"); } catch (const std::exception& e) { return e.what()[0] == 'f' ? 0 : 1; } return 2; }
