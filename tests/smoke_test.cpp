#include <coroutine>
#include <utility>

#include <gtest/gtest.h>

namespace {

struct EagerTask {
    struct promise_type {
        int result = 0;

        EagerTask get_return_object() {
            return EagerTask{std::coroutine_handle<promise_type>::from_promise(*this)};
        }
        std::suspend_never initial_suspend() { return {}; }
        // suspend_always keeps the frame (and promise) alive after co_return,
        // so the caller can still read the result through the handle.
        std::suspend_always final_suspend() noexcept { return {}; }
        void return_value(int value) { result = value; }
        void unhandled_exception() { std::terminate(); }
    };

    explicit EagerTask(std::coroutine_handle<promise_type> h) : handle(h) {}
    EagerTask(const EagerTask&) = delete;
    EagerTask& operator=(const EagerTask&) = delete;
    EagerTask(EagerTask&& other) noexcept : handle(std::exchange(other.handle, {})) {}
    EagerTask& operator=(EagerTask&& other) noexcept {
        if (this != &other) {
            if (handle)
                handle.destroy();
            handle = std::exchange(other.handle, {});
        }
        return *this;
    }
    ~EagerTask() {
        if (handle)
            handle.destroy();
    }

    int result() const { return handle.promise().result; }

    std::coroutine_handle<promise_type> handle;
};

EagerTask Compute() {
    co_return 42;
}

} // namespace

TEST(Smoke, PipelineWorks) {
    EXPECT_EQ(2 + 2, 4);
}

TEST(Smoke, CoroutinesWork) {
    auto task = Compute();
    EXPECT_EQ(task.result(), 42);
}
