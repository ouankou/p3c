// New statements in scopes that are written from their tokens.  See
// rex_unparser_token_new_statements_translator.C.  The unusual spacing shows
// which tokens are kept.
class first_class {
  int   a; // a
public:
  int   b; // b
  // end of the class
}; // behind the class

class last_class {
  int   a; // a
public:
  int   b; // b
  // end of the class
}; // behind the class

namespace first_namespace {
int   a; // a
// end of the namespace
} // behind the namespace

namespace last_namespace {
int   a; // a
// end of the namespace
} // behind the namespace

int first_function(int   n) {
  n   ++; // first
#if 1
  return   n;
#endif
} // behind the function

void last_function(int   n) {
  n   ++; // first
#if 1
  n   --;
#endif
  // end of the function
} // behind the function

struct last_empty_class {};
struct last_class_with_comment {
  // only this
};
namespace last_empty_namespace {}
void last_empty_function() {}

struct removed {
  int   a; // a
  int   gone_b;
  int   c; // c
  int   gone_d;
}; // behind the class
int   gone_e;
int   last_variable; // the last one
