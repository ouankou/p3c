// Regions in members of class templates.  Outside of the class, the names of
// its member templates need the keyword "template", and the names of its
// members need the class.
template <typename T> struct rex_base {
  T shift = 3;
  template <typename U> U shifted(U x) const {
    return x + static_cast<U>(shift);
  }
};

template <int N> int rex_lift(int n) { return n + N; }

template <typename T> struct rex_box : rex_base<T> {
  T factor;
  rex_base<T> part;
  rex_base<long> fixed_part;
  explicit rex_box(T n) : factor(n) {}

  template <typename U> U scaled(U x) const {
    return x * static_cast<U>(factor);
  }
  template <typename U> static U twice(U x) { return 2 * x; }
  template <typename U> static constexpr U number = U(7);
  template <typename U> struct inner {
    U x;
  };

  int members(int n) {
    int sum = 0;
#pragma rose_outline
    {
      sum += this->template scaled<int>(n);
      sum += (*this).template scaled<int>(n);
      sum += scaled<int>(n);
      sum += rex_box::template scaled<int>(n);
      sum += this->template shifted<int>(n);
      sum += part.template shifted<int>(n);
      sum += fixed_part.shifted<int>(n);
    }
    return sum;
  }

  int statics(int n) {
    int sum = 0;
#pragma rose_outline
    {
      sum += twice<int>(n);
      sum += rex_box::twice<int>(n);
      sum += rex_box<T>::template twice<int>(n);
      sum += number<int>;
      sum += rex_box::template number<int>;
      inner<int> value = {n};
      typename rex_box::template inner<int> other = {1};
      sum += value.x + other.x;
    }
    return sum;
  }

  // The text of a macro stays only if its names don't change.
  int constants(int n) {
    int sum = 0;
#define REX_SEVEN rex_box<T>::template number<T>
#define REX_TWICE(x) twice<int>(x)
#pragma rose_outline
    {
      enum {
        seven = rex_box<T>::template number<T>,
        again = rex_box::template number<int>
      };
      sum = seven + again + rex_lift<REX_SEVEN>(n) + REX_TWICE(n);
    }
    return sum;
  }

  int objects(rex_box &object, int n);
  int lambdas(int n);
};

// The parameter has another name here.
template <typename V> int rex_box<V>::objects(rex_box<V> &object, int n) {
  int sum = 0;
  rex_box<V> *pointer = &object;
#pragma rose_outline
  {
    sum += object.template scaled<int>(n);
    sum += pointer->template scaled<int>(n);
    sum += pointer->part.template shifted<int>(n);
    sum += object.rex_box<V>::template scaled<int>(n);
  }
  return sum;
}

template <typename T> int rex_box<T>::lambdas(int n) {
  int sum = 0;
  auto add = [&](int value) {
#pragma rose_outline
    {
      sum += scaled<int>(value);
      sum += this->template shifted<int>(value);
      sum += twice<int>(value) + number<int>;
    }
  };
  add(n);
  return sum;
}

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
#pragma rose_outline
    {
      sum += this->rex_alias<T>::template shifted<int>(n);
      sum += this->rex_part<T>::template shifted<int>(n);
      sum += fixed.rex_part<int>::template shifted<int>(n);
      sum += known.rex_part<int>::template shifted<int>(n);
      sum += plain.rex_plain::doubled<int>(n);
      sum += this->rex_plain::doubled<int>(n);
    }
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
#pragma rose_outline
    {
      sum += scaled<>(n) + this->template scaled<>(n);
      sum += counted<>(n) + rex_user::counted<>(n) + number<>;
      sum += fixed.rex_part<int>::template shifted<>(n);
      sum += this->rex_part<T>::template sized<>(n);
      inner<> value = {n};
      sum += value.x;
    }
    return sum;
  }

  int types(int n) {
    int sum = 0;
    rex_alias<T> part;
    part.shift = 2;
    auto add = [&] {
#pragma rose_outline
      {
        rex_alias<T> copy = part;
        typename rex_alias<T>::item item = {n};
        sum += copy.template shifted<int>(item.x);
      }
    };
    add();
    return sum;
  }
};
} // namespace rex_space

int main() {
  rex_box<int> box(5);
  rex_box<int> object(2);
  if (box.members(10) != 4 * 50 + 3 * 13)
    return 1;
  if (box.statics(10) != 3 * 20 + 2 * 7 + 11)
    return 2;
  if (box.objects(object, 10) != 20 + 20 + 13 + 20)
    return 3;
  if (box.lambdas(10) != 50 + 13 + 20 + 7)
    return 4;
  if (box.constants(10) != 7 + 7 + 17 + 20)
    return 8;
  rex_space::rex_user<int> user;
  user.shift = 3;
  user.fixed.shift = 4;
  if (user.qualifiers(10) != 2 * 13 + 2 * 14 + 2 * 20)
    return 5;
  const int size = sizeof(int);
  if (user.defaults(10) != 2 * 10 * size - 20 + 7 + 14 + 10 + size + 10)
    return 7;
  if (user.types(10) != 12)
    return 6;
  return 0;
}
