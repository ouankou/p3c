// Text between a class or namespace head and its opening brace, or between a
// function declarator and its body, precedes the body: it prints after the
// head, in source order.
namespace rex_bh_namespace
// rex_bh_namespace_comment
#pragma rex_bh_namespace_pragma
{
struct rex_bh_class
// rex_bh_class_comment
#pragma rex_bh_class_pragma
/* rex_bh_class_after_pragma */
{
  struct rex_bh_nested
  // rex_bh_nested_comment
  {
    int rex_bh_nested_member;
  };
  int rex_bh_class_member;
};

template <typename T>
struct rex_bh_template
// rex_bh_template_comment
#pragma rex_bh_template_pragma
{
  T rex_bh_template_member;
};

template <>
struct rex_bh_template<int>
// rex_bh_specialization_comment
#pragma rex_bh_specialization_pragma
{
  int rex_bh_specialization_member;
};

template <typename T>
struct rex_bh_template<T *>
// rex_bh_partial_comment
#pragma rex_bh_partial_pragma
{
  T *rex_bh_partial_member;
};

struct rex_bh_embedded
/* rex_bh_embedded_comment */
{
  int rex_bh_embedded_member;
} rex_bh_embedded_variable;
} // namespace rex_bh_namespace

int rex_bh_function()
#pragma rex_bh_function_pragma
// rex_bh_function_comment
{
  struct rex_bh_local
  // rex_bh_local_comment
#pragma rex_bh_local_pragma
  {
    int rex_bh_local_member;
  } rex_bh_local_variable;
  rex_bh_local_variable.rex_bh_local_member = 0;
  return rex_bh_local_variable.rex_bh_local_member;
}
