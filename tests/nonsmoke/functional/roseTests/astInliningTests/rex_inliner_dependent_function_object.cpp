// A function template calls an object whose type is a template parameter.
// The inliner's cleanup asks whether a local is modified in that template's
// body; the dependent call has no signature yet, so its arguments count as
// exposed.
template <typename Body> void rex_apply(int rex_count, Body rex_body) {
  for (int rex_i = 0; rex_i < rex_count; ++rex_i)
    rex_body(rex_i);
}

static int rex_sum = 0;

int main() {
  rex_apply(4, [](int rex_i) { rex_sum += rex_i; });
  return rex_sum == 6 ? 0 : 1;
}
