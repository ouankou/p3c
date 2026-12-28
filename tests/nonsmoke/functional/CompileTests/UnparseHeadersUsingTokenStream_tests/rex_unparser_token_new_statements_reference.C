// New statements in scopes that are written from their tokens.  See
// rex_unparser_token_new_statements_translator.C.  The unusual spacing shows
// which tokens are kept.
class first_class {
int new1;
  int   a; // a
public:
  int   b; // b
  // end of the class
}; // behind the class

class last_class {
  int   a; // a
public:
  int   b; // b
int new2;
  // end of the class
}; // behind the class

namespace first_namespace {
int new3;
int   a; // a
// end of the namespace
} // behind the namespace

namespace last_namespace {
int   a; // a
int new4;
// end of the namespace
} // behind the namespace

int first_function(int   n) {
int new5;
  n   ++; // first
#if 1
  return   n;
#endif
} // behind the function

void last_function(int   n) {
  n   ++; // first
#if 1
  n   --;
int new6;
#endif
  // end of the function
} // behind the function

struct last_empty_class {
int new7;
};
struct last_class_with_comment {
int new8;
  // only this
};
namespace last_empty_namespace {
int new9;
}
void last_empty_function() {
int new10;
}

struct removed {
  int   a; // a
  
  int   c; // c
  
}; // behind the class

int   last_variable; // the last one
