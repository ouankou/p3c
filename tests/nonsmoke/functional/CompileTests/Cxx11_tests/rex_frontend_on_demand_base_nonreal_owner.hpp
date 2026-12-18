#pragma GCC system_header

namespace rex_base {
  template <class T> struct storage {
    T value;
  };
  template <class T> using storage_base = storage<T>;
  template <class T> struct allocator : storage_base<T> {};
} // namespace rex_base

namespace rex_list {
  template <class T, class A = rex_base::allocator<T>> struct list {
    A alloc;
  };
} // namespace rex_list
