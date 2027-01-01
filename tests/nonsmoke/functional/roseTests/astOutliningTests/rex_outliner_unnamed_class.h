// Other files include this header, too, so its classes can't get a name.
namespace {
struct base {
  virtual ~base() {}
};
struct derived : base {
  int get() const { return 5; }
};
} // namespace
