#ifndef REX_FRONTEND_SIGNATURE_TAGS_H
#define REX_FRONTEND_SIGNATURE_TAGS_H

// The tags of these prototypes are not the ones defined after them.
struct operations {
  int (*open)(struct node *, struct file *);
  int (*close)(struct node *);
};
extern int (*header_handler)(struct file *);
typedef int (*header_callback)(struct node *, struct node *);

struct node {
  int number;
};
struct file {
  int flags;
};

// Definitions inside prototypes.
struct with_prototype {
  int (*member)(struct written_in_member { int a; } *);
};
int header_function(int (*)(enum written_in_parameter { in_parameter = 3 } *));

#endif
