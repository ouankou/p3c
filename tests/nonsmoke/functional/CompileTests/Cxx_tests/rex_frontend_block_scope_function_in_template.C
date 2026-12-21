// A block-scope function declaration names a function of the enclosing
// namespace, in a template and in each of its instantiations.
void rex_block_target(void);

template <class T> struct rex_block_owner {
  void call(void (*callback)(void)) {
    void rex_block_target(void);
    rex_block_target();
    callback();
  }
};

template <class T> T rex_block_value(T value) {
  void rex_block_target(void);
  rex_block_target();
  return value;
}

void rex_block_target(void) {}

int main() {
  rex_block_owner<int> owner;
  owner.call(rex_block_target);
  return rex_block_value(0);
}
