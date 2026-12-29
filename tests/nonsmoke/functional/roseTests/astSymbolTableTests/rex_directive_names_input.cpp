int use(...);

int size = 1;
int count = 8;
int limit(int);

namespace outer {
int size = 2;
int depth = 3;
enum Kind { small = 1, large = 2 };
enum class Color { red = 3 };

namespace inner {
void namespaceVariable() {
  use(size, depth);
#pragma omp parallel num_threads(size) if(depth)
  ;
  use(size, depth);
#pragma acc parallel num_gangs(size) if(depth)
  ;
}

int size = 4;
int depth = 5;
} // namespace inner

void laterPartOfNamespace() {
  use(size, count);
#pragma omp parallel num_threads(size) if(count)
  ;
  use(size, count);
#pragma acc parallel num_gangs(size) if(count)
  ;
  use(inner::size, count);
#pragma omp parallel num_threads(inner::size) if(count)
  ;
  use(inner::size, count);
#pragma acc parallel num_gangs(inner::size) if(count)
  ;
}
} // namespace outer

namespace outer {
int count = 6;
}

// Names that are declared behind the directive

void laterLocals(int count) {
  use(size, count);
#pragma omp parallel num_threads(size) if(count)
  ;
  use(size, count);
#pragma acc parallel num_gangs(size) if(count)
  ;
  double size = 0;
  {
    use(size, count);
#pragma omp parallel num_threads(size) if(count)
    ;
    use(size, count);
#pragma acc parallel num_gangs(size) if(count)
    ;
    int size = 0;
    long count = 0;
    use(size, count);
#pragma omp parallel num_threads(size) if(count)
    ;
    use(size, count);
#pragma acc parallel num_gangs(size) if(count)
    ;
  }
}

void laterEnumerators() {
  enum { few = 1 };
  for (int step = 0; step < 2; ++step) {
    use(few, step);
#pragma omp parallel num_threads(few) if(step)
    ;
    use(few, step);
#pragma acc parallel num_gangs(few) if(step)
    ;
    enum { many = 2, few = 3 };
    use(few, step);
#pragma omp parallel num_threads(few) if(step)
    ;
    use(few, step);
#pragma acc parallel num_gangs(few) if(step)
    ;
  }
}

void laterFunction() {
  use(limit(size));
#pragma omp parallel num_threads(limit(size))
  ;
  use(limit(size));
#pragma acc parallel num_gangs(limit(size))
  ;
}
int limit(long);

void laterUsingDeclaration() {
  use(size);
#pragma omp parallel num_threads(size)
  ;
  use(size);
#pragma acc parallel num_gangs(size)
  ;
  using outer::size;
  use(size);
#pragma omp parallel num_threads(size)
  ;
  use(size);
#pragma acc parallel num_gangs(size)
  ;
}

// Namespaces

namespace alias = outer::inner;
namespace second = alias;

namespace reopened {
int first = 1;
}
namespace reopened {
using namespace outer;
inline namespace version {
int current = 2;
}
namespace {
int hidden = 3;
}
} // namespace reopened

void qualifiedNames() {
  namespace local = outer;
  use(alias::size, second::depth);
#pragma omp parallel num_threads(alias::size) if(second::depth)
  ;
  use(alias::size, second::depth);
#pragma acc parallel num_gangs(alias::size) if(second::depth)
  ;
  use(local::inner::size, outer::depth);
#pragma omp parallel num_threads(local::inner::size) if(outer::depth)
  ;
  use(local::inner::size, outer::depth);
#pragma acc parallel num_gangs(local::inner::size) if(outer::depth)
  ;
  use(reopened::first, reopened::current);
#pragma omp parallel num_threads(reopened::first) if(reopened::current)
  ;
  use(reopened::first, reopened::current);
#pragma acc parallel num_gangs(reopened::first) if(reopened::current)
  ;
  use(reopened::hidden, reopened::depth);
#pragma omp parallel num_threads(reopened::hidden) if(reopened::depth)
  ;
  use(reopened::hidden, reopened::depth);
#pragma acc parallel num_gangs(reopened::hidden) if(reopened::depth)
  ;
}

void globalNames(int size) {
  use((::size), (::outer::depth));
#pragma omp parallel num_threads((::size)) if((::outer::depth))
  ;
  use((::size), (::outer::depth));
#pragma acc parallel num_gangs((::size)) if((::outer::depth))
  ;
  use(size, (::outer::inner::size));
#pragma omp parallel num_threads(size) if((::outer::inner::size))
  ;
  use(size, (::outer::inner::size));
#pragma acc parallel num_gangs(size) if((::outer::inner::size))
  ;
}

// The names of a using directive appear in the global namespace, behind those
// of the function.
void usingDirective(int size) {
  using namespace outer;
  use(size, depth);
#pragma omp parallel num_threads(size) if(depth)
  ;
  use(size, depth);
#pragma acc parallel num_gangs(size) if(depth)
  ;
  {
    using namespace reopened;
    use(size, first);
#pragma omp parallel num_threads(size) if(first)
    ;
    use(size, first);
#pragma acc parallel num_gangs(size) if(first)
    ;
    use(current, hidden);
#pragma omp parallel num_threads(current) if(hidden)
    ;
    use(current, hidden);
#pragma acc parallel num_gangs(current) if(hidden)
    ;
  }
}

// A using directive in such a namespace takes effect in the innermost namespace
// around both.
namespace distant {
int count = 9;
int width = 10;
} // namespace distant
namespace around {
int count = 11;
namespace middle {
using namespace distant;
int height = 12;
} // namespace middle
void nestedUsingDirectives() {
  using namespace middle;
  use(count, width);
#pragma omp parallel num_threads(count) if(width)
  ;
  use(count, width);
#pragma acc parallel num_gangs(count) if(width)
  ;
  use(height, middle::width);
#pragma omp parallel num_threads(height) if(middle::width)
  ;
  use(height, middle::width);
#pragma acc parallel num_gangs(height) if(middle::width)
  ;
  use(middle::count);
#pragma omp parallel num_threads(middle::count)
  ;
  use(middle::count);
#pragma acc parallel num_gangs(middle::count)
  ;
}
} // namespace around

// Enumerations

void enumerations() {
  using Shade = outer::Color;
  int red = 1;
  use(outer::small, outer::Kind::large);
#pragma omp parallel num_threads(outer::small) if(outer::Kind::large)
  ;
  use(outer::small, outer::Kind::large);
#pragma acc parallel num_gangs(outer::small) if(outer::Kind::large)
  ;
  use(red, (int)outer::Color::red);
#pragma omp parallel num_threads(red) if((int)outer::Color::red)
  ;
  use(red, (int)outer::Color::red);
#pragma acc parallel num_gangs(red) if((int)outer::Color::red)
  ;
  use((int)Shade::red, red);
#pragma omp parallel num_threads((int)Shade::red) if(red)
  ;
  use((int)Shade::red, red);
#pragma acc parallel num_gangs((int)Shade::red) if(red)
  ;
}

void usingEnumeration() {
  using enum outer::Color;
  use(outer::Kind::small, (int)red);
#pragma omp parallel num_threads(outer::Kind::small) if((int)red)
  ;
  use(outer::Kind::small, (int)red);
#pragma acc parallel num_gangs(outer::Kind::small) if((int)red)
  ;
}

// Classes

struct Base {
  int size;
  static int shared;
  int inherited;
  enum { part = 2 };
};

struct Box : Base {
  using Self = Box;
  // The body of a member function sees all members of the class.
  void members() {
    use(size, depth);
#pragma omp parallel num_threads(size) if(depth)
    ;
    use(size, depth);
#pragma acc parallel num_gangs(size) if(depth)
    ;
    use(this->size, this->depth);
#pragma omp parallel num_threads(this->size) if(this->depth)
    ;
    use(this->size, this->depth);
#pragma acc parallel num_gangs(this->size) if(this->depth)
    ;
  }
  void outside() const;
  static int own;
  int depth;
};

int inherited = 7;

void Box::outside() const {
  use(size, inherited);
#pragma omp parallel num_threads(size) if(inherited)
  ;
  use(size, inherited);
#pragma acc parallel num_gangs(size) if(inherited)
  ;
  use(shared, own);
#pragma omp parallel num_threads(shared) if(own)
  ;
  use(shared, own);
#pragma acc parallel num_gangs(shared) if(own)
  ;
  use(depth, (::inherited));
#pragma omp parallel num_threads(depth) if((::inherited))
  ;
  use(depth, (::inherited));
#pragma acc parallel num_gangs(depth) if((::inherited))
  ;
}

void staticMembers() {
  using Named = Box;
  use(Box::shared, Box::own);
#pragma omp parallel num_threads(Box::shared) if(Box::own)
  ;
  use(Box::shared, Box::own);
#pragma acc parallel num_gangs(Box::shared) if(Box::own)
  ;
  use(Base::shared, Named::own);
#pragma omp parallel num_threads(Base::shared) if(Named::own)
  ;
  use(Base::shared, Named::own);
#pragma acc parallel num_gangs(Base::shared) if(Named::own)
  ;
  use(Box::Base::shared, Named::Self::own);
#pragma omp parallel num_threads(Box::Base::shared) if(Named::Self::own)
  ;
  use(Box::Base::shared, Named::Self::own);
#pragma acc parallel num_gangs(Box::Base::shared) if(Named::Self::own)
  ;
  use(Named::part, size);
#pragma omp parallel num_threads(Named::part) if(size)
  ;
  use(Named::part, size);
#pragma acc parallel num_gangs(Named::part) if(size)
  ;
}

// The members of a virtual base are hidden for all classes that share it.
struct Shared {
  int size;
  static int total;
  int own;
};
struct Hiding : virtual Shared {
  int size;
  enum { total = 3 };
};
struct Hidden : virtual Shared {};
struct Diamond : Hidden, Hiding {
  void members() {
    use(size, total);
#pragma omp parallel num_threads(size) if(total)
    ;
    use(size, total);
#pragma acc parallel num_gangs(size) if(total)
    ;
    use(own, Hidden::size);
#pragma omp parallel num_threads(own) if(Hidden::size)
    ;
    use(own, Hidden::size);
#pragma acc parallel num_gangs(own) if(Hidden::size)
    ;
    use(Diamond::total, this->size);
#pragma omp parallel num_threads(Diamond::total) if(this->size)
    ;
    use(Diamond::total, this->size);
#pragma acc parallel num_gangs(Diamond::total) if(this->size)
    ;
  }
};

struct Mixed {
  union {
    int whole;
    float part;
  };
  int own;
  static int shared;
  void members() {
    use(whole, part);
#pragma omp parallel num_threads(whole) if(part)
    ;
    use(whole, part);
#pragma acc parallel num_gangs(whole) if(part)
    ;
    auto closure = [this] {
      use(own, shared);
#pragma omp parallel num_threads(own) if(shared)
      ;
      use(own, shared);
#pragma acc parallel num_gangs(own) if(shared)
      ;
      use(this->own, this->whole);
#pragma omp parallel num_threads(this->own) if(this->whole)
      ;
      use(this->own, this->whole);
#pragma acc parallel num_gangs(this->own) if(this->whole)
      ;
    };
    closure();
  }
  struct Nested {
    int own;
    void members() {
      use(own, shared);
#pragma omp parallel num_threads(own) if(shared)
      ;
      use(own, shared);
#pragma acc parallel num_gangs(own) if(shared)
      ;
    }
  };
};

void localClass() {
  static int kept;
  enum { few = 2 };
  struct Local {
    int own;
    void members() {
      use(own, few);
#pragma omp parallel num_threads(own) if(few)
      ;
      use(own, few);
#pragma acc parallel num_gangs(own) if(few)
      ;
      use(kept, own);
#pragma omp parallel num_threads(kept) if(own)
      ;
      use(kept, own);
#pragma acc parallel num_gangs(kept) if(own)
      ;
    }
  };
  Local().members();
}

void closures(int count) {
  int size = 1;
  auto copied = [=](int extra) {
    int last = extra;
    use(count, size);
#pragma omp parallel num_threads(count) if(size)
    ;
    use(count, size);
#pragma acc parallel num_gangs(count) if(size)
    ;
    use(extra, last);
#pragma omp parallel num_threads(extra) if(last)
    ;
    use(extra, last);
#pragma acc parallel num_gangs(extra) if(last)
    ;
  };
  auto renamed = [other = count, &size] {
    use(other, size);
#pragma omp parallel num_threads(other) if(size)
    ;
    use(other, size);
#pragma acc parallel num_gangs(other) if(size)
    ;
  };
  copied(1);
  renamed();
}

int stat(int);
struct stat {
  static int links;
};

void sharedName() {
  use(stat(size), stat::links);
#pragma omp parallel num_threads(stat(size)) if(stat::links)
  ;
  use(stat(size), stat::links);
#pragma acc parallel num_gangs(stat(size)) if(stat::links)
  ;
}

// Templates

int depth = 6;

template <int size> void templateParameter() {
  use(depth);
#pragma omp parallel num_threads(depth)
  ;
  use(depth);
#pragma acc parallel num_gangs(depth)
  ;
}

template <class T> struct Holder {
  T value;
  int count;
  static int total;
  void members(int extra) {
    use(count, extra);
#pragma omp parallel num_threads(count) if(extra)
    ;
    use(count, extra);
#pragma acc parallel num_gangs(count) if(extra)
    ;
    use(total, extra);
#pragma omp parallel num_threads(total) if(extra)
    ;
    use(total, extra);
#pragma acc parallel num_gangs(total) if(extra)
    ;
  }
};
template struct Holder<int>;

template <class T> struct Outer {
  int own;
  template <int N> void members();
  struct Inner {
    int value;
    void inner(T);
  };
};
template <class U> template <int M> void Outer<U>::members() {
  use(own, depth);
#pragma omp parallel num_threads(own) if(depth)
  ;
  use(own, depth);
#pragma acc parallel num_gangs(own) if(depth)
  ;
}
template <class U> void Outer<U>::Inner::inner(U extra) {
  use(value, extra);
#pragma omp parallel num_threads(value) if(extra)
  ;
  use(value, extra);
#pragma acc parallel num_gangs(value) if(extra)
  ;
}
