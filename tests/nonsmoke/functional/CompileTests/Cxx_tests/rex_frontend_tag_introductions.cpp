// Classes that a typedef, a variable, or a member of another class introduces
// before their definition.  In a header, they are translated when main() uses
// them.
namespace app {

typedef struct Record *RecordPointer;
struct Record {
  int number;
  Record *next;
};

typedef struct Counter *CounterPointer;
struct Counter {
  int number;
  Counter *self() { return this; }
  int add(const Counter &other) const { return number + other.number; }
};

typedef struct Cycle *CyclePointer;
struct Cycle {
  int number;
  CyclePointer next;
};

typedef struct Second *SecondPointer;
struct First {
  Second *second;
  int number;
};
struct Second {
  First *first;
  int number;
};

extern struct Variable *variable;
struct Variable {
  int number;
  Variable *next;
};

struct Owner {
  struct Owned *owned;
  int number;
};
struct Owned {
  int number;
  Owned *next;
  Owner *owner;
};

struct Outer {
  struct {
    struct Deep *deep;
  } inner;
  int size(struct Parameter *);
};
struct Deep {
  int number;
  struct Deep *next;
};
struct Parameter {
  int number;
  Outer outer;
};

} // namespace app

typedef union Mixed *MixedPointer;
union Mixed {
  int number;
  Mixed *next;
};

struct Holder {
  struct Held *held;
};
struct Held {
  int number;
  Holder holder;
};

int main() {
  int failures = 0;

  app::Record record = {1, nullptr};
  record.next = &record;
  app::RecordPointer pointer = record.next;
  failures += pointer->next->number != 1;

  app::Counter counter = {2};
  failures += counter.self()->add(counter) != 4;

  app::Cycle cycle = {3, nullptr};
  cycle.next = &cycle;
  failures += cycle.next->number != 3;

  app::First first = {nullptr, 4};
  app::Second second = {&first, 5};
  first.second = &second;
  failures += second.first->second->number != 5;

  app::Variable variable = {6, nullptr};
  failures += variable.number != 6 || variable.next != nullptr;

  app::Owned owned = {7, nullptr, nullptr};
  app::Owner owner = {&owned, 8};
  owned.owner = &owner;
  failures += owner.owned->owner->number != 8;

  app::Deep deep = {9, nullptr};
  app::Parameter parameter = {10, {{&deep}}};
  failures += parameter.outer.inner.deep->number != 9;

  Mixed mixed;
  mixed.next = nullptr;
  MixedPointer mixed_pointer = &mixed;
  failures += mixed_pointer->next != nullptr;

  Held held = {11, {nullptr}};
  held.holder.held = &held;
  failures += held.holder.held->number != 11;
  return failures;
}
