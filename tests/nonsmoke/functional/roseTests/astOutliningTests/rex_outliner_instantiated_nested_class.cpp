// Outlining from member functions of classes nested in class templates.  An
// implicit instantiation copies the nested class; those copies are not
// transformation targets.  The members of an explicit specialization are
// source, and so are targets.
int rex_total = 0;

template <class T> class rex_box {
public:
  int rex_count;
  rex_box() : rex_count(rex_guard::rex_bump()) {}

private:
  struct rex_guard {
    static int rex_bump() {
#pragma rose_outline
      {
        rex_total = rex_total + 1;
      }
      return rex_total;
    }
  };
};

template <> class rex_box<char> {
public:
  int rex_count;
  rex_box() : rex_count(rex_guard::rex_bump()) {}

private:
  struct rex_guard {
    static int rex_bump() {
#pragma rose_outline
      {
        rex_total = rex_total + 20;
      }
      return rex_total;
    }
  };
};

namespace rex_space {
template <class T> class rex_outer {
public:
  int rex_count;
  rex_outer();

private:
  struct rex_middle {
    struct rex_guard {
      static int rex_bump() {
#pragma rose_outline
        {
          rex_total = rex_total + 300;
        }
        return rex_total;
      }
    };
  };
};

template <class T>
rex_outer<T>::rex_outer() : rex_count(rex_middle::rex_guard::rex_bump()) {}
} // namespace rex_space

int main() {
  rex_box<int> rex_implicit;
  rex_box<char> rex_explicit;
  rex_space::rex_outer<int> rex_nested;
  return rex_nested.rex_count == 321 ? 0 : 1;
}
