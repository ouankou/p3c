namespace unknown_bounds {
struct Any {
  int operator()(const int (&)[]) const;
};
struct Exact {
  int operator()(int (&)[]) const;
  long operator()(int (&)[3]) const;
};
struct Constant {
  int operator()(const int (&)[]) const;
  long operator()(int (&)[]) const;
};
struct Mixed {
  int operator()(const int (&)[3]) const;
  long operator()(int (&)[]) const;
};
struct Temporary {
  int operator()(int (&&)[]) const;
  long operator()(const int (&)[]) const;
};
struct Pointer {
  int operator()(int (*)[]) const;
  long operator()(int (*)[3]) const;
};
struct Unknown {
  int operator()(int (*)[]) const;
  long operator()(void *) const;
  char operator()(int (*const *)[]) const;
};
struct Grid {
  int operator()(int (&)[][3]) const;
  long operator()(const void *) const;
};
struct Copies {
  int operator()(const int *const &) const;
};
struct Value {
  int operator()(const int *const &) const;
  long operator()(int *) const;
};
struct Moved {
  int operator()(const int *&&) const;
  long operator()(...) const;
};
struct Both {
  int operator()(const int *const &) const;
  long operator()(int *const &) const;
};
struct Levels {
  int operator()(const int *const (*)[3]) const;
  long operator()(...) const;
};
struct Lacking {
  int operator()(const int *(*)[3]) const;
  long operator()(...) const;
};
struct Object {
  using Type = int (&)[3];
  operator Type() const;
};
extern int open[];
extern const int open_constants[];
void arrays(bool flag, int (&row)[3], const int (&fixed)[3], int (&grid)[2][3],
            int (*(&rows)[2])[3], int (*pointer)[3], int (**level)[3],
            int (*unknown)[], const int (*fixed_unknown)[], int *address,
            const int *const constant, int *(&addresses)[3], Any any,
            Exact exact, Constant constants, Mixed mixed, Temporary temporary,
            Pointer pointers, Unknown unknowns, Grid grids, Copies copies,
            Value value, Moved moved, Both both, Levels levels,
            Lacking lacking, Object object) {
  (void)(any(row));
#pragma omp parallel if(any(row))
  ;
  (void)(any(row));
#pragma acc parallel if(any(row))
  ;
  (void)(any(fixed));
#pragma omp parallel if(any(fixed))
  ;
  (void)(any(fixed));
#pragma acc parallel if(any(fixed))
  ;
  (void)(any(open));
#pragma omp parallel if(any(open))
  ;
  (void)(any(open));
#pragma acc parallel if(any(open))
  ;
  (void)(any(open_constants));
#pragma omp parallel if(any(open_constants))
  ;
  (void)(any(open_constants));
#pragma acc parallel if(any(open_constants))
  ;
  (void)(any(object));
#pragma omp parallel if(any(object))
  ;
  (void)(any(object));
#pragma acc parallel if(any(object))
  ;
  (void)(any(flag ? row : fixed));
#pragma omp parallel if(any(flag ? row : fixed))
  ;
  (void)(any(flag ? row : fixed));
#pragma acc parallel if(any(flag ? row : fixed))
  ;
  (void)(exact(open));
#pragma omp parallel if(exact(open))
  ;
  (void)(exact(open));
#pragma acc parallel if(exact(open))
  ;
  (void)(constants(row));
#pragma omp parallel if(constants(row))
  ;
  (void)(constants(row));
#pragma acc parallel if(constants(row))
  ;
  (void)(constants(fixed));
#pragma omp parallel if(constants(fixed))
  ;
  (void)(constants(fixed));
#pragma acc parallel if(constants(fixed))
  ;
  (void)(constants(open));
#pragma omp parallel if(constants(open))
  ;
  (void)(constants(open));
#pragma acc parallel if(constants(open))
  ;
  (void)(mixed(open));
#pragma omp parallel if(mixed(open))
  ;
  (void)(mixed(open));
#pragma acc parallel if(mixed(open))
  ;
  (void)(temporary(row));
#pragma omp parallel if(temporary(row))
  ;
  (void)(temporary(row));
#pragma acc parallel if(temporary(row))
  ;
  (void)(temporary(open));
#pragma omp parallel if(temporary(open))
  ;
  (void)(temporary(open));
#pragma acc parallel if(temporary(open))
  ;
  (void)(pointers(pointer));
#pragma omp parallel if(pointers(pointer))
  ;
  (void)(pointers(pointer));
#pragma acc parallel if(pointers(pointer))
  ;
  (void)(pointers(&row));
#pragma omp parallel if(pointers(&row))
  ;
  (void)(pointers(&row));
#pragma acc parallel if(pointers(&row))
  ;
  (void)(pointers(unknown));
#pragma omp parallel if(pointers(unknown))
  ;
  (void)(pointers(unknown));
#pragma acc parallel if(pointers(unknown))
  ;
  (void)(pointers(&open));
#pragma omp parallel if(pointers(&open))
  ;
  (void)(pointers(&open));
#pragma acc parallel if(pointers(&open))
  ;
  (void)(unknowns(pointer));
#pragma omp parallel if(unknowns(pointer))
  ;
  (void)(unknowns(pointer));
#pragma acc parallel if(unknowns(pointer))
  ;
  (void)(unknowns(level));
#pragma omp parallel if(unknowns(level))
  ;
  (void)(unknowns(level));
#pragma acc parallel if(unknowns(level))
  ;
  (void)(unknowns(unknown));
#pragma omp parallel if(unknowns(unknown))
  ;
  (void)(unknowns(unknown));
#pragma acc parallel if(unknowns(unknown))
  ;
  (void)(grids(grid));
#pragma omp parallel if(grids(grid))
  ;
  (void)(grids(grid));
#pragma acc parallel if(grids(grid))
  ;
  (void)(copies(address));
#pragma omp parallel if(copies(address))
  ;
  (void)(copies(address));
#pragma acc parallel if(copies(address))
  ;
  (void)(copies(constant));
#pragma omp parallel if(copies(constant))
  ;
  (void)(copies(constant));
#pragma acc parallel if(copies(constant))
  ;
  (void)(value(address));
#pragma omp parallel if(value(address))
  ;
  (void)(value(address));
#pragma acc parallel if(value(address))
  ;
  (void)(value(constant));
#pragma omp parallel if(value(constant))
  ;
  (void)(value(constant));
#pragma acc parallel if(value(constant))
  ;
  (void)(moved(address));
#pragma omp parallel if(moved(address))
  ;
  (void)(moved(address));
#pragma acc parallel if(moved(address))
  ;
  (void)(moved(constant));
#pragma omp parallel if(moved(constant))
  ;
  (void)(moved(constant));
#pragma acc parallel if(moved(constant))
  ;
  (void)(both(address));
#pragma omp parallel if(both(address))
  ;
  (void)(both(address));
#pragma acc parallel if(both(address))
  ;
  (void)(both(constant));
#pragma omp parallel if(both(constant))
  ;
  (void)(both(constant));
#pragma acc parallel if(both(constant))
  ;
  (void)(levels(&addresses));
#pragma omp parallel if(levels(&addresses))
  ;
  (void)(levels(&addresses));
#pragma acc parallel if(levels(&addresses))
  ;
  (void)(lacking(&addresses));
#pragma omp parallel if(lacking(&addresses))
  ;
  (void)(lacking(&addresses));
#pragma acc parallel if(lacking(&addresses))
  ;
  (void)(flag ? unknown : fixed_unknown);
#pragma omp parallel if(flag ? unknown : fixed_unknown)
  ;
  (void)(flag ? unknown : fixed_unknown);
#pragma acc parallel if(flag ? unknown : fixed_unknown)
  ;
  (void)(flag ? open : open);
#pragma omp parallel if(flag ? open : open)
  ;
  (void)(flag ? open : open);
#pragma acc parallel if(flag ? open : open)
  ;
  (void)(flag ? open : open_constants);
#pragma omp parallel if(flag ? open : open_constants)
  ;
  (void)(flag ? open : open_constants);
#pragma acc parallel if(flag ? open : open_constants)
  ;
  (void)(*unknown);
#pragma omp parallel if(*unknown)
  ;
  (void)(*unknown);
#pragma acc parallel if(*unknown)
  ;
  (void)(sizeof(*pointer));
#pragma omp parallel if(sizeof(*pointer))
  ;
  (void)(sizeof(*pointer));
#pragma acc parallel if(sizeof(*pointer))
  ;
  (void)(unknown == &open);
#pragma omp parallel if(unknown == &open)
  ;
  (void)(unknown == &open);
#pragma acc parallel if(unknown == &open)
  ;
}
} // namespace unknown_bounds
