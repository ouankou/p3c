// Types in the clauses of directives

typedef unsigned short number;
typedef struct point {
  number x;
  double y;
} point;
struct outer {
  int size;
};
union either {
  char letter;
  long whole;
};
enum shade { dark, light };

int check(void *address, double value) {
  // In C, a tag and a variable can share a name.
  int outer = 3;
  enum shade shade = light;
  (void)(sizeof(number));
#pragma acc parallel if(sizeof(number))
  ;
  (void)(sizeof(point));
#pragma acc parallel if(sizeof(point))
  ;
  (void)(sizeof(struct point));
#pragma acc parallel if(sizeof(struct point))
  ;
  (void)(sizeof(struct outer));
#pragma acc parallel if(sizeof(struct outer))
  ;
  (void)(sizeof(outer));
#pragma acc parallel if(sizeof(outer))
  ;
  (void)(sizeof(union either) + sizeof(enum shade));
#pragma acc parallel if(sizeof(union either) + sizeof(enum shade))
  ;
  (void)(sizeof(shade));
#pragma acc parallel if(sizeof(shade))
  ;
  (void)((number)value);
#pragma acc parallel if((number)value)
  ;
  (void)(((point *)address)->y);
#pragma acc parallel if(((point *)address)->y)
  ;
  (void)(((struct outer *)address)->size);
#pragma acc parallel if(((struct outer *)address)->size)
  ;
  (void)(((const struct outer *)address)->size);
#pragma acc parallel if(((const struct outer *)address)->size)
  ;
  (void)(*(const number *)address + 1);
#pragma acc parallel if(*(const number *)address + 1)
  ;
  (void)((enum shade)outer);
#pragma acc parallel if((enum shade)outer)
  ;
  {
    // This name hides the type.
    char number = 'a';
    (void)(sizeof(number));
#pragma acc parallel if(sizeof(number))
    ;
    (void)((number) - 1);
#pragma acc parallel if((number) - 1)
    ;
  }
  {
    typedef struct point outer;
    struct point {
      char only;
    };
    (void)(sizeof(outer));
#pragma acc parallel if(sizeof(outer))
    ;
    (void)(sizeof(point));
#pragma acc parallel if(sizeof(point))
    ;
    (void)(sizeof(struct point));
#pragma acc parallel if(sizeof(struct point))
    ;
    (void)(((outer *)address)->x);
#pragma acc parallel if(((outer *)address)->x)
    ;
  }
  return outer;
}
