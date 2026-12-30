// The types of a block's variables belong to a class around the block.

template <class T> struct Box {
  struct Guard {
    T held;
    T get() const { return held; }
  };
  T value;
  void put(T number) {
    Guard guard = {number};
#pragma rose_outline
    {
      value = guard.get();
    }
  }
};

static bool in_template() {
  Box<int> box = {0};
  box.put(5);
  return box.value == 5;
}

int main() { return in_template() ? 0 : 1; }
