namespace outer {
enum class Color { red = 1, green = red + 1 };
enum Size { small = 1, large = small + 1 };
struct Box {
  enum class Kind { open = 2 };
  Kind kind = Kind::open;
};
// Only the names of the enumerators are accessible.
class Hidden {
  enum class Level { low = 3 };

public:
  using enum Level;
};
} // namespace outer

enum class Shade { dark };

int main() {
  int outer = 1;
  return (int)outer::Color::green + outer::large - (int)outer::Box::Kind::open -
         (int)Shade::dark - (int)outer::Color::red - outer +
         (int)outer::Hidden::low - 3;
}
