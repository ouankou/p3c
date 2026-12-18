#ifndef REX_UNPARSER_CV_QUALIFIED_ENUM_TYPE_HPP
#define REX_UNPARSER_CV_QUALIFIED_ENUM_TYPE_HPP

namespace rex_enum {
inline namespace v2 {
enum class Mode : unsigned char { breadth = 0, depth = 1 };

template <class T> class Executor {
public:
  explicit Executor(bool depth) : mode(depth ? Mode::depth : Mode::breadth) {}
  template <Mode M> int run() const { return M == Mode::depth ? 1 : 2; }
  int go() const {
    return mode == Mode::depth ? run<Mode::depth>() : run<Mode::breadth>();
  }
  const Mode mode;
};
} // namespace v2
} // namespace rex_enum

#endif
