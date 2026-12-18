// std::ostringstream derives from the `extern template` class
// std::basic_ostream<char>, which has a virtual base.  That base class is
// first reached while the derived specialization's bases are translated, and
// its members and bases must still be populated before the derived class's
// destructor epilogue is built against the whole base hierarchy.
#include <sstream>

int main() {
  std::ostringstream out;
  std::string text = out.str();
  return static_cast<int>(text.size());
}
