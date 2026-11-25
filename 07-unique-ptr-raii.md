# 7회차 — unique_ptr와 동적 메모리의 자동 정리

Android 플랫폼·네이티브 서비스·Linux C++ 과정

## 1. 동적 객체와 소유권

소유권은 객체를 유지하고 마지막에 정리할 책임을 뜻한다. 주소를 알고 객체에 접근하는 것과 정리 책임을 갖는 것은 다르다.

```cpp
void checkSpeed()
{
    int* p = new int(3);
    if (*p > 2)
    {
        return;
    }
    delete p;
}
```

위 코드에서는 조기 return으로 delete를 건너뛴다. 지역 포인터 p는 사라지지만 동적으로 생성한 int는 해제되지 않아 메모리 누수가 발생한다.

## 2. unique_ptr와 RAII

RAII(Resource Acquisition Is Initialization)는 자원의 수명을 관리 객체의 수명과 연결하는 방식이다. std::unique_ptr는 대상 객체를 단독 소유하며, 자신의 소멸자에서 소유한 객체를 정리한다.

```cpp
#include <memory>

void checkSpeed()
{
    std::unique_ptr<int> p = std::make_unique<int>(3);
    if (*p > 2)
    {
        return;
    }
}
```

return으로 함수를 나가도 지역 변수 p의 소멸자가 실행되어 int를 해제한다. Java GC가 나중에 수거하는 방식과 달리, 이 예제에서는 범위를 벗어나는 시점에 정리가 이루어진다. Java의 try-with-resources와 자원 정리 책임을 묶는다는 점에서 비교할 수 있다.

| 표현 | 의미 |
| --- | --- |
| std::unique_ptr<int> | int를 소유하는 스마트 포인터 자료형 |
| std::make_unique<int>(3) | 값이 3인 int를 동적으로 생성하여 소유하는 unique_ptr를 반환 |
| p | 소유권을 관리하는 객체 |
| *p | 관리 대상 int에 접근 |

make_unique는 C++14부터 제공된다. 예제는 C++17로 컴파일할 수 있다. unique_ptr가 소유하는 객체를 직접 delete하면 안 된다. unique_ptr는 복사할 수 없으며 소유권 이동은 가능하다.

## 3. 객체 생성·정리 실행 흐름

```cpp
#include <iostream>
#include <memory>

class MotorState
{
public:
    int speed = 0;

    MotorState()
    {
        std::cout << "created\n";
    }

    ~MotorState()
    {
        std::cout << "destroyed\n";
    }
};

void checkMotor()
{
    std::unique_ptr<MotorState> state =
        std::make_unique<MotorState>();
    state->speed = 3;
    std::cout << "speed=" << state->speed << '\n';
    return;
}

int main()
{
    std::cout << "before\n";
    checkMotor();
    std::cout << "after\n";
    return 0;
}
```

```text
before
created
speed=3
destroyed
after
```

state->speed는 (*state).speed와 같은 대상 멤버에 접근한다. checkMotor가 종료될 때 state의 소멸자가 관리 대상 MotorState를 삭제하므로 destroyed가 after보다 먼저 출력된다.

```bash
g++ -std=c++17 -Wall -Wextra main.cpp -o smart_pointer_demo
./smart_pointer_demo
```

이 예제 자체에는 일반 지역 객체 MotorState로도 충분하다. 스마트 포인터는 동적 객체의 정리 방식을 보여주기 위해 사용했다.

## 4. 연습 답변과 피드백

### 문제 1 — 조기 return 시 해제 여부와 담당 객체

앞의 unique_ptr 기반 checkSpeed에서 return하면 int가 해제되는지 설명한다.

**제출 답변:** “해제 된다. unique_ptr 이 스스로 해제해.”

**피드백:** 정답. 지역 unique_ptr p의 소멸자가 실행되어 자신이 소유한 int를 해제한다.

### 문제 2 — raw pointer와 unique_ptr 비교

```cpp
int* first = new int(3);
std::unique_ptr<int> second = std::make_unique<int>(3);
```

**제출 답변:** 자동으로 정리하는 쪽은 second이며, 다른 쪽에는 delete first;가 필요하다.

**피드백:** 정답. raw pointer 자체에는 자동 해제 기능이 없다. second는 소멸 시 소유 대상을 정리한다.

### 문제 3 — int 5를 소유하고 값을 7로 변경

**제출 코드:**

```cpp
std:unique_ptr<int> speed = std::make_unique<int>(5);
speed = 7;
```

**수정 코드:**

```cpp
std::unique_ptr<int> speed = std::make_unique<int>(5);
*speed = 7;
```

std 뒤에는 범위 지정 연산자 ::를 사용한다. speed는 관리 객체이고 *speed는 관리 대상 int이다. speed = 7은 unique_ptr에 정수를 대입하려 하므로 컴파일 오류가 발생한다.

## 5. 추가 질문 — new int(3)는 두 줄을 줄이는 문법인가?

**질문:** int num = 3; int* p = &num;을 한 줄로 쓰기 위해 new int(3)를 사용하는가?

**답:** 두 코드는 객체 수명과 정리 방식이 다르다.

```cpp
int num = 3;
int* p = &num;
```

num은 지역 객체이며 해당 블록을 벗어나면 수명이 끝난다. p는 그 주소를 빌려 사용할 뿐 num의 수명을 연장하지 않는다. 이 주소를 delete하면 안 된다.

```cpp
int* p = new int(3);
```

new는 동적 저장 공간에 int를 생성한다. 지역 포인터 p가 사라져도 대상 int는 자동 해제되지 않는다. delete 또는 스마트 포인터를 통한 정리가 필요하다.

| 생성 방식 | 대상 객체의 정리 |
| --- | --- |
| int num = 3; | num의 범위를 벗어나면 자동 정리 |
| int* p = new int(3); | 적절한 시점에 delete 필요 |
| std::make_unique<int>(3) | 소유 unique_ptr가 소멸할 때 자동 정리 |

지역 정수 하나만 필요하다면 int num = 3;으로 충분하다. 생성 함수가 끝난 뒤에도 객체를 유지하려는 경우 등에는 동적 객체가 유용할 수 있지만, 값 반환으로 해결할 수 있는 경우도 많다.

## 6. 복습 핵심

- 포인터 변수의 수명과 동적 객체의 수명은 별개다.
- unique_ptr는 소유권과 정리 책임을 묶는다.
- 조기 return에서도 지역 unique_ptr의 소멸자가 실행된다.
- 관리 대상 값을 변경하려면 *speed = 7;처럼 역참조한다.
- 모든 지역 객체를 동적으로 생성할 필요는 없다.

## 참고자료

- [Microsoft Learn — unique_ptr 인스턴스 만들기 및 사용](https://learn.microsoft.com/en-us/cpp/cpp/how-to-create-and-use-unique-ptr-instances)
