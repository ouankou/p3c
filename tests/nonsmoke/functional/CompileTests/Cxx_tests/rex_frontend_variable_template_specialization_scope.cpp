// An explicit specialization of a variable template stays where the source
// writes it: in the template's namespace, or in an enclosing namespace with
// a qualified name, also for a static data member template of a class.

namespace N {
template <class T> int value = 0;
template <> int value<char> = 1;

namespace M {
template <class T> T scaled = T();
}

struct Outer {
  template <class T> static const int member = 2;
  struct Inner {
    template <class T> static const int nested = 3;
  };
};
} // namespace N

template <> int N::value<int> = 4;
template <> double N::M::scaled<double> = 5.5;

namespace N {
template <> int value<long> = 6;
}

struct Local {
  template <class T> static const int member = 0;
};

template <> const int Local::member<int> = 7;
template <> const int N::Outer::member<int> = 8;
template <> const int N::Outer::Inner::nested<int> = 9;

template <class T> T global = T(10);
template <> int global<int> = 11;

int main() {
  return N::value<char> + N::value<int> +
         static_cast<int>(N::M::scaled<double>) + N::value<long> +
         N::value<short> + Local::member<int> + N::Outer::member<int> +
         N::Outer::member<char> + N::Outer::Inner::nested<int> +
         N::Outer::Inner::nested<char> + global<int> + global<long> - 66;
}
