// Function templates call objects whose types are template parameters.  The
// inliner's cleanup asks whether a local is modified in such a template's
// body.  A dependent call has no signature yet: its arguments count as
// exposed, and so does the called object, whose call operator may modify it.
template <typename Body> void rex_apply(int rex_count, Body rex_body) {
  for (int rex_i = 0; rex_i < rex_count; ++rex_i)
    rex_body(rex_i);
}

struct rex_counter {
  int rex_count;
  int operator()() { return ++rex_count; }
};

// rex_saved keeps the counter's state from before rex_f() runs, so it must
// not be replaced by rex_f.
template <typename Function> int rex_run(Function rex_f) {
  Function rex_saved = rex_f;
  rex_f();
  return rex_saved();
}

// A member function that is declared behind its use returns the object.  The
// cleanup doesn't replace the constant of the namespace.
namespace rex_library {
static const int rex_limit = 4;

template <typename Key, typename Compare> struct rex_map {
  typedef Compare rex_compare;
  Compare rex_order;
  int rex_smaller(const Key &rex_a, const Key &rex_b) {
    if (rex_get_order()(rex_a, rex_b))
      return rex_limit;
    return 0;
  }
  rex_compare rex_get_order() const { return rex_order; }
};
} // namespace rex_library

struct rex_less {
  bool operator()(int rex_a, int rex_b) const { return rex_a < rex_b; }
};

static int rex_sum = 0;

int main() {
  rex_apply(4, [](int rex_i) { rex_sum += rex_i; });
  int (*rex_call)(rex_counter) = rex_run<rex_counter>;
  rex_counter rex_counter_object = {0};
  rex_library::rex_map<int, rex_less> rex_object;
  int rex_result = rex_object.rex_smaller(1, 2);
  return rex_sum == 6 && rex_call(rex_counter_object) == 1 &&
                 rex_result == rex_library::rex_limit
             ? 0
             : 1;
}
