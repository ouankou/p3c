class Counter {
  int value = 1;

public:
  enum { step = 2 };
  int next() { return value += step; }
};
