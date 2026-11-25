# 17회차 — std::thread와 join

## 개념과 필요성

스레드는 프로세스 안에서 코드를 실행하는 흐름이다. 같은 프로세스의 스레드는 메모리 공간을 공유하지만 각자 함수 호출과 지역 변수를 위한 스택을 갖는다. 모든 지역 변수가 자동으로 공유되는 것은 아니다. 같은 객체에 접근하려면 포인터·참조 등의 경로가 필요하며 동시 접근에는 동기화가 필요할 수 있다.

일반 함수 호출은 호출한 스레드에서 실행된다. std::thread worker(doWork)는 새 스레드에서 doWork를 실행한다. Java Thread와 달리 별도 start() 호출 없이 생성 시 실행을 시작한다. 실제 실행 시점은 스케줄링에 달려 있다. 새 프로세스가 생기는 것은 아니다.

## 전체 예제

```cpp
#include <iostream>
#include <thread>

void doWork()
{
    std::cout << "worker: working\n";
}

int main()
{
    std::cout << "main: before start\n";
    std::thread worker(doWork);
    worker.join();
    std::cout << "main: worker finished\n";
    return 0;
}
```

출력 순서: main: before start → worker: working → main: worker finished.

```bash
g++ -std=c++17 -Wall -Wextra -pthread thread_demo.cpp -o thread_demo
./thread_demo
```

-pthread는 Linux GCC에서 스레드 지원을 위한 컴파일·링크 설정을 적용한다.

## 실행 흐름과 수명

메인 스레드는 작업 스레드를 만든 후 join에서 종료를 기다린다. join은 작업을 시작하거나 강제로 종료시키지 않는다. 작업이 이미 끝났다면 완료를 위해 더 기다릴 필요는 없다. 시작 직후 join하면 병행 작업의 이점은 거의 없으며, 생성과 join 사이에서 다른 작업을 할 수 있다.

std::thread는 소멸 시 자동 join하지 않는다. join 또는 detach로 정리되지 않아 joinable인 객체가 소멸하면 std::terminate가 호출된다. 작업 함수가 이미 끝났어도 동일하다. 이번 과정은 join으로 종료를 확인하는 방식으로 진행한다.

Android UI 스레드에서 오래 걸리는 작업을 join하면 UI 스레드가 기다리므로 응답성이 나빠진다. JNI 호출 자체도 별도 스레드를 만들지 않는다.

## 질문·답변·피드백

### 1. 일반 호출과 스레드 생성

질문: A의 doWork()와 B의 std::thread worker(doWork); worker.join();는 어디서 실행되는가? 새 프로세스인가?

사용자 답변: A는 메인 스레드, B는 worker 스레드. B는 새 스레드를 만들고 실행, 종료시키는 코드이며 새 프로세스는 아니다.

피드백: 핵심 정답. A는 정확히는 호출한 스레드에서 실행된다. main에서 호출했다면 메인 스레드다. join은 강제 종료가 아니라 작업 함수가 끝나 스레드가 종료될 때까지 기다리는 함수다.

### 2. 출력 순서

질문: main: worker finished가 작업 출력보다 먼저 나올 수 있는가? 누가 기다리는가?

사용자 답변: 먼저 나올 수 없다. join이 작업 종료까지 기다린 후 출력한다. 기다리는 것은 메인 스레드다.

피드백: 정답. join 이후 코드는 작업 스레드 종료 후 실행된다.

### 3. readSensor 실행

사용자 코드:

```cpp
int main() {
    std::thread worker(readSensor);
    worker.join();
    cout << "done\n";
}
```

피드백: 정답. cout은 using 선언이 없다면 std::cout으로 쓴다. 스타일 정리:

```cpp
int main()
{
    std::thread worker(readSensor);
    worker.join();
    std::cout << "done\n";
    return 0;
}
```

C++ main의 마지막에 도달하면 return 0을 생략해도 같은 의미다.

## 추가 질문 — 함수 이름 뒤에 괄호를 붙이지 않는 이유

readSensor는 실행할 함수를 가리키며 여기서는 함수 포인터로 전달된다. readSensor()는 현재 위치에서 함수를 호출하는 표현이다.

std::thread worker(readSensor)는 새 스레드에서 호출할 함수를 전달한다. std::thread worker(readSensor())는 현재 스레드에서 호출한 반환값을 전달하려는 표현이다. readSensor의 반환형이 void이면 전달할 값이 없어 컴파일 오류이므로 실제 실행 단계에 도달하지 않는다.

Java의 new Thread(() -> readSensor())는 람다로 나중에 실행할 작업을 전달한다. 람다 생성 시 readSensor가 즉시 실행되는 것은 아니다.

매개변수가 있다면 함수와 인수를 구분하여 전달한다.

```cpp
void readSensor(int sensorId)
{
    std::cout << "sensor: " << sensorId << '\n';
}

// 새 스레드에서 readSensor(3)을 실행
std::thread worker(readSensor, 3);
worker.join();
```
