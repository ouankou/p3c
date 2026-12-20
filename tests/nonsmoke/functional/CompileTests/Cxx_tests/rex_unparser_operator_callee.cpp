struct rex_number {
  int value;
  rex_number operator+(const rex_number &other) const {
    return {value + other.value};
  }
  rex_number operator-() const { return {-value}; }
};

rex_number operator*(const rex_number &lhs, const rex_number &rhs) {
  return {lhs.value * rhs.value};
}

int main() {
  rex_number a{2};
  rex_number b{3};
  rex_number sum = a + b;
  rex_number negated = -a;
  rex_number product = a * b;
  return sum.value + negated.value + product.value - 9;
}
