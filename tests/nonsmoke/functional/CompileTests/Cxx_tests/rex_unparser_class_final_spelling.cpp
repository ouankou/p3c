// A class's `final` belongs to its class-head, so only its defining
// declaration writes it; a declaration without a body writes none.
struct rex_final_plain final {
  int value;
};

struct rex_final_forward;
struct rex_final_forward final {
  int value;
};
struct rex_final_forward;

template <class T> struct rex_final_template final {
  T value;
};

template <> struct rex_final_template<int> final {
  int value;
};

template <class T> struct rex_final_partial;
template <class T> struct rex_final_partial<T *> final {
  T *value;
};

struct rex_final_outer {
  struct rex_final_member final {
    int value;
  };
};

struct rex_final_open {
  int value;
};

int main() {
  rex_final_plain plain{1};
  rex_final_forward forward{2};
  rex_final_template<char> instance{3};
  rex_final_template<int> specialization{4};
  rex_final_partial<int *> partial{nullptr};
  rex_final_outer::rex_final_member member{5};
  rex_final_open open{6};
  return plain.value + forward.value + instance.value + specialization.value +
         member.value + open.value + (partial.value != nullptr);
}
