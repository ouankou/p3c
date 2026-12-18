// A parenthesized initializer list gives an array of unknown bound its bound.
// The declarator spells T[] and the initializer constructs T[N].
typedef int UnknownBound[];

int paren_list_array_unknown_bound() {
  int deduced[](1, 2, 3);
  int known[3](4, 5);
  UnknownBound through_typedef(6, 7);
  return deduced[2] + known[1] + through_typedef[1];
}
