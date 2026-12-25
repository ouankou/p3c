// One declaration can declare several friend functions.
#include "rex_frontend_friend_declaration_groups.h"

int header_one(struct rex_header_tag *) { return HeaderClass().value; }

struct Plain {
  // The body needs the friends before the class declares them.
  int early() const { return one(*this) + two(*this); }
  friend int one(const Plain &), two(const Plain &);
  friend int one(const Plain &), two(const Plain &);

private:
  int value = 2;
};
int one(const Plain &plain) { return plain.value + 1; }
int two(const Plain &plain) { return plain.value; }

struct Owner {
  int first();
  int second(int);
};
struct Members {
  friend int Owner::first(), Owner::second(int), *pointer(int), &reference(int);

private:
  int value = 3;
};
int storage = 4;
int Owner::first() { return Members().value; }
int Owner::second(int a) { return Members().value * a; }
int *pointer(int) { return &storage; }
int &reference(int) { return storage; }

template <class T> int full(T);
template <class T> int full_next(T);
struct Specializations {
  friend int full<int>(int), full_next<int>(int);

private:
  int value = 5;
};
template <> int full<int>(int a) { return Specializations().value + a; }
template <> int full_next<int>(int a) { return Specializations().value * a; }

template <class T> int dependent(T *);
template <class T> int dependent_next(T *);
template <class T> struct Dependent {
  friend int dependent<T>(T *), dependent_next<>(T *);

private:
  T value = 6;
};
template <class T> int dependent(T *) { return Dependent<T>().value; }
template <class T> int dependent_next(T *) { return Dependent<T>().value + 1; }

// The functions are defined after the class that declares them exists.
template <class T> struct Instantiated {
  friend int later(Instantiated *), later_next(Instantiated *);
  friend int alone(Instantiated *);

private:
  int value = 7;
};
Instantiated<int> instantiated;
int later(Instantiated<int> *object) { return object->value; }
int later_next(Instantiated<int> *object) { return object->value + 1; }
int alone(Instantiated<int> *object) { return object->value + 2; }

int main() {
  Owner owner;
  int value = 0;
  if (header_one(nullptr) != 1 || Plain().early() != 5)
    return 1;
  if (owner.first() + owner.second(2) != 9 || *pointer(0) + reference(0) != 8)
    return 2;
  if (full(1) + full_next(2) != 16)
    return 3;
  if (dependent(&value) + dependent_next(&value) != 13)
    return 4;
  if (later(&instantiated) + later_next(&instantiated) + alone(&instantiated) !=
      24)
    return 5;
  return 0;
}
