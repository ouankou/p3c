namespace conditional_operands {
struct Base {
  int number;
  int *link;
  void act();
  void rest() const noexcept;
};
struct Derived : Base {
  int own;
};
struct Wrapper {
  operator int &() const;
};
struct Fixed {
  operator const int &() const;
};
struct Value {
  operator int() const;
};
struct Pointer {
  operator int *&() const;
};
struct Row {
  using Type = int (&)[3];
  operator Type() const;
};
struct ToBase {
  operator Base &() const;
};
struct FromNumber {
  FromNumber(int);
};
struct Pick {
  int *operator()(int &) const;
  int operator()(int &&) const;
  long operator()(const int &) const;
};
struct PickObject {
  int *operator()(Base &) const;
  int operator()(Base &&) const;
  long operator()(const Base &) const;
};
int number(int);
int silent(int) noexcept;

void levels(bool flag, int **p, const int **q, int *const *r, volatile int **v,
            int ***deep, const int ***deeper, int *const **middle, void *any,
            const void *fixed, int *single, const volatile int *both) {
  (void)(flag ? p : q);
#pragma omp parallel if(flag ? p : q)
  ;
  (void)(flag ? p : q);
#pragma acc parallel if(flag ? p : q)
  ;
  (void)(flag ? q : p);
#pragma omp parallel if(flag ? q : p)
  ;
  (void)(flag ? q : p);
#pragma acc parallel if(flag ? q : p)
  ;
  (void)(flag ? p : r);
#pragma omp parallel if(flag ? p : r)
  ;
  (void)(flag ? p : r);
#pragma acc parallel if(flag ? p : r)
  ;
  (void)(flag ? r : q);
#pragma omp parallel if(flag ? r : q)
  ;
  (void)(flag ? r : q);
#pragma acc parallel if(flag ? r : q)
  ;
  (void)(flag ? q : v);
#pragma omp parallel if(flag ? q : v)
  ;
  (void)(flag ? q : v);
#pragma acc parallel if(flag ? q : v)
  ;
  (void)(flag ? deep : deeper);
#pragma omp parallel if(flag ? deep : deeper)
  ;
  (void)(flag ? deep : deeper);
#pragma acc parallel if(flag ? deep : deeper)
  ;
  (void)(flag ? deep : middle);
#pragma omp parallel if(flag ? deep : middle)
  ;
  (void)(flag ? deep : middle);
#pragma acc parallel if(flag ? deep : middle)
  ;
  (void)(flag ? deeper : middle);
#pragma omp parallel if(flag ? deeper : middle)
  ;
  (void)(flag ? deeper : middle);
#pragma acc parallel if(flag ? deeper : middle)
  ;
  (void)(flag ? p : any);
#pragma omp parallel if(flag ? p : any)
  ;
  (void)(flag ? p : any);
#pragma acc parallel if(flag ? p : any)
  ;
  (void)(flag ? fixed : p);
#pragma omp parallel if(flag ? fixed : p)
  ;
  (void)(flag ? fixed : p);
#pragma acc parallel if(flag ? fixed : p)
  ;
  (void)(flag ? single : both);
#pragma omp parallel if(flag ? single : both)
  ;
  (void)(flag ? single : both);
#pragma acc parallel if(flag ? single : both)
  ;
  (void)(flag ? *p : *q);
#pragma omp parallel if(flag ? *p : *q)
  ;
  (void)(flag ? *p : *q);
#pragma acc parallel if(flag ? *p : *q)
  ;
  (void)(**(flag ? p : q));
#pragma omp parallel if(**(flag ? p : q))
  ;
  (void)(**(flag ? p : q));
#pragma acc parallel if(**(flag ? p : q))
  ;
  (void)(*(flag ? deep : deeper));
#pragma omp parallel if(*(flag ? deep : deeper))
  ;
  (void)(*(flag ? deep : deeper));
#pragma acc parallel if(*(flag ? deep : deeper))
  ;
  (void)(flag ? p : 0);
#pragma omp parallel if(flag ? p : 0)
  ;
  (void)(flag ? p : 0);
#pragma acc parallel if(flag ? p : 0)
  ;
}

void members(bool flag, int Base::*p, const int Derived::*q, int *Base::*r,
             const int *Base::*s, const int *Derived::*t, int (*f)(int),
             int (*g)(int) noexcept, void (Base::*act)(),
             void (Derived::*other)(), int (**table)(int),
             int (*const *constants)(int)) {
  (void)(flag ? p : q);
#pragma omp parallel if(flag ? p : q)
  ;
  (void)(flag ? p : q);
#pragma acc parallel if(flag ? p : q)
  ;
  (void)(flag ? r : s);
#pragma omp parallel if(flag ? r : s)
  ;
  (void)(flag ? r : s);
#pragma acc parallel if(flag ? r : s)
  ;
  (void)(flag ? f : g);
#pragma omp parallel if(flag ? f : g)
  ;
  (void)(flag ? f : g);
#pragma acc parallel if(flag ? f : g)
  ;
  (void)(flag ? g : f);
#pragma omp parallel if(flag ? g : f)
  ;
  (void)(flag ? g : f);
#pragma acc parallel if(flag ? g : f)
  ;
  (void)(flag ? f : silent);
#pragma omp parallel if(flag ? f : silent)
  ;
  (void)(flag ? f : silent);
#pragma acc parallel if(flag ? f : silent)
  ;
  (void)(flag ? g : silent);
#pragma omp parallel if(flag ? g : silent)
  ;
  (void)(flag ? g : silent);
#pragma acc parallel if(flag ? g : silent)
  ;
  (void)(flag ? act : other);
#pragma omp parallel if(flag ? act : other)
  ;
  (void)(flag ? act : other);
#pragma acc parallel if(flag ? act : other)
  ;
  (void)(flag ? other : act);
#pragma omp parallel if(flag ? other : act)
  ;
  (void)(flag ? other : act);
#pragma acc parallel if(flag ? other : act)
  ;
  (void)(flag ? table : constants);
#pragma omp parallel if(flag ? table : constants)
  ;
  (void)(flag ? table : constants);
#pragma acc parallel if(flag ? table : constants)
  ;
  (void)(flag ? &Base::number : &Derived::own);
#pragma omp parallel if(flag ? &Base::number : &Derived::own)
  ;
  (void)(flag ? &Base::number : &Derived::own);
#pragma acc parallel if(flag ? &Base::number : &Derived::own)
  ;
  (void)(flag ? &Base::link : s);
#pragma omp parallel if(flag ? &Base::link : s)
  ;
  (void)(flag ? &Base::link : s);
#pragma acc parallel if(flag ? &Base::link : s)
  ;
}

void arrays(bool flag, int (*p)[3], const int (*q)[3], int *(*r)[3],
            const int *(*s)[3], int (&row)[3], const int (&fixed)[3],
            int (&four)[4], int *pointer) {
  (void)(flag ? p : q);
#pragma omp parallel if(flag ? p : q)
  ;
  (void)(flag ? p : q);
#pragma acc parallel if(flag ? p : q)
  ;
  (void)(flag ? row : fixed);
#pragma omp parallel if(flag ? row : fixed)
  ;
  (void)(flag ? row : fixed);
#pragma acc parallel if(flag ? row : fixed)
  ;
  (void)(flag ? row : four);
#pragma omp parallel if(flag ? row : four)
  ;
  (void)(flag ? row : four);
#pragma acc parallel if(flag ? row : four)
  ;
  (void)(flag ? fixed : four);
#pragma omp parallel if(flag ? fixed : four)
  ;
  (void)(flag ? fixed : four);
#pragma acc parallel if(flag ? fixed : four)
  ;
  (void)(flag ? row : pointer);
#pragma omp parallel if(flag ? row : pointer)
  ;
  (void)(flag ? row : pointer);
#pragma acc parallel if(flag ? row : pointer)
  ;
  (void)(*(flag ? p : q));
#pragma omp parallel if(*(flag ? p : q))
  ;
  (void)(*(flag ? p : q));
#pragma acc parallel if(*(flag ? p : q))
  ;
}

void operands(bool flag, Wrapper wrapper, Fixed fixed, Value value,
              Pointer pointer, Row row, ToBase object, FromNumber made, int n,
              const int m, long wide, int *p, const int *q, int (&three)[3],
              Base base, const Base unchanged, Derived derived, Pick pick,
              PickObject choose) {
  (void)(flag ? wrapper : n);
#pragma omp parallel if(flag ? wrapper : n)
  ;
  (void)(flag ? wrapper : n);
#pragma acc parallel if(flag ? wrapper : n)
  ;
  (void)(flag ? n : wrapper);
#pragma omp parallel if(flag ? n : wrapper)
  ;
  (void)(flag ? n : wrapper);
#pragma acc parallel if(flag ? n : wrapper)
  ;
  (void)(pick(flag ? wrapper : n));
#pragma omp parallel if(pick(flag ? wrapper : n))
  ;
  (void)(pick(flag ? wrapper : n));
#pragma acc parallel if(pick(flag ? wrapper : n))
  ;
  (void)(*pick(flag ? wrapper : n));
#pragma omp parallel if(*pick(flag ? wrapper : n))
  ;
  (void)(*pick(flag ? wrapper : n));
#pragma acc parallel if(*pick(flag ? wrapper : n))
  ;
  (void)(pick(flag ? n : wrapper));
#pragma omp parallel if(pick(flag ? n : wrapper))
  ;
  (void)(pick(flag ? n : wrapper));
#pragma acc parallel if(pick(flag ? n : wrapper))
  ;
  (void)(pick(flag ? wrapper : m));
#pragma omp parallel if(pick(flag ? wrapper : m))
  ;
  (void)(pick(flag ? wrapper : m));
#pragma acc parallel if(pick(flag ? wrapper : m))
  ;
  (void)(pick(flag ? fixed : n));
#pragma omp parallel if(pick(flag ? fixed : n))
  ;
  (void)(pick(flag ? fixed : n));
#pragma acc parallel if(pick(flag ? fixed : n))
  ;
  (void)(pick(flag ? fixed : m));
#pragma omp parallel if(pick(flag ? fixed : m))
  ;
  (void)(pick(flag ? fixed : m));
#pragma acc parallel if(pick(flag ? fixed : m))
  ;
  (void)(pick(flag ? value : n));
#pragma omp parallel if(pick(flag ? value : n))
  ;
  (void)(pick(flag ? value : n));
#pragma acc parallel if(pick(flag ? value : n))
  ;
  (void)(pick(flag ? wrapper : 1));
#pragma omp parallel if(pick(flag ? wrapper : 1))
  ;
  (void)(pick(flag ? wrapper : 1));
#pragma acc parallel if(pick(flag ? wrapper : 1))
  ;
  (void)(pick(flag ? n : m));
#pragma omp parallel if(pick(flag ? n : m))
  ;
  (void)(pick(flag ? n : m));
#pragma acc parallel if(pick(flag ? n : m))
  ;
  (void)(flag ? wrapper : wide);
#pragma omp parallel if(flag ? wrapper : wide)
  ;
  (void)(flag ? wrapper : wide);
#pragma acc parallel if(flag ? wrapper : wide)
  ;
  (void)(flag ? wrapper : value);
#pragma omp parallel if(flag ? wrapper : value)
  ;
  (void)(flag ? wrapper : value);
#pragma acc parallel if(flag ? wrapper : value)
  ;
  (void)(flag ? pointer : p);
#pragma omp parallel if(flag ? pointer : p)
  ;
  (void)(flag ? pointer : p);
#pragma acc parallel if(flag ? pointer : p)
  ;
  (void)(flag ? pointer : q);
#pragma omp parallel if(flag ? pointer : q)
  ;
  (void)(flag ? pointer : q);
#pragma acc parallel if(flag ? pointer : q)
  ;
  (void)(*(flag ? pointer : p));
#pragma omp parallel if(*(flag ? pointer : p))
  ;
  (void)(*(flag ? pointer : p));
#pragma acc parallel if(*(flag ? pointer : p))
  ;
  (void)(flag ? row : three);
#pragma omp parallel if(flag ? row : three)
  ;
  (void)(flag ? row : three);
#pragma acc parallel if(flag ? row : three)
  ;
  (void)(flag ? row : p);
#pragma omp parallel if(flag ? row : p)
  ;
  (void)(flag ? row : p);
#pragma acc parallel if(flag ? row : p)
  ;
  (void)(flag ? made : n);
#pragma omp parallel if(flag ? made : n)
  ;
  (void)(flag ? made : n);
#pragma acc parallel if(flag ? made : n)
  ;
  (void)(choose(flag ? object : base));
#pragma omp parallel if(choose(flag ? object : base))
  ;
  (void)(choose(flag ? object : base));
#pragma acc parallel if(choose(flag ? object : base))
  ;
  (void)(choose(flag ? object : unchanged));
#pragma omp parallel if(choose(flag ? object : unchanged))
  ;
  (void)(choose(flag ? object : unchanged));
#pragma acc parallel if(choose(flag ? object : unchanged))
  ;
  (void)(choose(flag ? base : derived));
#pragma omp parallel if(choose(flag ? base : derived))
  ;
  (void)(choose(flag ? base : derived));
#pragma acc parallel if(choose(flag ? base : derived))
  ;
  (void)(choose(flag ? derived : unchanged));
#pragma omp parallel if(choose(flag ? derived : unchanged))
  ;
  (void)(choose(flag ? derived : unchanged));
#pragma acc parallel if(choose(flag ? derived : unchanged))
  ;
  (void)(choose(flag ? base : unchanged));
#pragma omp parallel if(choose(flag ? base : unchanged))
  ;
  (void)(choose(flag ? base : unchanged));
#pragma acc parallel if(choose(flag ? base : unchanged))
  ;
  (void)((flag ? wrapper : n) = 2);
#pragma omp parallel if((flag ? wrapper : n) = 2)
  ;
  (void)((flag ? wrapper : n) = 2);
#pragma acc parallel if((flag ? wrapper : n) = 2)
  ;
  (void)((flag ? wrapper : n) + 1);
#pragma omp parallel if((flag ? wrapper : n) + 1)
  ;
  (void)((flag ? wrapper : n) + 1);
#pragma acc parallel if((flag ? wrapper : n) + 1)
  ;
  (void)(flag ? flag ? wrapper : n : n);
#pragma omp parallel if(flag ? flag ? wrapper : n : n)
  ;
  (void)(flag ? flag ? wrapper : n : n);
#pragma acc parallel if(flag ? flag ? wrapper : n : n)
  ;
}
struct PickRow {
  int operator()(int (&)[3]) const;
  long operator()(const int (&)[3]) const;
  char operator()(const int (&&)[3]) const;
};
struct ConstRow {
  using Type = const int (&)[3];
  operator Type() const;
};
void rows(bool flag, int (&row)[3], const int (&fixed)[3],
          volatile int (&changing)[3], Row object, ConstRow constant,
          PickRow pick, int (&grid)[2][3], const int (&grids)[2][3]) {
  (void)(pick(row));
#pragma omp parallel if(pick(row))
  ;
  (void)(pick(row));
#pragma acc parallel if(pick(row))
  ;
  (void)(pick(flag ? row : row));
#pragma omp parallel if(pick(flag ? row : row))
  ;
  (void)(pick(flag ? row : row));
#pragma acc parallel if(pick(flag ? row : row))
  ;
  (void)(pick(flag ? row : fixed));
#pragma omp parallel if(pick(flag ? row : fixed))
  ;
  (void)(pick(flag ? row : fixed));
#pragma acc parallel if(pick(flag ? row : fixed))
  ;
  (void)(pick(flag ? object : row));
#pragma omp parallel if(pick(flag ? object : row))
  ;
  (void)(pick(flag ? object : row));
#pragma acc parallel if(pick(flag ? object : row))
  ;
  (void)(pick(flag ? object : fixed));
#pragma omp parallel if(pick(flag ? object : fixed))
  ;
  (void)(pick(flag ? object : fixed));
#pragma acc parallel if(pick(flag ? object : fixed))
  ;
  (void)(pick(flag ? constant : fixed));
#pragma omp parallel if(pick(flag ? constant : fixed))
  ;
  (void)(pick(flag ? constant : fixed));
#pragma acc parallel if(pick(flag ? constant : fixed))
  ;
  (void)((flag ? row : fixed)[1]);
#pragma omp parallel if((flag ? row : fixed)[1])
  ;
  (void)((flag ? row : fixed)[1]);
#pragma acc parallel if((flag ? row : fixed)[1])
  ;
  (void)(&(flag ? row : fixed));
#pragma omp parallel if(&(flag ? row : fixed))
  ;
  (void)(&(flag ? row : fixed));
#pragma acc parallel if(&(flag ? row : fixed))
  ;
  (void)(sizeof(flag ? row : fixed));
#pragma omp parallel if(sizeof(flag ? row : fixed))
  ;
  (void)(sizeof(flag ? row : fixed));
#pragma acc parallel if(sizeof(flag ? row : fixed))
  ;
  (void)(flag ? fixed : changing);
#pragma omp parallel if(flag ? fixed : changing)
  ;
  (void)(flag ? fixed : changing);
#pragma acc parallel if(flag ? fixed : changing)
  ;
  (void)(flag ? object : row);
#pragma omp parallel if(flag ? object : row)
  ;
  (void)(flag ? object : row);
#pragma acc parallel if(flag ? object : row)
  ;
  (void)(flag ? object : fixed);
#pragma omp parallel if(flag ? object : fixed)
  ;
  (void)(flag ? object : fixed);
#pragma acc parallel if(flag ? object : fixed)
  ;
  (void)(flag ? fixed : object);
#pragma omp parallel if(flag ? fixed : object)
  ;
  (void)(flag ? fixed : object);
#pragma acc parallel if(flag ? fixed : object)
  ;
  (void)(flag ? grid : grids);
#pragma omp parallel if(flag ? grid : grids)
  ;
  (void)(flag ? grid : grids);
#pragma acc parallel if(flag ? grid : grids)
  ;
  (void)((flag ? grid : grids)[1]);
#pragma omp parallel if((flag ? grid : grids)[1])
  ;
  (void)((flag ? grid : grids)[1]);
#pragma acc parallel if((flag ? grid : grids)[1])
  ;
}
struct ChangingRow {
  using Type = volatile int (&)[3];
  operator Type() const;
};
struct Action {
  using Type = void (&)();
  operator Type() const;
};
// No operand converts to the type of the other one, or both do.
void candidates(bool flag, int (&row)[3], const int (&fixed)[3],
                volatile int (&changing)[3], Row object, ConstRow constant,
                ChangingRow changed, Action action, int *p, const int *q) {
  (void)(flag ? object : constant);
#pragma omp parallel if(flag ? object : constant)
  ;
  (void)(flag ? object : constant);
#pragma acc parallel if(flag ? object : constant)
  ;
  (void)(flag ? constant : row);
#pragma omp parallel if(flag ? constant : row)
  ;
  (void)(flag ? constant : row);
#pragma acc parallel if(flag ? constant : row)
  ;
  (void)(flag ? row : constant);
#pragma omp parallel if(flag ? row : constant)
  ;
  (void)(flag ? row : constant);
#pragma acc parallel if(flag ? row : constant)
  ;
  (void)(flag ? changed : constant);
#pragma omp parallel if(flag ? changed : constant)
  ;
  (void)(flag ? changed : constant);
#pragma acc parallel if(flag ? changed : constant)
  ;
  (void)(flag ? changed : fixed);
#pragma omp parallel if(flag ? changed : fixed)
  ;
  (void)(flag ? changed : fixed);
#pragma acc parallel if(flag ? changed : fixed)
  ;
  (void)(flag ? constant : changing);
#pragma omp parallel if(flag ? constant : changing)
  ;
  (void)(flag ? constant : changing);
#pragma acc parallel if(flag ? constant : changing)
  ;
  (void)(flag ? changed : q);
#pragma omp parallel if(flag ? changed : q)
  ;
  (void)(flag ? changed : q);
#pragma acc parallel if(flag ? changed : q)
  ;
  (void)(flag ? constant : p);
#pragma omp parallel if(flag ? constant : p)
  ;
  (void)(flag ? constant : p);
#pragma acc parallel if(flag ? constant : p)
  ;
  (void)(sizeof(flag ? constant : row));
#pragma omp parallel if(sizeof(flag ? constant : row))
  ;
  (void)(sizeof(flag ? constant : row));
#pragma acc parallel if(sizeof(flag ? constant : row))
  ;
  (void)(object ? 1 : 2);
#pragma omp parallel if(object ? 1 : 2)
  ;
  (void)(object ? 1 : 2);
#pragma acc parallel if(object ? 1 : 2)
  ;
  (void)(constant ? p : p);
#pragma omp parallel if(constant ? p : p)
  ;
  (void)(constant ? p : p);
#pragma acc parallel if(constant ? p : p)
  ;
  (void)(action ? 1 : 2);
#pragma omp parallel if(action ? 1 : 2)
  ;
  (void)(action ? 1 : 2);
#pragma acc parallel if(action ? 1 : 2)
  ;
  (void)(!object);
#pragma omp parallel if(!object)
  ;
  (void)(!object);
#pragma acc parallel if(!object)
  ;
  (void)(object && action);
#pragma omp parallel if(object && action)
  ;
  (void)(object && action);
#pragma acc parallel if(object && action)
  ;
  (void)(changed || flag);
#pragma omp parallel if(changed || flag)
  ;
  (void)(changed || flag);
#pragma acc parallel if(changed || flag)
  ;
  (void)(object == constant);
#pragma omp parallel if(object == constant)
  ;
  (void)(object == constant);
#pragma acc parallel if(object == constant)
  ;
  (void)(changed < fixed);
#pragma omp parallel if(changed < fixed)
  ;
  (void)(changed < fixed);
#pragma acc parallel if(changed < fixed)
  ;
}
struct Length {
  Length(int millimeters);
  Length(const char *text, int base = 10);
  Length(const int *address);
  explicit Length(double meters);
};
struct Distance : Length {
  using Length::Length;
  Distance(long far);
};
struct Closer : Distance {
  using Distance::Distance;
};
struct Assigned {
  Assigned(int number);
  Assigned &operator=(const Assigned &other);
  int operator=(Assigned &&other);
};
void constructors(bool flag, char small, int n, unsigned long big,
                  const char *text, const int *address, Length length,
                  Distance distance, Closer closer, Assigned assigned) {
  (void)(flag ? length : n);
#pragma omp parallel if(flag ? length : n)
  ;
  (void)(flag ? length : n);
#pragma acc parallel if(flag ? length : n)
  ;
  (void)(flag ? n : length);
#pragma omp parallel if(flag ? n : length)
  ;
  (void)(flag ? n : length);
#pragma acc parallel if(flag ? n : length)
  ;
  (void)(flag ? length : text);
#pragma omp parallel if(flag ? length : text)
  ;
  (void)(flag ? length : text);
#pragma acc parallel if(flag ? length : text)
  ;
  (void)(flag ? distance : n);
#pragma omp parallel if(flag ? distance : n)
  ;
  (void)(flag ? distance : n);
#pragma acc parallel if(flag ? distance : n)
  ;
  (void)(flag ? distance : flag);
#pragma omp parallel if(flag ? distance : flag)
  ;
  (void)(flag ? distance : flag);
#pragma acc parallel if(flag ? distance : flag)
  ;
  (void)(flag ? address : distance);
#pragma omp parallel if(flag ? address : distance)
  ;
  (void)(flag ? address : distance);
#pragma acc parallel if(flag ? address : distance)
  ;
  (void)(flag ? closer : small);
#pragma omp parallel if(flag ? closer : small)
  ;
  (void)(flag ? closer : small);
#pragma acc parallel if(flag ? closer : small)
  ;
  (void)(flag ? closer : address);
#pragma omp parallel if(flag ? closer : address)
  ;
  (void)(flag ? closer : address);
#pragma acc parallel if(flag ? closer : address)
  ;
  (void)(flag ? length : distance);
#pragma omp parallel if(flag ? length : distance)
  ;
  (void)(flag ? length : distance);
#pragma acc parallel if(flag ? length : distance)
  ;
  (void)(length = n);
#pragma omp parallel if(length = n)
  ;
  (void)(length = n);
#pragma acc parallel if(length = n)
  ;
  (void)(length = text);
#pragma omp parallel if(length = text)
  ;
  (void)(length = text);
#pragma acc parallel if(length = text)
  ;
  (void)(distance = n);
#pragma omp parallel if(distance = n)
  ;
  (void)(distance = n);
#pragma acc parallel if(distance = n)
  ;
  (void)(distance = flag);
#pragma omp parallel if(distance = flag)
  ;
  (void)(distance = flag);
#pragma acc parallel if(distance = flag)
  ;
  (void)(distance = address);
#pragma omp parallel if(distance = address)
  ;
  (void)(distance = address);
#pragma acc parallel if(distance = address)
  ;
  (void)(closer = small);
#pragma omp parallel if(closer = small)
  ;
  (void)(closer = small);
#pragma acc parallel if(closer = small)
  ;
  (void)(closer = closer);
#pragma omp parallel if(closer = closer)
  ;
  (void)(closer = closer);
#pragma acc parallel if(closer = closer)
  ;
  (void)(assigned = n);
#pragma omp parallel if(assigned = n)
  ;
  (void)(assigned = n);
#pragma acc parallel if(assigned = n)
  ;
  (void)(assigned = assigned);
#pragma omp parallel if(assigned = assigned)
  ;
  (void)(assigned = assigned);
#pragma acc parallel if(assigned = assigned)
  ;
}
} // namespace conditional_operands
