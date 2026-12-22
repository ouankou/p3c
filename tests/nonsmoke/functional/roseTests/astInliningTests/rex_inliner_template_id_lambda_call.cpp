// A function whose body calls a namespace-qualified function template with an
// explicit template argument and a lambda is inlined into main.  Copying the
// body copies the lambda's closure type, so the copied call names a new
// specialization and needs its own template-id spelling.
namespace rex_ns {
struct rex_tag {};

template <typename Tag, typename Body>
void rex_apply(int rex_value, Body rex_body) {
  rex_body(rex_value);
}
} // namespace rex_ns

static int rex_sum = 0;

void rex_accumulate() {
  rex_ns::rex_apply<rex_ns::rex_tag>(
      4, [](int rex_value) { rex_sum += rex_value; });
}

int main() {
  rex_accumulate();
  rex_accumulate();
  return rex_sum == 8 ? 0 : 1;
}
