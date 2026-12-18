// A narrow character literal whose value does not fit a signed plain char,
// such as '\xff', is stored sign-extended by Clang.  The frontend must read
// it at the width and signedness of the literal's type.

static_assert(sizeof('\xff') == 1, "a narrow character literal has type char");
static_assert('\xff' == static_cast<char>(0xff),
              "a narrow character literal keeps its char value");

int narrow_character_literal_value() {
  const char high = '\x80';
  const char all_bits = '\xff';
  return static_cast<int>(sizeof('\xff')) + high + all_bits;
}
