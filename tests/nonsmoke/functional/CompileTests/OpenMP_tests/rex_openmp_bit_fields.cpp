// Arithmetic promotes narrow bit-fields to int.
enum E1 { e1 };
struct Bits {
  int x : 3;
  unsigned y : 5;
  unsigned long z : 40;
  bool b : 1;
  unsigned full : 32;
  unsigned long small : 20;
  E1 e : 2;
  unsigned short us : 9;
};
int run(Bits bf, const Bits cbf, Bits *p, long l) {
  (void)(bf.y - 2);
#pragma omp parallel if (bf.y - 2)
  ;
  (void)(bf.y - 2);
#pragma acc parallel if (bf.y - 2)
  ;
  (void)(bf.y + bf.y);
#pragma omp parallel if (bf.y + bf.y)
  ;
  (void)(bf.y + bf.y);
#pragma acc parallel if (bf.y + bf.y)
  ;
  (void)(-bf.y);
#pragma omp parallel if (-bf.y)
  ;
  (void)(-bf.y);
#pragma acc parallel if (-bf.y)
  ;
  (void)(~p->y);
#pragma omp parallel if (~p->y)
  ;
  (void)(~p->y);
#pragma acc parallel if (~p->y)
  ;
  (void)(bf.x + 1);
#pragma omp parallel if (bf.x + 1)
  ;
  (void)(bf.x + 1);
#pragma acc parallel if (bf.x + 1)
  ;
  (void)(bf.z + 1);
#pragma omp parallel if (bf.z + 1)
  ;
  (void)(bf.z + 1);
#pragma acc parallel if (bf.z + 1)
  ;
  (void)(bf.b + 1);
#pragma omp parallel if (bf.b + 1)
  ;
  (void)(bf.b + 1);
#pragma acc parallel if (bf.b + 1)
  ;
  (void)(bf.full - 2);
#pragma omp parallel if (bf.full - 2)
  ;
  (void)(bf.full - 2);
#pragma acc parallel if (bf.full - 2)
  ;
  (void)(bf.small - 2);
#pragma omp parallel if (bf.small - 2)
  ;
  (void)(bf.small - 2);
#pragma acc parallel if (bf.small - 2)
  ;
  (void)(cbf.y << 1);
#pragma omp parallel if (cbf.y << 1)
  ;
  (void)(cbf.y << 1);
#pragma acc parallel if (cbf.y << 1)
  ;
  (void)(true ? bf.y : bf.y);
#pragma omp parallel if (true ? bf.y : bf.y)
  ;
  (void)(true ? bf.y : bf.y);
#pragma acc parallel if (true ? bf.y : bf.y)
  ;
  (void)(true ? bf.y : 1);
#pragma omp parallel if (true ? bf.y : 1)
  ;
  (void)(true ? bf.y : 1);
#pragma acc parallel if (true ? bf.y : 1)
  ;
  (void)(true ? bf.y : p->y);
#pragma omp parallel if (true ? bf.y : p->y)
  ;
  (void)(true ? bf.y : p->y);
#pragma acc parallel if (true ? bf.y : p->y)
  ;
  (void)((bf.y, bf.y));
#pragma omp parallel if ((bf.y, bf.y))
  ;
  (void)((bf.y, bf.y));
#pragma acc parallel if ((bf.y, bf.y))
  ;
  (void)((bf.y, bf.y) + 1);
#pragma omp parallel if ((bf.y, bf.y) + 1)
  ;
  (void)((bf.y, bf.y) + 1);
#pragma acc parallel if ((bf.y, bf.y) + 1)
  ;
  (void)((bf.y) - 1);
#pragma omp parallel if ((bf.y) - 1)
  ;
  (void)((bf.y) - 1);
#pragma acc parallel if ((bf.y) - 1)
  ;
  (void)(+bf.y);
#pragma omp parallel if (+bf.y)
  ;
  (void)(+bf.y);
#pragma acc parallel if (+bf.y)
  ;
  (void)(bf.y * 1u);
#pragma omp parallel if (bf.y * 1u)
  ;
  (void)(bf.y * 1u);
#pragma acc parallel if (bf.y * 1u)
  ;
  (void)(bf.y);
#pragma omp parallel if (bf.y)
  ;
  (void)(bf.y);
#pragma acc parallel if (bf.y)
  ;
  (void)(bf.us + 1);
#pragma omp parallel if (bf.us + 1)
  ;
  (void)(bf.us + 1);
#pragma acc parallel if (bf.us + 1)
  ;
  (void)(bf.small + l);
#pragma omp parallel if (bf.small + l)
  ;
  (void)(bf.small + l);
#pragma acc parallel if (bf.small + l)
  ;
  (void)((true ? bf.y : bf.y) + 1);
#pragma omp parallel if ((true ? bf.y : bf.y) + 1)
  ;
  (void)((true ? bf.y : bf.y) + 1);
#pragma acc parallel if ((true ? bf.y : bf.y) + 1)
  ;
  (void)((true ? bf.y : p->small) + 1);
#pragma omp parallel if ((true ? bf.y : p->small) + 1)
  ;
  (void)((true ? bf.y : p->small) + 1);
#pragma acc parallel if ((true ? bf.y : p->small) + 1)
  ;
  (void)((bf.y = 1) + 1);
#pragma omp parallel if ((bf.y = 1) + 1)
  ;
  (void)((bf.y = 1) + 1);
#pragma acc parallel if ((bf.y = 1) + 1)
  ;
  (void)(++bf.y + 1);
#pragma omp parallel if (++bf.y + 1)
  ;
  (void)(++bf.y + 1);
#pragma acc parallel if (++bf.y + 1)
  ;
  (void)(bf.y++ + 1);
#pragma omp parallel if (bf.y++ + 1)
  ;
  (void)(bf.y++ + 1);
#pragma acc parallel if (bf.y++ + 1)
  ;
  (void)((bf.y += 2) + 1);
#pragma omp parallel if ((bf.y += 2) + 1)
  ;
  (void)((bf.y += 2) + 1);
#pragma acc parallel if ((bf.y += 2) + 1)
  ;
  (void)(bf.e + 1);
#pragma omp parallel if (bf.e + 1)
  ;
  (void)(bf.e + 1);
#pragma acc parallel if (bf.e + 1)
  ;
  return 0;
}
