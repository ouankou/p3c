// Every attribute of a variable or a field takes effect in the output.
#pragma clang diagnostic error "-Wunused-variable"

static int unused_variable __attribute__((unused));
static int used_variable __attribute__((used, aligned(64)));
static _Alignas(32) int aligned_variable;

struct layout {
  char first;
  int second __attribute__((packed));
  int third __attribute__((aligned(16)));
};

_Static_assert(__builtin_offsetof(struct layout, second) == 1, "packed");
_Static_assert(__builtin_offsetof(struct layout, third) == 16, "aligned");
_Static_assert(__alignof__(aligned_variable) == 32, "alignment specifier");
_Static_assert(__alignof__(used_variable) == 64, "alignment attribute");

int main(void) {
  int local __attribute__((unused));
  return aligned_variable;
}
