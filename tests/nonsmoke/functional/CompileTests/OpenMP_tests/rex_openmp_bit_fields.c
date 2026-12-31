// Arithmetic promotes narrow bit-fields to int.
enum color { red };
struct bits {
  int x : 3;
  unsigned y : 5;
  unsigned long z : 40;
  _Bool b : 1;
  unsigned full : 32;
  unsigned long small : 20;
  enum color e : 2;
  unsigned short us : 9;
};
int run(struct bits bf, const struct bits cbf, struct bits *p, long l) {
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
  (void)(1 ? bf.y : bf.y);
#pragma omp parallel if (1 ? bf.y : bf.y)
  ;
  (void)(1 ? bf.y : bf.y);
#pragma acc parallel if (1 ? bf.y : bf.y)
  ;
  (void)(1 ? bf.y : 1);
#pragma omp parallel if (1 ? bf.y : 1)
  ;
  (void)(1 ? bf.y : 1);
#pragma acc parallel if (1 ? bf.y : 1)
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
  (void)(bf.e + 1);
#pragma omp parallel if (bf.e + 1)
  ;
  (void)(bf.e + 1);
#pragma acc parallel if (bf.e + 1)
  ;
  (void)(bf.e);
#pragma omp parallel if (bf.e)
  ;
  (void)(bf.e);
#pragma acc parallel if (bf.e)
  ;
  return 0;
}
