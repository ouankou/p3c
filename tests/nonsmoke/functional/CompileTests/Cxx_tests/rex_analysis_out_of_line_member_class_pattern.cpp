// A member class of a class template is a pattern until it is instantiated,
// also when it is defined outside the class template.  Its members' calls
// through a dependent base stay unresolved until instantiation.

template <class T> struct rex_base {
  int flags() { return 1; }
};

template <class T> struct rex_outer : rex_base<T> {
  class rex_sentry;
  int put();
};

template <class T> class rex_outer<T>::rex_sentry {
  rex_outer<T> &os;

public:
  explicit rex_sentry(rex_outer<T> &o) : os(o) {}
  int ok() { return os.flags(); }
  ~rex_sentry() { os.flags(); }
};

template <class T> int rex_outer<T>::put() {
  rex_sentry sentry(*this);
  return sentry.ok();
}

int main() {
  rex_outer<int> out;
  return out.put() - 1;
}
