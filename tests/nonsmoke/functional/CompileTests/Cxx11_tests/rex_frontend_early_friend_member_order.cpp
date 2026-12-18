# 1 "rex_frontend_early_friend_member_order.cpp"
// The forward-declared specialization is populated first, which translates
// `L::id` and its friend template before `L` is populated.  That friend
// redeclares one inside `L`, so it is attached to `L` early; populating `L`
// must still keep it after `public:`, where the definition of `L::_Impl`
// then places the `_Impl` declaration by source position.
# 1 "/usr/include/rex_early_friend.h" 1 3
namespace N {
  template <typename C> class cvt;
  template <> class cvt<char>;
  class L {
  public:
    class id;
    class _Impl;
    template <typename F> friend const F *try_use(const L &) noexcept;
    bool ok() const { return impl != nullptr; }

  private:
    _Impl *impl;
  };
  class L::id {
    friend class L;
    friend class L::_Impl;
    template <typename F> friend const F *try_use(const L &) noexcept;
    mutable unsigned index;
  };
  class L::_Impl {
    friend class L;
    template <typename F> friend const F *try_use(const L &) noexcept;
    int refs;
  };
  template <> class cvt<char> {
  public:
    static L::id id;
  };
} // namespace N
# 38 "rex_frontend_early_friend_member_order.cpp" 2

int main() {
  N::L *p = nullptr;
  return p != nullptr && p->ok() ? 1 : 0;
}
