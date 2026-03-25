#include "futex_mutex.hpp"

#include <gtest/gtest.h>
#include <thread>
#include <vector>
#include <atomic>

TEST(FutexMutexTest, BasicLockUnlock) {
    FutexMutex m;
    m.Lock();
    m.Unlock();
}

TEST(FutexMutexTest, LockGuardBasic) {
    FutexMutex m;
    {
        LockGuard lg(m);
    }
    m.Lock();
    m.Unlock();
}

TEST(FutexMutexTest, CounterNoRace) {
    FutexMutex m;
    int counter = 0;
    constexpr int kThreads    = 8;
    constexpr int kIterations = 100'000;

    auto worker = [&]() {
        for (int i = 0; i < kIterations; ++i) {
            LockGuard lg(m);
            ++counter;
        }
    };

    std::vector<std::thread> threads;
    for (int i = 0; i < kThreads; ++i) {
        threads.emplace_back(worker);
    }
    for (auto& t : threads) {
        t.join();
    }

    EXPECT_EQ(counter, kThreads * kIterations);
}

TEST(FutexMutexTest, MutualExclusion) {
    FutexMutex m;
    std::atomic<int> inside{0}; 
    std::atomic<bool> violation{false};
    constexpr int kThreads = 4;

    auto worker = [&]() {
        for (int i = 0; i < 10'000; ++i) {
            m.Lock();

            int n = inside.fetch_add(1) + 1;
            if (n > 1) {
                violation.store(true);
            }
            inside.fetch_sub(1);

            m.Unlock();
        }
    };

    std::vector<std::thread> threads;
    for (int i = 0; i < kThreads; ++i) {
        threads.emplace_back(worker);
    }
    for (auto& t : threads) {
        t.join();
    }

    EXPECT_FALSE(violation.load());
}

TEST(FutexMutexTest, StressTest) {
    FutexMutex m;
    long long counter = 0;
    constexpr int kThreads    = 16;
    constexpr int kIterations = 50'000;

    auto worker = [&]() {
        for (int i = 0; i < kIterations; ++i) {
            LockGuard lg(m);
            ++counter;
        }
    };

    std::vector<std::thread> threads;
    for (int i = 0; i < kThreads; ++i) {
        threads.emplace_back(worker);
    }
    for (auto& t : threads) {
        t.join();
    }

    EXPECT_EQ(counter, (long long)kThreads * kIterations);
}