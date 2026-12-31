// Friend declarations of classes that other declarations name before or after
// them.  Each friend declaration stays in its class, and a declaration behind
// it that says `class X` declares the class once more: the friend declaration
// doesn't make the name visible.

// The class is defined after the friend declaration, and a member uses it.
class token {
  friend class source;
  friend class second;
  int secret = 3;
};
class source {
public:
  int get(const token &t) const { return t.secret; }
};
class second {
public:
  source first;
  int get(const token &t) const { return t.secret + 1; }
};
struct task {
  source one;
  source *two;
  second three[2];
};
struct holder {
  struct inner {
    source *pointer;
    source object;
  } member;
};

// Each kind of declaration can name the class before its definition.
class box {
  friend class user;
  friend struct reader;
  friend union either;
  friend class maker;
  int secret = 5;
};
struct uses {
  class user *first;
  class user *second;
  int run(class user *);
  class user *(*same)(class user *);
};
extern struct reader *variable;
typedef union either *pointer;
using alias = union either *;
class maker *make(), *made = nullptr;

class user {
public:
  int get(const box &b) const { return b.secret; }
};
struct reader {
  int get(const box &b) const { return b.secret + 1; }
};
union either {
  int number;
  char letter;
  int get(const box &b) const { return b.secret + 2; }
};
class maker {
public:
  int get(const box &b) const { return b.secret + 3; }
};
reader *variable;
int uses::run(user *u) { return u->get(box()); }
maker *make() {
  static maker object;
  made = &object;
  return made;
}
static user *same(user *u) { return u; }

// The class is declared in a declaration in front of the friend declaration.
class early {
  int run(class visitor *);
  friend class visitor;
  int secret = 7;
};
extern class keeper *kept;
typedef class owner *owned;
class late {
  friend class keeper;
  friend class owner;
  int secret = 8;
};
class visitor {
public:
  int get(const early &e) const { return e.secret; }
};
class keeper {
public:
  visitor first;
  int get(const late &l) const { return l.secret; }
};
class owner {
public:
  keeper first;
  int get(const late &l) const { return l.secret + 1; }
};
int early::run(visitor *v) { return v->get(*this); }
keeper *kept;
struct visits {
  visitor one;
  keeper two;
  owned three;
};

// The same in a namespace, and in class templates.
namespace space {
class token {
  friend class planet;
  int secret = 30;
};
struct task {
  class planet *src;
};
class planet {
public:
  int get(const token &t) const { return t.secret; }
};
} // namespace space
namespace space {
struct more {
  planet object;
};
} // namespace space

template <typename T> class cell {
  T secret = 40;
  friend class opener;
  friend class closer;
};
struct cells {
  class opener *first;
};
template <typename T> struct counted {
  class closer *last;
  T count;
};
class opener {
public:
  template <typename T> T get(const cell<T> &c) const { return c.secret; }
};
class closer {
public:
  int get(const cell<int> &c) const { return c.secret + 1; }
};

// Local classes have friends in the same block.
static int local(int n) {
  class token {
    friend class nearby;
    int secret = 50;

  public:
    token() {}
  };
  class nearby {
  public:
    int get(const token &t) const { return t.secret; }
  };
  struct task {
    nearby one;
  } t;
  return t.one.get(token()) + n;
}

static int errors = 0;
static void check(int value, int expected) { errors += value != expected; }

int main() {
  task t;
  t.two = &t.one;
  check(t.one.get(token()) + t.two->get(token()), 6);
  check(t.three[1].get(token()) + t.three[0].first.get(token()), 7);
  holder h;
  h.member.pointer = &h.member.object;
  check(h.member.pointer->get(token()), 3);

  user u;
  uses all = {&u, &u, same};
  check(all.run(all.first) + all.same(all.second)->get(box()), 10);
  reader r;
  variable = &r;
  check(variable->get(box()), 6);
  either e = {1};
  pointer p = &e;
  alias a = p;
  check(p->get(box()) + a->get(box()), 14);
  check(make()->get(box()) + made->get(box()), 16);

  owner o;
  visits v = {{}, {}, &o};
  kept = &v.two;
  check(v.one.get(early()) + kept->get(late()) + v.three->get(late()), 24);
  check(v.three->first.first.get(early()), 7);

  space::planet s;
  space::task other = {&s};
  space::more third;
  check(other.src->get(space::token()) + third.object.get(space::token()), 60);

  opener open;
  closer close;
  cells c = {&open};
  counted<int> number = {&close, 2};
  check(c.first->get(cell<long>()) + number.last->get(cell<int>()), 81);
  check(number.count + local(1), 53);
  return errors;
}
