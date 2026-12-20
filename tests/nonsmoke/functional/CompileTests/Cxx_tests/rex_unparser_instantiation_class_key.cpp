template <class T> struct rex_box {
  T value;
};
template <class T> class rex_cell {
public:
  T value;
};
template <class T> union rex_either {
  T value;
  int other;
};
template <class T> class rex_mixed;
template <> struct rex_mixed<int> {
  int value;
};

struct rex_box<int> *rex_box_pointer;
class rex_cell<int> *rex_cell_pointer;
union rex_either<int> *rex_either_pointer;
struct rex_mixed<int> *rex_mixed_pointer;

int main() {
  struct rex_box<int> box = {1};
  rex_box_pointer = &box;
  return rex_box_pointer->value - 1;
}
