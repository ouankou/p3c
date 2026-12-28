// Attributes are written where the source has them.  Many change what a program
// does, so this program returns another number if one is lost.

typedef __SIZE_TYPE__ size_type;
void exit(int status) __attribute__((__noreturn__));

static int calls;

__attribute__((constructor)) static void start(void) { calls += 1; }
static void start_later(void) __attribute__((constructor(200)));
static void start_later(void) { calls *= 10; }
static void start_first(void) __attribute__((constructor(101)));
static void start_first(void) { calls += 2; }

// A cleanup function runs at the end of the scope.
static int closed;
static void close_file(int *file) { closed = closed * 10 + *file; }

static void use_files(void) {
  int first __attribute__((cleanup(close_file))) = 1;
  __attribute__((cleanup(close_file), unused)) int second = 2;
  int third __attribute__((unused)) __attribute__((cleanup(close_file))) = 3;
}

// Sizes and offsets
struct packed_after {
  char tag;
  int value;
} __attribute__((packed));

struct __attribute__((packed)) packed_before {
  char tag;
  int value;
};

typedef struct {
  char tag;
  int value;
} __attribute__((__packed__)) packed_alias;

struct packed_member {
  char tag;
  int value __attribute__((packed));
  unsigned bits : 3 __attribute__((packed));
};

enum small { small_zero, small_one } __attribute__((packed));
typedef enum __attribute__((packed)) { tiny_zero, tiny_one } tiny;

typedef int wide_integer __attribute__((mode(DI)));
int half __attribute__((mode(HI)));

typedef union __attribute__((transparent_union)) {
  int *integer;
  float *real;
} any_pointer;

typedef union {
  int *integer;
  float *real;
} other_pointer __attribute__((__transparent_union__));

static int is_set(any_pointer pointer) { return pointer.integer != 0; }
static int is_unset(other_pointer pointer) { return pointer.integer == 0; }

// Names in the object file
int original(void) { return 40; }
int renamed(void) __attribute__((alias("original")));
int weak_function(void) __attribute__((weak));
extern int weak_variable __attribute__((weak));
static int hidden_name(void) __attribute__((weakref("original")));

int in_section __attribute__((section("p3c_numbers"))) = 5;
__attribute__((section("p3c_numbers"), used)) static int also_in_section = 6;
extern int __start_p3c_numbers[];
extern int __stop_p3c_numbers[];

// Several functions with one name
int __attribute__((overloadable)) twice(int value) { return 2 * value; }
double __attribute__((overloadable)) twice(double value) { return 2 * value; }

// Calls with another convention need the attribute in the caller.
#if defined(__x86_64__)
#define OTHER_CALL __attribute__((ms_abi))
#else
#define OTHER_CALL
#endif
int OTHER_CALL subtract(int left, int right);
int OTHER_CALL subtract(int left, int right) { return left - right; }
static int (*subtract_pointer)(int, int) OTHER_CALL = subtract;

// These only have an effect on messages and optimizations.
__attribute__((format(printf, 2, 3), nonnull(2))) static int
log_message(int level, const char *format, ...) {
  return level + format[0];
}
// Clang only keeps the values of these expressions.
enum { format_position = 2 };
__attribute__((format(printf, format_position, 1 + 2), nonnull(2, 2 - 1)))
static int log_level(const int *level, const char *format, ...) {
  return *level + format[0];
}
static void *get_memory(size_type count, size_type size)
    __attribute__((malloc, alloc_size(1, 2), warn_unused_result));
static void *get_memory(size_type count, size_type size) {
  static char memory[64];
  return count * size <= sizeof memory ? memory : 0;
}
int old_function(void) __attribute__((deprecated("use \"original\"")));
__attribute__((noinline, cold)) static int slow(int value) { return value; }
static inline __attribute__((always_inline)) int fast(int value) {
  return value;
}
__attribute__((const)) static int square(int value) { return value * value; }
__attribute__((noreturn)) static void stop(int status) {
  exit(status);
}

struct annotated {
  int member __attribute__((annotate("a member"))), other;
  int unused_member __attribute__((deprecated));
};
enum levels { level_low, level_old __attribute__((deprecated)) = 4, level_high };

static int parameters(int used, int unused __attribute__((unused)),
                      __attribute__((unused)) int other) {
  return used;
}
static int old_style(used, unused) int used;
int unused __attribute__((unused));
{ return used; }

// Each variable of a declaration has its own attributes.
static int several __attribute__((aligned(32))) = 1,
           plain = 2, __attribute__((unused)) last = 3;
static __attribute__((unused, used)) int both, of_them;

// A macro can have the name of the attribute that it contains.
#define noinline __attribute__((noinline)) static
#define printf __builtin_printf
noinline int next(int value) { return value + 1; }
int print(const char *text, ...) __attribute__((format(printf, 1, 2)));

// The parameters of an old-style definition are between its declarator and its
// body.
__attribute__((visibility("hidden"))) int difference(first, second)
int first;
int second;
{ return first - second; }

int main(void) {
  int failures = 0;
  use_files();
  failures += calls != 21;
  failures += closed != 321;
  failures += sizeof(struct packed_after) != 5;
  failures += sizeof(struct packed_before) != 5;
  failures += sizeof(packed_alias) != 5;
  failures += __builtin_offsetof(struct packed_member, value) != 1;
  failures += sizeof(enum small) != 1;
  failures += sizeof(tiny) != 1;
  failures += sizeof(wide_integer) != 8;
  failures += sizeof half != 2;
  int number = 7;
  failures += !is_set(&number);
  failures += is_unset(&number);
  failures += renamed() != 40;
  failures += weak_function != 0;
  failures += &weak_variable != 0;
  failures += hidden_name() != 40;
  int sum = 0;
  for (int *entry = __start_p3c_numbers; entry != __stop_p3c_numbers; ++entry)
    sum += *entry;
  failures += sum != 11;
  failures += twice(4) != 8 || twice(1.5) != 3;
  failures += subtract(9, 4) != 5;
  failures += subtract_pointer(9, 4) != 5;
  failures += log_message(1, "a%d", 3) != 'a' + 1;
  failures += log_level(&number, "%d", 1) != 7 + 37;
  failures += get_memory(2, 4) == 0;
  failures += slow(1) + fast(2) + square(3) != 12;
  failures += parameters(1, 2, 3) != 1 || old_style(1, 2) != 1;
  failures += sizeof(struct annotated) != 3 * sizeof(int);
  failures += level_high != 5;
  failures += (int)((size_type)&several % 32) != 0 || plain != 2;
  failures += next(4) != 5 || difference(7, 4) != 3;
  if (failures != 0)
    stop(failures);
  return 0;
}
