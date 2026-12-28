// Macros that write several declarations, also of friends and with an
// argument.  Their text ends with the name or the `)` of the macro.

#define FIELDS int first, second;
#define FRIENDS friend int get(short), get(char);
#define VARIABLES(name) int name##_one = 1, name##_two = 2;
#define TYPES typedef int integer, *pointer;

struct user {
  FRIENDS
  FIELDS
  TYPES
  integer third;
};
VARIABLES(global)
int get(short) {
  user u = {1, 2, 3};
  return u.first;
}
int get(char) {
  VARIABLES(local)
  user u = {local_one, local_two, 3};
  user::pointer address = &u.second;
  return *address;
}

int main() {
  return get(static_cast<short>(1)) + get('a') + global_one - global_two - 2;
}
