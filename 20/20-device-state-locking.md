# 20회차 — 장비 상태 클래스의 잠금과 작업 단위 보호

## 핵심 개념
공유 상태와 그 상태를 보호하는 mutex를 한 클래스의 private 멤버로 관리한다. 외부의 직접 접근을 막고 멤버 함수에서 잠금 규칙을 적용한다. 클래스 자체가 스레드 안전성을 보장하지는 않는다.

Java의 동일 객체에 대한 synchronized 인스턴스 메서드와 비슷하게, C++에서는 동일 mutex를 lock_guard로 잠근다. guard가 스코프를 벗어나면 자동으로 잠금을 해제한다.

## 예제
```cpp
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
```

```bash
g++ -std=c++17 -Wall -Wextra -pthread device_state.cpp -o device_state
./device_state
```

출력은 snapshot: 2, current: 3이다. 두 스레드는 std::ref를 통해 같은 객체를 사용한다. 잠금으로 보호된 증가를 두 번 완료하면 speed는 2가 된다. snapshot은 반환된 정수 복사본이므로 이후 원본이 3이 되어도 2를 유지한다.

getSpeed는 잠금 상태에서 반환할 값을 읽고, 이후 guard가 소멸한다. mutex를 잠그는 동작 때문에 이 예제에서는 getSpeed에 const를 붙이지 않았다.

멤버 함수 호출 자체는 새 스레드를 생성하지 않는다. 호출한 스레드에서 실행되며, 예제 전체는 같은 프로세스의 사용자 공간에서 동작한다. IPC나 실제 모터 제어는 포함하지 않는다.

## 잠금의 범위
각각 잠그는 getter와 setter를 연속 호출해도 두 호출 전체가 하나의 작업으로 보호되지는 않는다.

```cpp
int current = state.getSpeed();
state.setSpeed(current + 1);
```

초깃값 0에서 가능한 순서:

| 순서 | A | B |
|---|---|---|
| 1 | 0 읽기, 잠금 해제 | |
| 2 | | 0 읽기, 잠금 해제 |
| 3 | 1 저장 | |
| 4 | | 1 저장 |

최종 값은 1이 될 수 있다. 모든 접근이 같은 mutex로 보호되어 데이터 레이스가 없어도 논리적 오류는 가능하다. increaseSpeed는 읽기·계산·저장을 하나의 잠금 구간에 묶어 이 문제를 막는다.

## 연습 질문과 제출 답변·피드백

### 1. 변경 중인 speed를 읽는 getSpeed에서 잠금을 제거해도 안전한가?
제출 답변:
> 안전하지 않다. 읽기만 하는 함수더라도 increaseSpeed의 증가(++)가 실행되기 전 값을 읽을 수 있어 일관성을 보장하지 못한다.

피드백: 안전하지 않다는 결론은 맞다. 그러나 증가 전 값을 읽는 것 자체는 정상일 수 있다. 문제는 쓰기와 읽기가 동기화되지 않아 데이터 레이스가 발생한다는 것이다. C++에서는 정의되지 않은 동작이며 단순히 이전 값 또는 다음 값 중 하나를 읽는다고 보장할 수 없다. 쓰는 쪽만 잠가서는 부족하다.

### 2. getter와 setter가 각각 잠그면 두 번 증가한 결과 2가 보장되는가?
제출 답변:
> mutex로 잠그기 때문에 보장된다. increaseSpeed()는 speed 값을 +1 시키지만 2번 코드는 speed 값을 읽은 후 +1 값으로 재선언한다.

피드백: 2는 보장되지 않는다. getter 종료 시 잠금이 풀리므로 두 스레드가 같은 이전 값 0을 읽고 각각 1을 저장할 수 있다. 읽기부터 변경까지 한 잠금 구간에 포함해야 한다.

int current = ...는 선언과 초기화다. setter 안에서 기존 speed에 값을 넣는 것은 재선언이 아니라 대입이다.

### 3. 같은 mutex로 speed를 0으로 만드는 stop 작성
제출 코드:
```cpp
void stop() {
    std::lock_guard<std::mutex> guard(mutex);
    speed = 0;
}
```

피드백: 정확하다. 기존 mutex로 잠근 상태에서 변경하며 함수 종료 시 guard가 자동으로 잠금을 해제한다.

수업 코드 스타일로 정리:
```cpp
void stop()
{
    std::lock_guard<std::mutex> guard(mutex);
    speed = 0;
}
```

## 기억할 사항
- 읽기 전용 접근도 동시 쓰기가 있다면 동기화해야 한다.
- 함수마다 잠그는 것과 작업 전체를 잠그는 것은 다르다.
- 반환된 정수 복사본은 원본이 바뀌어도 자동 갱신되지 않는다.
- 같은 공유 상태를 보호하는 접근은 같은 mutex를 사용한다.

