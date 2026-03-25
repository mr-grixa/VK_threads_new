#pragma once

#include <atomic>
#include <climits>
#include <linux/futex.h>
#include <sys/syscall.h>
#include <unistd.h>


void FutexWait(void* value, int expectedValue) {
    syscall(SYS_futex, value, FUTEX_WAIT_PRIVATE, expectedValue,
            nullptr, nullptr, 0);
}

void FutexWake(void* value, int count) {
    syscall(SYS_futex, value, FUTEX_WAKE_PRIVATE, count,
            nullptr, nullptr, 0);
}


class FutexMutex {
public:
    FutexMutex() : futex_word_(FREE) {}

    FutexMutex(const FutexMutex&) = delete;
    FutexMutex& operator=(const FutexMutex&) = delete;

    void Lock() {
        int expected = FREE;

        if (futex_word_.compare_exchange_strong(
                expected, LOCKED,
                std::memory_order_acquire,  
                std::memory_order_relaxed)) {
            return;
        }

        while (true) {
            int prev = futex_word_.exchange(CONTENDED, std::memory_order_acquire);
            if (prev == FREE) {
                return;  // успели захватить
            }
            FutexWait(&futex_word_, CONTENDED);

        }
    }

    void Unlock() {
        int prev = futex_word_.fetch_sub(1, std::memory_order_release);
        if (prev == LOCKED) {
            return;  
        }

        futex_word_.store(FREE, std::memory_order_release);
        FutexWake(&futex_word_, 1);
    }

private:
    static constexpr int FREE      = 0;
    static constexpr int LOCKED    = 1;
    static constexpr int CONTENDED = 2;

    alignas(int) std::atomic<int> futex_word_;
};


class LockGuard {
public:
    explicit LockGuard(FutexMutex& m) : mutex_(m) { mutex_.Lock(); }
    ~LockGuard() { mutex_.Unlock(); }

    LockGuard(const LockGuard&) = delete;
    LockGuard& operator=(const LockGuard&) = delete;

private:
    FutexMutex& mutex_;
};