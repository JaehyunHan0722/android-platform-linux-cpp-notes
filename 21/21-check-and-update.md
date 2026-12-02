# 21회차 — 조건 확인과 변경을 함께 잠그기

## 목적과 원리
개별 함수의 스레드 안전성과 여러 호출로 구성된 작업의 안전성을 구분한다. 지켜야 하는 규칙이 “속도 5 미만일 때만 증가”라면 조건 확인부터 증가까지 하나의 잠금 구간으로 보호해야 한다.

각각 잠그는 getSpeed와 increaseSpeed를 연속 호출하면 초기 속도 4에서 두 스레드가 모두 조건을 통과하고 4 → 5 → 6으로 증가할 수 있다. 각 접근에 데이터 레이스가 없어도 논리적 오류가 생길 수 있다.

Java에서도 synchronized getter와 증가 메서드를 따로 호출하면 같은 문제가 발생한다. 조건 확인과 변경을 하나의 synchronized 메서드 안에 둔다.

## 전체 예제
```cpp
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
```

```bash
g++ -std=c++17 -Wall -Wextra -pthread speed_limit.cpp -o speed_limit
./speed_limit
```

출력: speed: 5

먼저 잠금을 획득한 스레드는 4를 5로 바꾸고 true를 반환한다. 다음 스레드는 5를 확인하고 변경 없이 false를 반환한다. 어느 스레드가 먼저 획득하는지는 보장되지 않는다. 중간 return에서도 guard가 소멸하며 잠금을 해제한다. tryIncreaseSpeed라는 이름은 증가 성공 여부를 반환한다는 의미이며, 잠금을 기다리지 않는다는 뜻이 아니다.

## 연습 질문·제출 답변·피드백
### 1. 개별 잠금에도 속도가 6이 될 수 있는 이유
제출 답변:
> getSpeed() 때 잠금 - 읽기 - 해제가 되고 increaseSpeed()가 잠금 하기 전 시점에, 두 번째 함수의 getSpeed()가 실행될 경우 < 5 조건이 true로 될 수 있기 때문에 결과적으로 6이 될 수 있다.

피드백: 정확하다. “두 번째 함수”보다는 “두 번째 스레드”가 정확한 표현이다. 두 스레드 모두 4를 확인하고 조건을 통과한 뒤 증가를 차례로 실행할 수 있다. 조건 확인과 증가 사이의 잠금 해제가 핵심이다.

### 2. 속도가 5인 경우 반환값·속도·잠금
제출 답변:
> 반환값은 false. 속도는 5로 유지. return false가 실행될 경우 잠금은 해제된다.

피드백: 모두 정확하다. return으로 스코프를 나가면 guard의 소멸자가 mutex를 해제한다.

### 3. 연결된 경우에만 속도를 0으로 만드는 tryStop
제출 코드:
```cpp
bool tryStop()
{
    std::lock_guard<std::mutex> guard(mutex);
    if (!connected)
        return false;

    speed = 0;
    return true;
}
```

피드백: 정확하다. 연결 확인과 속도 변경이 같은 잠금 구간 안에 있다. connected를 변경하는 다른 함수도 같은 mutex를 사용한다는 조건에서, 확인과 변경 사이에 다른 스레드가 연결 상태를 바꿀 수 없다. 단일 if 문장의 중괄호 생략은 올바른 문법이다.

## 추가 질문과 답변
### Java의 synchronized(new Object())와 같은가? mutex가 count를 어떻게 보호하는가?
매번 새 객체를 만드는 synchronized(new Object())와는 다르다. 여러 스레드가 같은 lock 객체를 공유해야 한다.

```java
private final Object lock = new Object();
private int count = 0;

void recordEvent() {
    synchronized (lock) {
        count++;
    }
}
```

같은 Counter 객체의 위 메서드를 여러 스레드가 호출하면 같은 모니터를 사용한다. 호출마다 새 Object를 만들면 서로 다른 잠금이므로 공유 count를 보호하지 못한다.

C++에서도 std::ref(mutex)로 같은 원본을 전달한다. 각 호출의 guard는 별개지만 잠금 대상 mutex는 하나다. 읽기·계산·저장을 한 스레드씩 수행한다. mutex는 앞선 스레드의 변경을 이후 잠금을 획득한 스레드가 볼 수 있도록 동기화한다. 잠금을 무시한 접근까지 막아 주지는 않는다.

### lock 객체나 mutex는 의미 없는 표시인가? 함수 진입을 막는가?
Java의 일반 객체에는 synchronized가 사용하는 모니터가 연결된다. C++ mutex는 잠금·해제를 위한 동기화 객체다. 단순한 표시가 아니다.

함수 전체의 진입을 자동으로 막지 않는다. 여러 스레드가 함수에 들어온 뒤 guard 생성 중 잠금 획득 지점에서 기다릴 수 있다. 보호되는 범위는 잠금 획득부터 해제까지다. 서로 다른 함수도 같은 mutex를 사용하면 서로 기다리며, 같은 함수라도 다른 mutex를 사용하면 서로를 막지 못한다.

### 잠금 해제 순간 여러 스레드가 동시에 시도하면? 순서는 보장되는가?
동시에 획득을 시도할 수 있지만 한 번에 하나만 성공한다. 실제 구현은 원자적 연산과 필요에 따라 운영체제 대기·깨우기 기능 등을 사용한다. 단순한 bool 확인 후 대입으로는 구현할 수 없다.

std::mutex와 Java synchronized는 일반적인 선착순 진입을 보장하지 않는다. 먼저 생성된 스레드나 먼저 기다린 스레드가 반드시 먼저 획득하지 않는다. 상호 배제와 실행 순서 보장은 다르다. 순서가 필요하면 요청 큐와 단일 처리 스레드 등의 별도 설계가 필요하다.

## 적용 범위
여기서 보호하는 것은 같은 프로세스의 사용자 공간 메모리 상태다. mutex가 실제 장비 명령 성공이나 하드웨어 동작 완료를 보장하지 않는다.

