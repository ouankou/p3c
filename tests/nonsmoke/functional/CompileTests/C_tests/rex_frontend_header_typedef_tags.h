#ifndef REX_FRONTEND_HEADER_TYPEDEF_TAGS_H
#define REX_FRONTEND_HEADER_TYPEDEF_TAGS_H

/* A typedef that introduces a tag, which is defined later. */
typedef struct file_s *file_p;
struct file_s {
  int length;
  struct file_s *next;
};

typedef union mixed_u mixed;
union mixed_u {
  int integer;
  char bytes[sizeof(int)];
};

typedef struct unused_s *unused_p;
struct unused_s {
  int number;
};

typedef struct source_s *source_p;

#endif
