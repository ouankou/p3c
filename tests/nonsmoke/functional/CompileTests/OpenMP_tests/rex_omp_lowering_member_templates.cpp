// Outlined functions don't belong to the class of the region.  There the names
// of member templates need the keyword "template" or the name of the class.
template <typename T> struct rex_base {
  T shift = 3;
  template <typename U> U shifted(U x) const {
    return x + static_cast<U>(shift);
  }
};

template <int N> int rex_lift(int n) { return n + N; }

template <typename T, int N> struct rex_box : rex_base<T> {
  T values[N];
  rex_base<T> part;

  template <typename U> U scaled(U x) const {
    return x * static_cast<U>(values[1]);
  }
  template <typename U> static U twice(U x) { return 2 * x; }
  template <typename U> static constexpr U number = U(7);

  int members(int n) {
    int sum = 0;
#pragma omp parallel for num_threads(4) reduction(+ : sum)
    for (int i = 0; i < n; i++) {
      sum += this->template scaled<int>(i);
      sum += (*this).template scaled<int>(i) + scaled<int>(i);
      sum += rex_box::template scaled<int>(i);
      sum += this->template shifted<int>(i) + part.template shifted<int>(i);
      sum += twice<int>(i) + rex_box::twice<int>(i) + number<int>;
    }
    return sum;
  }

  int tasks(rex_box &object) {
    int first = 0;
    int second = 0;
#pragma omp parallel num_threads(4)
#pragma omp single
    {
#pragma omp task shared(first, object)
      first = object.template scaled<int>(10);
#pragma omp task shared(second, object) if (object.values[0] > 0)
      second = object.part.template shifted<int>(20);
#pragma omp taskwait
    }
    return first + second;
  }

  // The text of a macro stays only if its names don't change.
  int constants(int n) {
    int sum = 0;
#define REX_SEVEN rex_box<T, N>::template number<T>
#define REX_TWICE(x) twice<int>(x)
#pragma omp parallel num_threads(4) reduction(max : sum)
    {
      enum {
        seven = rex_box<T, N>::template number<T>,
        again = rex_box::template number<int>
      };
      sum = seven + again + rex_lift<REX_SEVEN>(n) + REX_TWICE(n);
    }
    return sum;
  }

  int lambdas(int n) {
    int sum = 0;
    auto add = [&](int value) {
#pragma omp parallel num_threads(4) reduction(+ : sum)
      sum += scaled<int>(value) + twice<int>(value) + number<int>;
    };
    add(n);
    return sum;
  }
};

// Qualifiers can be alias templates, and can name other classes.
namespace rex_space {
template <typename T> struct rex_part {
  struct item {
    int x;
  };
  T shift;
  template <typename U = int> U shifted(U x) const {
    return x + static_cast<U>(shift);
  }
  template <typename U = int> static int sized(int x) { return x + sizeof(U); }
};

template <typename T> using rex_alias = rex_part<T>;

struct rex_plain {
  template <typename U> U doubled(U x) const { return 2 * x; }
};

template <typename T> struct rex_user : rex_part<T>, rex_plain {
  rex_part<int> fixed;
  rex_plain plain;

  int qualifiers(int n) {
    int sum = 0;
    rex_part<int> known = fixed;
#pragma omp parallel num_threads(4) reduction(max : sum)
    sum = this->rex_alias<T>::template shifted<int>(n) +
          this->rex_part<T>::template shifted<int>(n) +
          fixed.rex_part<int>::template shifted<int>(n) +
          known.rex_part<int>::template shifted<int>(n) +
          plain.rex_plain::doubled<int>(n) + this->rex_plain::doubled<int>(n);
    return sum;
  }

  template <typename U = int> int scaled(int x) const { return x * sizeof(U); }
  template <typename U = int> static int counted(int x) { return -x; }
  template <typename U = int> static constexpr int number = 7;
  template <typename U = int> struct inner {
    U x;
  };

  // Empty lists of template arguments need the keyword, too.
  int defaults(int n) {
    int sum = 0;
#pragma omp parallel num_threads(4) reduction(max : sum)
    {
      inner<> value = {n};
      sum = scaled<>(n) + this->template scaled<>(n) + counted<>(n) +
            rex_user::counted<>(n) + number<> + value.x +
            fixed.rex_part<int>::template shifted<>(n) +
            this->rex_part<T>::template sized<>(n);
    }
    return sum;
  }

  int types(int n) {
    int sum = 0;
    rex_alias<T> part;
    part.shift = 2;
    auto add = [&] {
#pragma omp parallel num_threads(4) firstprivate(part) reduction(max : sum)
      {
        rex_alias<T> copy = part;
        typename rex_alias<T>::item item = {n};
        sum = copy.template shifted<int>(item.x);
      }
    };
    add();
    return sum;
  }
};
} // namespace rex_space

int main() {
  rex_box<int, 2> box;
  box.values[0] = 1;
  box.values[1] = 5;
  // The numbers from 0 to 9 add up to 45.
  if (box.members(10) != 20 * 45 + 2 * (45 + 30) + 4 * 45 + 70)
    return 1;
  if (box.tasks(box) != 50 + 23)
    return 2;
  rex_space::rex_user<int> user;
  user.shift = 3;
  user.fixed.shift = 4;
  if (user.qualifiers(10) != 2 * 13 + 2 * 14 + 2 * 20)
    return 4;
  const int size = sizeof(int);
  if (user.defaults(10) != 2 * 10 * size - 20 + 7 + 14 + 10 + size + 10)
    return 6;
  if (user.types(10) != 12)
    return 5;
  if (box.constants(10) != 7 + 7 + 17 + 20)
    return 7;
  return box.lambdas(10) % (50 + 20 + 7) == 0 ? 0 : 3;
}
