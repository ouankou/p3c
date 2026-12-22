/* Text between a struct head and its opening brace, or between a function
   declarator and its body, precedes the body: it prints after the head, in
   source order. */
struct rex_bh_c_struct
/* rex_bh_c_struct_comment */
#pragma rex_bh_c_struct_pragma
{
  int rex_bh_c_struct_member;
};

typedef struct rex_bh_c_typedef
#pragma rex_bh_c_typedef_pragma
/* rex_bh_c_typedef_comment */
{
  int rex_bh_c_typedef_member;
} rex_bh_c_typedef_name;

int rex_bh_c_function(void)
/* rex_bh_c_function_comment */
#pragma rex_bh_c_function_pragma
/* rex_bh_c_function_after_pragma */
{
  return 0;
}

/* A macro can spell a struct's head and body together. */
#define REX_BH_C_MACRO_STRUCT                                                  \
  struct {                                                                     \
    int value;                                                                 \
  }
typedef REX_BH_C_MACRO_STRUCT rex_bh_c_macro_type;
