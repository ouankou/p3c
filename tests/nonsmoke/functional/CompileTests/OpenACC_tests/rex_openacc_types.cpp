// Types in the clauses of directives

namespace shapes {
struct Point {
  float x;
  struct Name {
    char text[20];
  };
  using Length = long;
};
enum class Shade : unsigned char { dark, light };
template <typename T> struct Box {
  T value;
  using Item = T;
};
template <int N> struct Fixed {
  char items[N];
  static const int size = N;
};
} // namespace shapes

using shapes::Box;
typedef shapes::Point Alias;
struct Base {
  typedef short Inherited;
  typedef char Hidden;
};
struct Derived : Base {
  typedef long Hidden;
  int number;
  int sizes(void *address);
};

Box<int> box;
Box<Box<double>> nested;
shapes::Fixed<3> fixed;
Box<const shapes::Point *> pointers;

int Derived::sizes(void *address) {
  (void)(sizeof(Derived));
#pragma acc parallel if(sizeof(Derived))
  ;
  (void)(sizeof(Inherited));
#pragma acc parallel if(sizeof(Inherited))
  ;
  (void)((Inherited)number);
#pragma acc parallel if((Inherited)number)
  ;
  (void)(sizeof(Hidden));
#pragma acc parallel if(sizeof(Hidden))
  ;
  (void)(sizeof(Base::Hidden));
#pragma acc parallel if(sizeof(Base::Hidden))
  ;
  (void)(static_cast<Derived *>(address)->number);
#pragma acc parallel if(static_cast<Derived *>(address)->number)
  ;
  return 0;
}

int check(void *address, int number, shapes::Shade shade) {
  (void)(sizeof(Alias));
#pragma acc parallel if(sizeof(Alias))
  ;
  (void)(sizeof(shapes::Point));
#pragma acc parallel if(sizeof(shapes::Point))
  ;
  (void)(sizeof(::shapes::Point));
#pragma acc parallel if(sizeof(::shapes::Point))
  ;
  (void)(sizeof(shapes::Point::Name));
#pragma acc parallel if(sizeof(shapes::Point::Name))
  ;
  (void)((shapes::Point::Length)number);
#pragma acc parallel if((shapes::Point::Length)number)
  ;
  (void)(sizeof(shapes::Shade));
#pragma acc parallel if(sizeof(shapes::Shade))
  ;
  (void)(static_cast<int>(shade));
#pragma acc parallel if(static_cast<int>(shade))
  ;
  (void)(static_cast<shapes::Shade>(number) == shapes::Shade::light);
#pragma acc parallel if(static_cast<shapes::Shade>(number) == shapes::Shade::light)
  ;
  (void)(static_cast<const Alias *>(address)->x);
#pragma acc parallel if(static_cast<const Alias *>(address)->x)
  ;
  (void)(reinterpret_cast<shapes::Point *>(address)->x);
#pragma acc parallel if(reinterpret_cast<shapes::Point *>(address)->x)
  ;
  (void)((*(Alias *)address).x);
#pragma acc parallel if((*(Alias *)address).x)
  ;
  (void)(sizeof(Box<int>));
#pragma acc parallel if(sizeof(Box<int>))
  ;
  (void)(sizeof(shapes::Box<int>));
#pragma acc parallel if(sizeof(shapes::Box<int>))
  ;
  (void)(sizeof(shapes::Box<shapes::Box<double>>));
#pragma acc parallel if(sizeof(Box<Box<double>>))
  ;
  (void)(sizeof(Box<const shapes::Point *>));
#pragma acc parallel if(sizeof(Box<const shapes::Point *>))
  ;
  (void)(sizeof(shapes::Fixed<3>));
#pragma acc parallel if(sizeof(shapes::Fixed<3>))
  ;
  (void)(sizeof(shapes::Fixed<3>));
#pragma acc parallel if(sizeof(shapes::Fixed<1 + 2>))
  ;
  (void)(shapes::Fixed<3>::size);
#pragma acc parallel if(shapes::Fixed<3>::size)
  ;
  (void)(static_cast<shapes::Box<int> *>(address)->value);
#pragma acc parallel if(static_cast<Box<int> *>(address)->value)
  ;
  (void)(sizeof(Box<int>::Item));
#pragma acc parallel if(sizeof(Box<int>::Item))
  ;
  (void)(sizeof(Box<int> &));
#pragma acc parallel if(sizeof(Box<int> &))
  ;
  (void)(sizeof(shapes::Point));
#pragma acc parallel if(sizeof(struct shapes::Point))
  ;
  {
    using namespace shapes;
    (void)(sizeof(Point));
#pragma acc parallel if(sizeof(Point))
    ;
    (void)(sizeof(Fixed<3>));
#pragma acc parallel if(sizeof(Fixed<3>))
    ;
    int Point = 0;
    (void)(sizeof(Point));
#pragma acc parallel if(sizeof(Point))
    ;
    (void)(sizeof(shapes::Point));
#pragma acc parallel if(sizeof(struct Point))
    ;
  }
  return 0;
}

template <typename T, int N> int instance(T *pointer, void *address) {
  (void)(sizeof(T));
#pragma acc parallel if(sizeof(T))
  ;
  (void)(sizeof(T *) * N);
#pragma acc parallel if(sizeof(T *) * N)
  ;
  (void)(static_cast<T *>(address));
#pragma acc parallel if(static_cast<T *>(address))
  ;
  return 0;
}

int use(int *pointer) { return instance<int, 4>(pointer, pointer); }
