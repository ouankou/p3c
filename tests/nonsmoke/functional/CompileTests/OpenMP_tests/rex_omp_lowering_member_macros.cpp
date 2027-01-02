// Macros whose text has names of members.  In a region they need the object of
// the function around it.

struct rex_base {
  int depth = 8;
  int levels[2] = {5, 6};
  static int shared;
};
int rex_base::shared = 2;

struct rex_part {
  int value = 4;
  int depth = 70;
};

#define REX_VALUE value
#define REX_DEPTH depth
#define REX_NESTED REX_VALUE
#define REX_ID(x) x
#define REX_NEXT(x) ((x) + 1)
#define REX_LEVELS levels
#define REX_SHARED shared
#define REX_PART part
#define REX_SCALE scale
#define REX_THIS this

struct rex_item : rex_base {
  int value = 3;
  rex_part part;

  int scale(int n) const { return n * value; }

  int values(int n) {
    int sum = 0;
#pragma omp parallel num_threads(1)
    {
      sum += REX_VALUE + REX_NESTED * 10 + REX_ID(value) * 100 + REX_NEXT(n);
    }
    return sum;
  }

  int changes(int n) {
#pragma omp parallel num_threads(1)
    {
      REX_VALUE = n;
      REX_NESTED += 2;
      REX_DEPTH *= 2;
      REX_LEVELS[1] = REX_VALUE;
      REX_PART.REX_VALUE = REX_NEXT(REX_DEPTH);
    }
    return value + depth * 10 + levels[1] * 1000 + part.value * 10000;
  }

  int inherited() {
    int sum = 0;
#pragma omp parallel num_threads(1)
    {
      sum += REX_DEPTH + REX_LEVELS[0] * 10 + REX_SHARED * 100;
      sum += REX_ID(REX_LEVELS[REX_SHARED - 1]) * 1000;
    }
    return sum;
  }

  int objects() {
    int sum = 0;
    rex_part other;
    other.value = 6;
#pragma omp parallel num_threads(1)
    {
      sum += REX_THIS->REX_VALUE + other.REX_VALUE * 10;
      sum += REX_PART.REX_DEPTH * 100 + REX_THIS->REX_PART.REX_VALUE * 10000;
    }
    return sum;
  }

  int calls(int n) {
    int sum = 0;
#pragma omp parallel num_threads(1)
    {
      int *address = &REX_VALUE;
      sum += REX_SCALE(n) + REX_ID(REX_SCALE(REX_VALUE)) * 10;
      sum += *address * 1000;
    }
    return sum;
  }
};

static int failures = 0;

static void rex_check(int result, int expected) {
  if (result != expected)
    ++failures;
}

int main() {
  rex_check(rex_item().values(5), 3 + 30 + 300 + 6);
  rex_check(rex_item().changes(5), 7 + 160 + 7000 + 170000);
  rex_check(rex_item().inherited(), 8 + 50 + 200 + 6000);
  rex_check(rex_item().objects(), 3 + 60 + 7000 + 40000);
  rex_check(rex_item().calls(5), 15 + 90 + 3000);
  return failures;
}
