#include <functional>
#include <iostream>
#include <mutex>
#include <thread>

class DeviceState
{
private:
    int speed = 4;
    std::mutex mutex;

public:
    bool tryIncreaseSpeed()
    {
        std::lock_guard<std::mutex> guard(mutex);

        if (speed >= 5)
        {
            return false;
        }

        ++speed;
        return true;
    }

    int getSpeed()
    {
        std::lock_guard<std::mutex> guard(mutex);
        return speed;
    }
};

void requestIncrease(DeviceState& state)
{
    state.tryIncreaseSpeed();
}

int main()
{
    DeviceState state;

    std::thread first(requestIncrease, std::ref(state));
    std::thread second(requestIncrease, std::ref(state));

    first.join();
    second.join();

    std::cout << "speed: " << state.getSpeed() << '\n';

    return 0;
}
