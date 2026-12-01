#include <functional>
#include <iostream>
#include <mutex>
#include <thread>

void recordEvent(int& count, std::mutex& mutex)
{
    std::lock_guard<std::mutex> guard(mutex);

    count = count + 1;
}

int main()
{
    int count = 0;
    std::mutex mutex;

    std::thread first(
        recordEvent,
        std::ref(count),
        std::ref(mutex)
    );

    std::thread second(
        recordEvent,
        std::ref(count),
        std::ref(mutex)
    );

    first.join();
    second.join();

    std::cout << "count: " << count << '\n';

    return 0;
}
