#include <iostream>
#include <mutex>

struct DeviceSnapshot
{
    bool connected = false;
    int speed = 0;
};

class DeviceState
{
private:
    bool connected = true;
    int speed = 3;
    std::mutex mutex;

public:
    DeviceSnapshot getSnapshot()
    {
        DeviceSnapshot snapshot;

        {
            std::lock_guard<std::mutex> guard(mutex);

            snapshot.connected = connected;
            snapshot.speed = speed;
        } // 잠금 해제

        return snapshot;
    }

    void disconnect()
    {
        std::lock_guard<std::mutex> guard(mutex);

        connected = false;
        speed = 0;
    }
};

int main()
{
    DeviceState state;

    DeviceSnapshot before = state.getSnapshot();

    state.disconnect();

    DeviceSnapshot after = state.getSnapshot();

    std::cout << std::boolalpha;

    std::cout << "before: "
              << before.connected << ", "
              << before.speed << '\n';

    std::cout << "after: "
              << after.connected << ", "
              << after.speed << '\n';

    return 0;
}
