// An outlined function template redeclares the template parameters its body
// can name: those of the source function's lexical template headers.  An
// out-of-line member definition spells its own headers, which may rename the
// class's parameters.
template <class T> struct rex_holder {
  T rex_value;
  T rex_in_class() {
#pragma rose_outline
    { rex_value = rex_value + 1; }
    return rex_value;
  }
  T rex_out_of_line();
  template <class U> U rex_member_in_class(U rex_u) {
#pragma rose_outline
    { rex_u = rex_u + (U)rex_value; }
    return rex_u;
  }
  template <class U> U rex_member_out_of_line(U rex_u);
};

template <class S> S rex_holder<S>::rex_out_of_line() {
  S rex_local = rex_value;
#pragma rose_outline
  { rex_local = rex_local + 2; }
  return rex_local;
}

template <class S>
template <class U>
U rex_holder<S>::rex_member_out_of_line(U rex_u) {
  S rex_local = rex_value;
#pragma rose_outline
  { rex_u = rex_u + (U)rex_local; }
  return rex_u;
}

struct rex_plain {
  int rex_value;
  template <class U> U rex_member_out_of_line(U rex_u);
};

template <class U> U rex_plain::rex_member_out_of_line(U rex_u) {
#pragma rose_outline
  { rex_u = rex_u + (U)rex_value; }
  return rex_u;
}

int main() {
  rex_holder<int> rex_h = {1};
  rex_plain rex_p = {1};
  int rex_sum = rex_h.rex_in_class();                    // 2
  rex_sum += rex_h.rex_out_of_line();                    // 4
  rex_sum += (int)rex_h.rex_member_in_class(1L);         // 3
  rex_sum += (int)rex_h.rex_member_out_of_line(1L);      // 3
  rex_sum += rex_p.rex_member_out_of_line(1);            // 2
  return rex_sum == 14 ? 0 : 1;
}
