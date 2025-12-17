#pragma once

#include <atomic>
#include <functional>
#include <thread>
#include <vector>

#include "common.hpp"
#include "thread-safe_queue.hpp"

namespace rmtwork {

class Consumer {
public:
    Consumer(UserCallback clb, size_t thr_count);
    ~Consumer();

private:
    size_t thr_count_;
    std::vector<std::thread> thr_pool_;
    std::atomic_bool running_;
    UserCallback clb_;
};
}  // namespace rmtwork

// // Driver code
// int main()
// {
//     TSQueue<int> q;

//     // Push some data
//     q.push(1);
//     q.push(2);
//     q.push(3);

//     // Pop some data
//     std::cout << q.pop() << std::endl;
//     std::cout << q.pop() << std::endl;
//     std::cout << q.pop() << std::endl;

//     return 0;
// }