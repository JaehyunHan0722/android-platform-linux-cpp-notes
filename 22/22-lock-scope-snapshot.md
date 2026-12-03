# 22회차 — 잠금 범위와 상태 복사본

## 원리
lock_guard는 선언된 블록을 벗어나면 소멸하고 mutex를 해제한다. 별도의 내부 블록을 사용하면 함수 종료 전에 잠금을 해제할 수 있다. 공유 상태 확인·변경은 충분한 범위로 보호하되 출력 등 후속 작업까지 불필요하게 잠그지 않는다.

Java의 synchronized(lock) 블록 종료와 C++ guard 소멸을 비교할 수 있다. 블록은 새 함수나 스레드가 아니라 지역 변수의 범위와 수명을 정한다.

## 전체 예제
```cpp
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
        }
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
    std::cout << "before: " << before.connected << ", "
              << before.speed << '\n';
    std::cout << "after: " << after.connected << ", "
              << after.speed << '\n';
    return 0;
}
```

```bash
g++ -std=c++17 -Wall -Wextra -pthread snapshot_demo.cpp -o snapshot_demo
./snapshot_demo
```

출력:
```text
before: true, 3
after: false, 0
```

std::boolalpha는 bool을 true/false로 출력한다. getSnapshot은 같은 mutex를 잠근 상태에서 두 값을 복사한다. 동일 mutex를 사용하는 disconnect는 복사 중간에 상태를 변경할 수 없다. 내부 블록이 끝나면 guard는 소멸하지만 바깥 블록의 snapshot은 살아 있어 반환할 수 있다.

반환된 복사본은 복사 당시 상태이며 이후 원본 변경을 자동 반영하지 않는다. 현재 조건 확인 후 원본을 변경하려면 tryStop처럼 조건 확인과 변경을 같은 잠금 안에서 수행한다. bool/int의 값 복사와 달리 포인터 멤버가 있는 구조체는 복사 후 가리키는 객체를 공유할 수 있으므로 별도 검토가 필요하다.

## 질문·답변·피드백
### 1. 잠금 해제 시점과 snapshot 수명
문제:
```cpp
DeviceSnapshot snapshot;
{
    std::lock_guard<std::mutex> guard(mutex);
    snapshot.speed = speed;
} // A
return snapshot; // B
```
잠금이 A/B 중 어디서 해제되는지, A 이후 snapshot을 사용할 수 있는 이유를 설명한다.

첫 답변: “A에서 해제된다.”
피드백: 정확하다. 내부 블록 종료로 guard가 소멸한다. snapshot의 수명 설명은 미답변으로 남았다.

추가 답변: “guard 된 부분이 {} 사이라 A 시점에 종료되기 때문이다.”
피드백: guard 소멸 이유로는 맞지만 snapshot이 살아 있는 이유를 설명해야 한다.

최종 답변: “snapshot은 {} 밖에서 선언되어 {} 내부의 guard와 상관없이 사용될 수 있다.”
피드백: 정확하다. snapshot은 바깥 블록에 선언되어 내부 블록 종료 이후에도 사용할 수 있다. 이 예제의 자동 지역 변수 수명은 사용 위치가 아니라 선언된 블록을 기준으로 이해한다.

### 2. 원본 연결 해제 후 복사본 값
문제: snapshot.connected가 true인 복사본을 얻은 뒤 state.disconnect()를 호출하면 snapshot.connected는 무엇인지, 이 복사본으로 현재 연결 상태를 판단할 수 있는지 설명한다.

제출 답변: “snapshot.connected = false. 그렇지 않다. 이후 disconnected가 실행됐으니 false다.”
피드백: 원본은 false가 되지만 snapshot.connected는 여전히 true다. disconnect는 state의 멤버만 변경한다. 복사본의 true만으로 원본이 현재 연결되었다고 판단하면 안 된다.

| 대상 | 해제 전 | 해제 후 |
|---|---|---|
| 원본 state의 connected | true | false |
| 복사본 snapshot.connected | true | true |

### 3. 잠금 안에서 복사하고 밖에서 출력
제출 코드:
```cpp
std::lock_guard<std::mutex> guard(mutex);
copiedSpeed = speed;
```
피드백: 정확하다. 주어진 내부 블록에 넣으면 출력 전에 잠금이 해제된다.

```cpp
void printSpeed()
{
    int copiedSpeed = 0;
    {
        std::lock_guard<std::mutex> guard(mutex);
        copiedSpeed = speed;
    }
    std::cout << copiedSpeed << '\n';
}
```

공유 멤버 speed 대신 지역 복사본을 출력하므로 원본의 이후 변경은 copiedSpeed에 영향을 주지 않는다.

