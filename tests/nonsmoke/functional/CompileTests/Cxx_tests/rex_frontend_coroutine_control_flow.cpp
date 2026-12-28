#include <coroutine>

// A coroutine whose control flow depends on its awaits and yields
struct generator {
  struct promise_type {
    int current = 0;
    generator get_return_object() {
      return {std::coroutine_handle<promise_type>::from_promise(*this)};
    }
    std::suspend_always initial_suspend() noexcept { return {}; }
    std::suspend_always final_suspend() noexcept { return {}; }
    std::suspend_always yield_value(int value) {
      current = value;
      return {};
    }
    void return_void() {}
    void unhandled_exception() {}
  };
  std::coroutine_handle<promise_type> handle;
  bool next() {
    handle.resume();
    return !handle.done();
  }
};

struct ready {
  int value;
  bool await_ready() const noexcept { return true; }
  void await_suspend(std::coroutine_handle<>) const noexcept {}
  int await_resume() const noexcept { return value; }
};

generator count(int limit) {
  for (int i = co_await ready{1}; i < limit; ++i) {
    if (co_await ready{i % 2} && i > 1)
      co_yield i;
    else
      co_yield -i;
  }
  co_return;
}

int main() {
  int sum = 0;
  generator values = count(5);
  while (values.next())
    sum += values.handle.promise().current;
  values.handle.destroy();
  return sum == -1 - 2 + 3 - 4 ? 0 : 1;
}
