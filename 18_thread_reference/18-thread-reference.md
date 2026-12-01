# 18회차 — 스레드 인수의 복사와 참조 전달

## 원리

std::thread는 인수를 내부에 저장해 새 스레드에서 사용한다. int 변수를 일반 인수로 전달하면 값이 복사된다. 호출자의 원본을 수정하려면 함수는 int&로 받고 스레드 생성 시 std::ref로 전달한다. std::ref는 <functional\>에 있다. Java의 int 매개변수도 값 전달이며, C++ 참조 매개변수는 원본의 별칭이다.

## 예제

```cpp
#include <functional>
#include <iostream>
#include <thread>

void changeCopy(int speed)
{
    speed = 7;
    std::cout << "copy inside: " << speed << '\n';
}

void changeOriginal(int& speed)
{
    speed = 7;
}

int main()
{
    int first = 3;
    std::thread copyWorker(changeCopy, first);
    copyWorker.join();
    std::cout << "first: " << first << '\n';
    int second = 3;
    std::thread refWorker(changeOriginal, std::ref(second));
    refWorker.join();
    std::cout << "second: " << second << '\n';
    return 0;
}
```

출력: copy inside: 7, first: 3, second: 7.

```bash
g++ -std=c++17 -Wall -Wextra -pthread thread_argument.cpp -o thread_argument
./thread_argument
```

changeCopy는 복사본을 수정하므로 first가 유지된다. changeOriginal의 speed는 second의 별칭이며 대입이 원본을 바꾼다. int&를 받는 함수에 std::thread worker(changeOriginal, second)처럼 전달하면 이 예제는 컴파일되지 않는다.

## 수명과 동기화

std::ref는 수명을 연장하거나 동시 접근을 안전하게 만들지 않는다. 예제에서는 원본이 작업 종료까지 살아 있고 메인 스레드는 join 이후 읽는다. join은 작업 완료와 이전 변경을 이후 코드에 반영하도록 동기화한다.

작업이 쓰는 int를 메인 스레드가 동기화 없이 읽으면 데이터 경쟁이며 정의되지 않은 동작이다. 단순히 이전 값 또는 새 값 중 하나가 출력된다고 볼 수 없다. join 전에 읽다가 나중에 join한다고 앞선 경쟁이 해결되지는 않는다.

## 질문·사용자 답변·피드백

### 1. 복사값 변경

질문: resetCopy(int speed)가 speed = 0을 실행한다. 원본 speed가 5이고 std::thread worker(resetCopy, speed); worker.join(); 이후 원본은?

사용자 답변: join 이후 여전히 5이다. 참조값이 아닌 복사값을 전달했기 때문에 0으로 바뀌지 않는다.

피드백: 정답. join은 종료 대기와 동기화를 할 뿐 복사본을 원본에 대입해 주지 않는다.

### 2. 원본 수정

질문: stopMotor(int& speed)로 원본을 0으로 바꾸고 기다리는 두 줄 작성.

사용자 코드:

```cpp
std::thread worker(stopMotor, std::ref(speed));
worker.join();
```

피드백: 정답. std::ref와 int&가 원본 참조를 연결한다. join 이후 원본은 0이다.

### 3. join 전 읽기

질문: 작업 스레드에서 stopMotor로 원본을 수정하고 join 전에 출력하면 안전한가?

사용자 답변: join 전에 speed를 읽으므로 안전하지 않다. 출력문을 join 밑으로 옮겨야 한다.

피드백: 정답. std::ref는 접근 순서를 조정하지 않는다. 수정 완료 후 읽도록 다음 순서로 작성한다.

```cpp
std::thread worker(stopMotor, std::ref(speed));
worker.join();
std::cout << speed << '\n';
```
