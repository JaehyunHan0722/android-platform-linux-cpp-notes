#include <functional>
#include <iostream>
#include <mutex>
#include <thread>

class DeviceState
{
private:
    int speed = 0;
    std::mutex mutex;

public:
    void increaseSpeed()
    {
        std::lock_guard<std::mutex> guard(mutex);
        ++speed;
    }

    int getSpeed()
    {
        std::lock_guard<std::mutex> guard(mutex);
        return speed;
    }
};

void runWorker(DeviceState& state)
{
    state.increaseSpeed();
}

int main()
{
    DeviceState state;

    std::thread first(runWorker, std::ref(state));
    std::thread second(runWorker, std::ref(state));

    first.join();
    second.join();

    int snapshot = state.getSpeed();

    state.increaseSpeed();

    std::cout << "snapshot: " << snapshot << '\n';
    std::cout << "current: " << state.getSpeed() << '\n';

    return 0;
}
