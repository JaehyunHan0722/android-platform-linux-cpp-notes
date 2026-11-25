# 6회차 — 생성자, 소멸자와 RAII의 기초

- 과정: Android 플랫폼·네이티브 서비스·Linux C++
- 학습일: 2026-11-16
- 선수 개념: 포인터와 참조, 지역 변수의 수명, nullptr와 메모리 해제의 차이

## 1. 학습 목표와 배경

지역 객체가 생성되고 파괴되는 시점을 이해하고, 객체가 파괴될 때 정리 코드를 자동으로 실행하는 방법을 익힌다. 네이티브 서비스에서는 파일, 장치, 메모리 등의 자원을 사용 후 정리해야 한다. 함수의 모든 종료 지점에 정리 코드를 따로 작성하면 누락될 수 있으므로, 객체의 수명과 자원의 정리를 연결하는 방식이 유용하다.

## 2. 생성자와 소멸자

| 구분 | 생성자 | 소멸자 |
|---|---|---|
| 역할 | 객체 초기화 | 객체 파괴 과정의 정리 |
| MotorState의 문법 | MotorState() | ~MotorState() |
| 반환형 | 쓰지 않음 | 쓰지 않음 |
| 실행 예 | 지역 객체 선언, new로 객체 생성 | 지역 객체의 블록 종료, 동적 객체에 대한 delete |

생성자와 소멸자에는 void도 붙이지 않는다. 소멸자는 인수를 받지 않는다.

### 기본 예제

```cpp
#include <iostream>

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

int main()
{
    std::cout << "before\n";

    {
        MotorState state;
        state.speed = 3;
        std::cout << "speed=" << state.speed << '\n';
    }

    std::cout << "after\n";
    return 0;
}
```

출력:

```text
before
created
speed=3
destroyed
after
```

### 문법과 실행 흐름

- `class MotorState`: 객체의 타입 정의.
- `public:`: 뒤에 선언한 멤버를 클래스 외부에서도 사용할 수 있도록 지정.
- `MotorState state;`: 포인터가 아닌 지역 객체 자체를 생성하고 생성자를 실행.
- `state.speed`: 객체의 멤버 접근.
- `~MotorState()`: 소멸자 정의.
- 클래스 정의 끝의 `};`: 닫는 중괄호 뒤에 세미콜론 필요.
- 안쪽 블록의 `}`: 지역 객체 state가 파괴되며 소멸자 실행.

`destroyed`는 프로그램 전체가 끝날 때가 아니라, state가 속한 블록을 벗어날 때 출력된다. 이 예제는 출력만 수행하며 실제 모터나 장치를 제어하지 않는다.

### 빌드와 실행

예제를 main.cpp로 저장한 뒤 g++가 설치된 Linux 환경에서 실행한다.

```bash
g++ -std=c++17 -Wall -Wextra main.cpp -o lifetime_demo
./lifetime_demo
```

## 3. Java와의 비교

Java에도 생성자가 있지만, 일반적인 Java 객체는 지역 참조 변수가 범위를 벗어났다는 이유만으로 즉시 파괴되지 않는다. C++의 일반적인 자동 지역 객체는 블록을 정상적으로 벗어날 때 소멸자가 실행된다.

```cpp
MotorState state;                 // 지역 객체 자체
MotorState* p = new MotorState(); // 동적 객체를 생성하고 주소 저장
delete p;                        // 동적 객체 파괴 및 공간 해제
p = nullptr;                     // 포인터 값 정리
```

- 지역 객체 state에는 delete를 사용하지 않는다.
- 일반 포인터 p의 수명과 p가 가리키는 동적 객체의 수명은 별개다.
- Android의 onDestroy()는 프레임워크 생명주기 콜백이며 C++ 소멸자와 동일한 개념이 아니다.

## 4. 중간 return과 소멸자

앞의 MotorState 클래스가 정의되어 있다고 가정한다.

```cpp
void checkMotor()
{
    MotorState state;
    std::cout << "checking\n";
    return;
}
```

출력:

```text
created
checking
destroyed
```

`return;`은 값을 반환하지 않고 함수를 종료한다. 함수에서 빠져나가는 과정에서 이미 생성된 자동 지역 객체의 소멸자가 실행된다. 정상적인 블록 종료와 return을 기준으로 이해해야 하며, 강제 프로세스 종료나 전원 차단까지 실행을 보장하지는 않는다.

## 5. 추가 질문과 답변

### Q1. 소멸자를 반드시 직접 정의해야 하는가?

아니다. 사용자가 소멸자를 선언하지 않으면 컴파일러가 암시적으로 선언한다. 다음과 같은 단순한 클래스는 직접 소멸자를 작성하지 않아도 정상적으로 파괴된다.

```cpp
class MotorState
{
public:
    int speed = 0;
};

int main()
{
    MotorState state;
    return 0;
}
```

출력문이 없으므로 객체가 파괴되어도 화면에는 메시지가 나타나지 않는다. 복잡한 클래스에서는 멤버나 기반 클래스의 조건에 따라 암시적 소멸자를 사용할 수 없는 경우도 있지만, 위 예제에는 해당하지 않는다.

### Q2. 출력문이 있는 소멸자는 override인가?

```cpp
~MotorState()
{
    std::cout << "destroyed\n";
}
```

이 코드는 자기 클래스의 소멸자를 직접 정의한 것이다. 부모 클래스의 가상 함수를 재정의하는 예제가 아니므로 오버라이딩이라고 부르지 않는다.

`destroyed` 출력문이 객체를 파괴하는 명령은 아니다. 객체를 파괴하는 과정에서 소멸자 본문이 실행되어 메시지가 출력된다. 본문 실행 후에는 클래스형 멤버 등 필요한 하위 객체의 파괴도 이어진다.

### Q3. 소멸자를 직접 호출해야 하는가?

일반적인 코드에서는 직접 호출하지 않는다.

```cpp
{
    MotorState state;
} // 자동 호출

MotorState* p = new MotorState();
delete p; // 소멸자 실행 후 동적으로 확보한 공간 해제
p = nullptr;
```

`state.~MotorState()`라는 명시적 호출 문법도 존재하지만 특수한 수명 관리에 쓰인다. 일반 지역 객체에 호출한 뒤 그대로 블록을 종료하면 이미 수명이 끝난 객체를 다시 파괴하는 문제가 생길 수 있다. 명시적 소멸자 호출 자체가 동적으로 할당한 저장 공간까지 해제하는 것도 아니다. 입문 단계에서는 자동 파괴와 delete를 구분하는 데 집중한다.

### Q4. 자동 소멸자가 포인터 대상까지 해제하는가?

일반 포인터 멤버가 가리키는 동적 객체를 자동으로 delete하지 않는다. 포인터 자체의 정리와 대상 객체의 정리는 별개다. 이러한 자원 정리 책임은 RAII와 스마트 포인터를 통해 다룬다.

### Q5. RAII의 발음과 의미는?

- 발음: 보통 글자대로 **알 에이 아이 아이**.
- 원문: **Resource Acquisition Is Initialization**.
- 직역: 자원 획득은 초기화다.
- 핵심: 객체 초기화 과정에서 자원을 맡고, 객체가 파괴될 때 그 자원을 정리하도록 설계한다.

예를 들어 파일을 관리하는 객체가 초기화 과정에서 파일을 열고 소멸 과정에서 닫도록 만들면, 중간 return에서도 자동 지역 객체의 파괴를 통해 파일을 정리할 수 있다. 이번 출력 예제는 수명을 관찰하기 위한 예제이며 실제 파일 자원을 소유하는 RAII 구현은 아니다.

## 6. 연습 문제 · 제출 답변 · 피드백

### 문제 1 — 출력 순서

기본 예제의 MotorState 클래스가 정의되어 있을 때 다음 출력 순서를 구한다.

```cpp
int main()
{
    std::cout << "A\n";
    {
        MotorState state;
        std::cout << "B\n";
    }
    std::cout << "C\n";
    return 0;
}
```

**제출 답변**

```text
A -> B -> destroyed -> C
```

**피드백: 생성자 출력 누락. 소멸자 위치는 정확함.**

정답:

```text
A
created
B
destroyed
C
```

`MotorState state;`에서 생성자가 실행되므로 A와 B 사이에 created가 출력된다.

### 문제 2 — nullptr 대입과 객체 파괴

state의 소멸자가 A와 B 중 어디에서 실행되는지 설명한다.

```cpp
{
    MotorState state;
    MotorState* p = &state;

    p = nullptr; // A
}                // B
```

**제출 답변**

> 그렇지 않다. 포인터는 그 주소를 가리키는 값이고 그게 nullptr이 될 뿐 객체는 살아 있다. state의 소멸자는 {} 블록이 종료되는 B에서 호출된다.

**피드백: 정답.**

정확한 표현으로는 p가 주소를 저장하는 포인터 변수다. A는 p의 값만 변경한다. state는 그대로 존재하며, B에서 블록을 벗어날 때 파괴된다.

### 문제 3 — 소멸자 작성

다음 클래스에 객체 파괴 시 closed를 출력하는 소멸자를 추가한다.

```cpp
class DeviceSession
{
public:
    DeviceSession()
    {
        std::cout << "opened\n";
    }

    // 소멸자 작성 위치
};
```

**제출 코드**

```cpp
~DeviceSession()
{
    std::cout << "closed\n";
}
```

**피드백: 정답.**

클래스의 public 영역에 삽입하면 된다. 클래스 이름 앞의 ~, 반환형 생략, 출력문 모두 정확하다.

## 7. 복습 체크리스트

- [ ] 지역 객체는 new 없이 생성할 수 있다.
- [ ] 객체 생성 시 생성자가 실행된다.
- [ ] 자동 지역 객체는 정상적인 블록 종료와 return에서 파괴된다.
- [ ] 소멸자를 직접 정의하지 않아도 단순한 클래스는 자동으로 파괴된다.
- [ ] 소멸자의 출력문은 파괴 명령이 아니라 파괴 과정에서 수행하는 동작이다.
- [ ] p = nullptr는 대상 객체를 파괴하거나 메모리를 해제하지 않는다.
- [ ] 일반 포인터가 가리키는 동적 자원의 해제는 별도의 관리가 필요하다.
- [ ] RAII는 객체의 수명과 자원 관리를 연결하는 설계 방식이다.

## 8. 참고 자료

- [Microsoft Learn — Destructors (C++)](https://learn.microsoft.com/en-us/cpp/cpp/destructors-cpp?view=msvc-170)
