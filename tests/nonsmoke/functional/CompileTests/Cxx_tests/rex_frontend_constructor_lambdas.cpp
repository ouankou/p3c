// Lambda expressions in the initializers of a constructor.
struct base {
  int number;
  base(int n) : number(n) {}
};
struct derived : base {
  int member;
  int constant = [](int a) { return a; }(4);
  int (*function)(int);
  derived(int a)
      : base([&] { return a + 1; }()), member([this] { return number * 2; }()),
        function([](int b) { return b + 1; }) {}
  derived() : derived([](auto x) { return x; }(1)) {}
  derived(const char *);
};
derived::derived(const char *text)
    : base([text] { return text[0] - 'a'; }()), member([] {
        struct local {
          int value = 3;
        } l;
        return l.value;
      }()),
      function(nullptr) {}

template <typename T> struct outer {
  struct inner {
    T value;
    template <typename U>
    inner(U u)
        : value([u](T t) {
            struct local {
              T first;
              U second;
            };
            local l{t, u};
            return l.first + l.second;
          }(1)) {}
  };
  inner i;
  outer(T t) try : i([=] { return t; }()) {
  } catch (...) {
    throw;
  }
};

int main() {
  struct in_function {
    int value;
    in_function() : value([] { return 5; }()) {}
  } local;
  derived number, text("c");
  outer<long> object(6);
  int numbers = number.number + number.member + number.constant +
                number.function(7);
  int texts = text.number + text.member;
  return numbers + texts + local.value + int(object.i.value) -
         (2 + 4 + 4 + 8 + 2 + 3 + 5 + 7);
}
