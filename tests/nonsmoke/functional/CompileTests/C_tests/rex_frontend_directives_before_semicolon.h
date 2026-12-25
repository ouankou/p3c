#ifndef REX_FRONTEND_DIRECTIVES_BEFORE_SEMICOLON_H
#define REX_FRONTEND_DIRECTIVES_BEFORE_SEMICOLON_H

// Included from several headers, and without declarations.
#include <pthread.h>
#include <signal.h>
#include <time.h>

extern void in_header(int *b) __attribute__((__noinline__))
#ifndef NOT_DEFINED
    __attribute__((__weak__))
#endif
    ;

// Members without a name.
struct unnamed_members {
  int a;
  union {
    int b;
    long c;
  };
  __extension__ struct {
    int d;
  };
};

#endif
