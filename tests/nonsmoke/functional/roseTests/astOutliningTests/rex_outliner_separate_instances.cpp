// Instances of templates for the classes, enumerations and lambdas of the
// functions around the regions, as with the standard containers. Every file
// must keep only the instances for its own local types.

#include <cstdio>

template <typename T, typename U> constexpr bool rex_is_same = false;
template <typename T> constexpr bool rex_is_same<T, T> = true;
template <typename T, int N> constexpr int rex_size = N;
template <typename T, int N> constexpr int rex_size<T[N], 0> = N;

template <typename T> struct rex_node {
  T rex_value;
  rex_node *rex_next;
};

template <typename T> struct rex_cursor {
  typedef T rex_type;
  rex_node<T> *rex_at;
  T &operator*() const { return rex_at->rex_value; }
  T *operator->() const { return &rex_at->rex_value; }
  rex_cursor &operator++() {
    rex_at = rex_at->rex_next;
    return *this;
  }
  friend bool operator!=(const rex_cursor &rex_a, const rex_cursor &rex_b) {
    return rex_a.rex_at != rex_b.rex_at;
  }
};

template <typename T> class rex_list {
  rex_node<T> *rex_first = nullptr;

public:
  typedef rex_cursor<T> rex_iterator;
  typedef typename rex_iterator::rex_type rex_value;
  rex_list() = default;
  rex_list(const rex_list &) = delete;
  ~rex_list() {
    while (rex_first != nullptr) {
      rex_node<T> *rex_next = rex_first->rex_next;
      delete rex_first;
      rex_first = rex_next;
    }
  }
  void rex_add(const T &rex_value) {
    rex_first = new rex_node<T>{rex_value, rex_first};
  }
  rex_iterator begin() const { return {rex_first}; }
  rex_iterator end() const { return {nullptr}; }
  template <typename Result, typename Combine>
  Result rex_reduce(Result rex_result, Combine rex_combine) const {
    for (const T &rex_value : *this)
      rex_result = rex_combine(rex_result, rex_value);
    return rex_result;
  }
  template <typename U> struct rex_other {
    typedef rex_list<U> rex_type;
    static constexpr bool rex_same = rex_is_same<T, U>;
  };
};

template <typename T> struct rex_call;
template <typename R, typename... Arguments> struct rex_call<R(Arguments...)> {
  struct rex_base {
    virtual ~rex_base() {}
    virtual R rex_run(Arguments... rex_arguments) = 0;
  };
  template <typename F> struct rex_holder : rex_base {
    F rex_function;
    rex_holder(F rex_f) : rex_function(rex_f) {}
    R rex_run(Arguments... rex_arguments) override {
      return rex_function(rex_arguments...);
    }
  };
  rex_base *rex_held;
  template <typename F>
  rex_call(F rex_f) : rex_held(new rex_holder<F>(rex_f)) {}
  rex_call(const rex_call &) = delete;
  ~rex_call() { delete rex_held; }
  R operator()(Arguments... rex_arguments) const {
    return rex_held->rex_run(rex_arguments...);
  }
};

template <typename T, typename Less>
T rex_least(const T *rex_a, Less rex_less) {
  T rex_result = rex_a[0];
  for (int rex_i = 1; rex_i < 3; ++rex_i)
    if (rex_less(rex_a[rex_i], rex_result))
      rex_result = rex_a[rex_i];
  return rex_result;
}

int rex_classes(int rex_n) {
  struct rex_item {
    int rex_number;
    bool operator<(const rex_item &rex_o) const {
      return rex_number < rex_o.rex_number;
    }
  };
  int rex_sum = 0;
#pragma rose_outline
  {
    rex_list<rex_item> rex_items;
    rex_items.rex_add({rex_n});
    rex_items.rex_add({rex_n + 1});
    for (const rex_item &rex_i : rex_items)
      rex_sum += rex_i.rex_number;
    for (rex_list<rex_item>::rex_iterator rex_i = rex_items.begin();
         rex_i != rex_items.end(); ++rex_i)
      rex_sum += rex_i->rex_number;
    if (rex_list<rex_item>::rex_other<rex_item>::rex_same)
      rex_sum += rex_size<rex_item[4], 0>;
  }
  return rex_sum;
}

int rex_lambdas(int rex_n) {
  int rex_sum = 0;
#pragma rose_outline
  {
    int rex_a[3] = {rex_n + 2, rex_n, rex_n + 1};
    rex_sum +=
        rex_least(rex_a, [](int rex_x, int rex_y) { return rex_x < rex_y; });
    rex_call<int(int)> rex_twice = [](int rex_x) { return 2 * rex_x; };
    rex_list<int> rex_numbers;
    rex_numbers.rex_add(rex_n);
    rex_sum +=
        rex_twice(rex_n) + rex_numbers.rex_reduce(1, [](int rex_x, int rex_y) {
          return rex_x + rex_y;
        });
  }
  return rex_sum;
}

// This function stays in its file, with other local types of the same name.
int rex_others(int rex_n) {
  struct rex_item {
    long rex_number;
  };
  enum class rex_kind { rex_even, rex_odd };
  rex_list<rex_item> rex_items;
  rex_items.rex_add({rex_n});
  rex_list<rex_kind> rex_kinds;
  rex_kinds.rex_add(rex_n % 2 == 0 ? rex_kind::rex_even : rex_kind::rex_odd);
  rex_call<long(const rex_item &)> rex_get = [](const rex_item &rex_i) {
    return rex_i.rex_number;
  };
  long rex_sum =
      rex_items.rex_reduce(0L, [&](long rex_x, const rex_item &rex_i) {
        return rex_x + rex_get(rex_i);
      });
  for (rex_kind rex_k : rex_kinds)
    rex_sum += rex_k == rex_kind::rex_odd ? 10 : 20;
  if (rex_list<rex_item>::rex_other<rex_item>::rex_same)
    rex_sum += rex_size<rex_item[4], 0>;
  return (int)rex_sum;
}

int main() {
  int rex_classes_sum = rex_classes(3);
  int rex_lambdas_sum = rex_lambdas(3);
  int rex_others_sum = rex_others(3);
  printf("%d %d %d\n", rex_classes_sum, rex_lambdas_sum, rex_others_sum);
  return rex_classes_sum == 18 && rex_lambdas_sum == 13 && rex_others_sum == 17
             ? 0
             : 1;
}
