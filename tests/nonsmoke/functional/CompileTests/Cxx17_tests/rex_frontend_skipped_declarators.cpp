// A declaration can go on in a preprocessor branch that is not compiled.
int first = 1, second = 2
#ifdef REX_MORE_DECLARATORS
    ,
    third = 3
#endif
    ;

int function(int), next_function(int)
#ifdef REX_MORE_DECLARATORS
                       ,
    last_function(int)
#endif
    ;

struct S {
  int field, next_field
#ifdef REX_MORE_DECLARATORS
      ,
      last_field
#endif
      ;
  friend int defined(const S &s) { return s.hidden; }
#define REX_AFTER_DEFINITION 1
  friend int declared(const S &)
#ifdef REX_MORE_DECLARATORS
      ,
      last_declared(const S &)
#endif
      ;

private:
  int hidden = 4;
};

int function(int a) { return a; }
int next_function(int a) { return a + 1; }
int declared(const S &s) { return s.hidden + 1; }

int main() {
  S s;
  s.field = s.next_field = 5;
  return first + second + function(1) + next_function(1) + defined(s) +
             declared(s) + s.field + s.next_field !=
         25;
}
