# 19회차 — mutex와 lock_guard로 공유 상태 보호

## 원리

count = count + 1은 읽기·계산·저장을 포함한다. 두 스레드가 일반 int를 동기화 없이 수정하면 데이터 경쟁이며 정의되지 않은 동작이다. 마지막 join은 이미 발생한 경쟁을 해결하지 않는다.

mutex는 mutual exclusion(상호 배제)을 뜻한다. 같은 뮤텍스를 획득한 스레드만 보호 구역을 실행한다. Java에서 같은 lock에 synchronized를 적용하는 것과 목적이 유사하다.

std::lock_guard<std::mutex> guard(mutex)는 생성 시 잠그고 소멸 시 해제한다. guard는 지역 변수 이름이며 잠금 해제 책임을 객체 수명에 연결하는 RAII이다.

## 전체 예제

```cpp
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
    std::thread first(recordEvent, std::ref(count), std::ref(mutex));
    std::thread second(recordEvent, std::ref(count), std::ref(mutex));
    first.join();
    second.join();
    std::cout << "count: " << count << '\n';
    return 0;
}
```

출력은 count: 2이다. 어느 스레드가 먼저 획득할지는 정해지지 않지만 한쪽이 증가를 마치고 해제한 뒤 다른 쪽이 잠그고 증가시킨다. 메인 출력은 두 작업 종료 후이므로 추가 잠금이 필요 없다.

```bash
g++ -std=c++17 -Wall -Wextra -pthread mutex_demo.cpp -o mutex_demo
./mutex_demo
```

## 같은 잠금 규칙

뮤텍스는 변수를 자동 감시하지 않는다. 같은 데이터를 읽고 쓰는 접근들이 같은 잠금 규칙을 따라야 한다. 함수마다 localMutex를 생성하면 각 스레드가 서로 다른 잠금을 사용하므로 보호되지 않는다. 쓰기만 잠그고 동시 읽기는 잠그지 않는 것도 안전하지 않다.

## 연습·답변·피드백

### 1. lock_guard를 제거하고 join만 유지

질문: 두 스레드의 count 증가가 안전하게 2를 보장하는가?

사용자 답변: 보장할 수 없다. 하나의 스레드가 읽고 쓰는 동안 다른 스레드 역시 접근할 수 있어 정확한 값을 보장할 수 없다.

피드백: 정답. 데이터 경쟁은 정의되지 않은 동작이다. 결과가 1 또는 2 중 하나라는 정도로 한정할 수 없다. join은 종료 후 진행을 보장하며 mutex는 실행 중 보호 구역의 상호 배제를 보장한다.

### 2. return과 해제

질문: stopMotor에서 lock_guard 생성, speed = 0, return 실행 시 언제 해제하며 직접 해제가 필요한가?

사용자 답변: return 시 해제된다. 직접 작성할 필요는 없다.

피드백: 정답. 스코프를 벗어나며 guard가 소멸하고 소멸자가 잠금을 해제한다. 함수 끝에 도달해도 동일하다.

### 3. 읽기 보호

질문: int readSpeed(int& speed, std::mutex& mutex)에서 return speed 전에 잠금 코드 작성.

사용자 코드:

```cpp
std::lock_guard<std::mutex> guard(mutex);
```

피드백: 정답. 완성 형태:

```cpp
int readSpeed(int& speed, std::mutex& mutex)
{
    std::lock_guard<std::mutex> guard(mutex);
    return speed;
}
```

잠금 획득 → 반환할 int 값을 읽어 준비 → guard 소멸 및 해제 → 호출자 복귀 순서다. 읽는 순간까지 잠금이 유지된다. 반환형이 int이므로 호출자는 값 복사본을 받으며 이후 원본 변경이 자동 반영되지 않는다.
