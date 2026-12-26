// _Pragma operators, alone and in macros, stay where they take effect.
#define TEXT(...) #__VA_ARGS__
#define PRAGMA(...) _Pragma(TEXT(__VA_ARGS__))
#define PACKED PRAGMA(pack(push, 1))
#define END_PACKED PRAGMA(pack(pop))
#define QUIET(...)                                                             \
  _Pragma("GCC diagnostic push")                                               \
  _Pragma("GCC diagnostic ignored \"-Wunused\"") __VA_ARGS__                   \
  _Pragma("GCC diagnostic pop")
#define UNROLL(N) PRAGMA(clang loop unroll_count(N))
#define INTERLEAVE _Pragma("clang loop interleave_count(2)")
#define NOTHING(...) PRAGMA(__VA_ARGS__)
#define EACH(I, N) for (int I = 0; I < N; ++I)
#define UNROLLED(I, N) UNROLL(2) EACH(I, N)

PACKED struct packed {
  char c;
  int i;
};
END_PACKED struct aligned {
  char c;
  int i;
};
struct member {
  PACKED struct {
    char c;
    int i;
  } packed;
  END_PACKED struct {
    char c;
    int i;
  } aligned;
};
QUIET(static int one(void) { return 1; })
_Pragma("") int zero;
#pragma /* no directive */
#pragma
_Pragma("pack(push, 1)") _Pragma("pack(push, 2)") struct two {
  char c;
  int i;
};
#pragma pack(pop)
_Pragma("pack(pop)")

_Static_assert(sizeof(struct packed) == 1 + sizeof(int), "packed");
_Static_assert(sizeof(struct aligned) == 2 * sizeof(int), "aligned");
_Static_assert(sizeof(((struct member *)0)->packed) == 1 + sizeof(int), "");
_Static_assert(sizeof(((struct member *)0)->aligned) == 2 * sizeof(int), "");
_Static_assert(sizeof(struct two) == 2 + sizeof(int), "two");

int main(void) {
  int sum = 0;
  _Pragma("clang loop unroll(full)")
  for (int i = 0; i < 4; ++i)
    sum += i;
  INTERLEAVE for (int i = 0; i < 4; ++i) sum += i;
  UNROLL(4) EACH(i, 4) sum += i;
  UNROLLED(i, 4) { sum += i; }
  _Pragma(" ") sum += zero;
  NOTHING() sum += zero;
  _Pragma("/* no directive */") sum += zero;
#pragma // no directive
  if (sum == 24)
    UNROLLED(i, 4) sum += i;
  else
    UNROLL(2) for (int i = 0; i < 4; ++i) sum = 0;
  EACH(i, 4) EACH(j, 2) sum += j;
  QUIET(int unused = 3; sum += unused;)
  _Pragma("GCC diagnostic push") _Pragma("GCC diagnostic pop") sum += one();
  switch (sum) {
  case 38:
    QUIET(sum += ({ _Pragma("GCC diagnostic push") int two = 2;
                    _Pragma("GCC diagnostic pop") two; });)
    break;
  default: { _Pragma("GCC diagnostic push") }
    _Pragma("GCC diagnostic pop") break;
  }
#line 100 "elsewhere.c"
#pragma GCC diagnostic push
#pragma GCC diagnostic pop
  _Pragma("GCC diagnostic push") _Pragma("GCC diagnostic pop") return sum != 40;
}
