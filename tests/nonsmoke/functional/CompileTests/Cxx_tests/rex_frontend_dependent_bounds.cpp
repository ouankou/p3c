// Parameters that are pointers to functions, whose own parameters are arrays
// with bounds that name parameters of the template

template <int M> int pointer(int (*function)(int (*)[M])) {
  int rows[1][M] = {};
  rows[0][M - 1] = M;
  return function(rows);
}
template <int M> int reference(int (&function)(int (&)[M])) {
  int row[M] = {M};
  return function(row);
}
template <int M, class T> int deduced(T (&row)[M], int (*next)(T (*)[M])) {
  return next(&row);
}
template <int M> int nested(int (*(*function)(int (*)[M]))(int (*)[M + 1])) {
  int rows[1][M] = {}, longer[1][M + 1] = {};
  longer[0][M] = 7;
  return function(rows)(longer);
}
template <int M = 2, int K = M + 1>
int omitted(int (*function)(int (*)[M], int (*)[K]) = nullptr) {
  return function == nullptr ? K : 0;
}
template <int... M> int pack(int (*...functions)(int (*)[M])) {
  return (int)sizeof...(functions);
}
template <int M>
auto trailing(int (*function)(int (*)[M], int), int (&row)[M])
    -> decltype(function(&row, 1)) {
  return function(&row, 1);
}
template <int M>
int (*returned(int (*function)(int (*)[M]))) [M] {
  static int rows[1][M] = {};
  rows[0][0] = function(rows);
  return rows;
}

// Declared several times, with other names for the parameters
template <int M, class T>
T repeated(T (*function)(T (*)[M]));
template <int K, class U> U repeated(U (*function)(U (*)[K])) {
  U rows[1][K] = {};
  rows[0][K - 1] = K;
  return function(rows);
}

template <int N> struct Row {
  int values[N];
};
template <int M>
int objects(Row<M> (*function)(const Row<M> (*)[M + 1], Row<M + 1> &)) {
  const Row<M> rows[M + 1] = {{{4}}};
  Row<M + 1> row = {};
  return function(&rows, row).values[0];
}

template <int M> struct Table {
  int total;
  Table(int (*function)(int (*)[M])) {
    int rows[1][M] = {};
    rows[0][M - 1] = 8;
    total = function(rows);
  }
  Table(int (*function)(int (*)[M + 1]), int);
  static int inside(int (*function)(int (*)[M])) { return function(nullptr); }
  template <int K> int outside(int (*function)(int (*)[M][K]), int (&row)[K]);
  friend int friendly(Table table, int (*function)(int (*)[M])) {
    return table.total + (function != nullptr);
  }
};
template <int N>
Table<N>::Table(int (*function)(int (*)[N + 1]), int start) : total(start) {
  int rows[1][N + 1] = {};
  total += function(rows);
}
template <int N>
template <int L>
int Table<N>::outside(int (*function)(int (*)[N][L]), int (&row)[L]) {
  int matrix[1][N][L] = {};
  matrix[0][N - 1][L - 1] = row[L - 1];
  return function(matrix);
}

template <int M> int special(int (*)(int (*)[M])) { return 1; }
template <> int special<2>(int (*)(int (*)[2])) { return 2; }
template int special<4>(int (*)(int (*)[4]));

int two(int (*rows)[2]) { return rows != nullptr ? rows[0][1] : 5; }
int three(int (*rows)[3]) { return rows[0][2]; }
int first(int (&row)[2]) { return row[0]; }
int step(int (*rows)[2], int index) { return rows[0][index]; }
int (*choose(int (*)[2]))(int (*)[3]) { return three; }
Row<2> copy(const Row<2> (*rows)[3], Row<3> &) { return (*rows)[0]; }
int corner(int (*rows)[2][3]) { return rows[0][1][2]; }

int main() {
  int row[2] = {3, 6}, longer[3] = {0, 0, 9};
  if (pointer(two) != 2 || reference(first) != 2 || deduced(row, two) != 6)
    return 1;
  if (nested(choose) != 7 || omitted<>() != 3 || pack<2, 3>(two, three) != 2)
    return 2;
  if (trailing(step, row) != 6 || returned(two)[0][0] != 0)
    return 3;
  if (repeated<3>(three) != 3 || objects<2>(copy) != 4)
    return 4;
  Table<2> table(two), other(three, 1);
  if (table.total != 8 || other.total != 1 || Table<2>::inside(two) != 5)
    return 5;
  if (table.outside(corner, longer) != 9 || friendly(table, two) != 9)
    return 6;
  return special(two) == 2 && special(three) == 1 ? 0 : 7;
}
