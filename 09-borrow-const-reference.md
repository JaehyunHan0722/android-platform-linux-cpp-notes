# 9회차 — 소유권을 유지하며 함수에 객체 빌려주기

## 원리와 목적

객체를 소유하는 것은 수명을 관리하고 정리할 책임을 갖는 것이다. 함수가 잠시 읽거나 값을 변경하는 데에는 소유권 이동이 필요하지 않다. 참조 매개변수로 원본을 사용하고 정리 책임은 기존 소유자에게 남길 수 있다.

| 매개변수 | 의미 |
| --- | --- |
| MotorState state | 값을 전달하여 별도 객체로 사용 |
| MotorState& state | 원본을 참조하여 읽고 변경 |
| const MotorState& state | 원본을 참조하여 읽기 |

const 참조는 해당 참조를 통한 변경을 제한한다. 원본 자체를 영구적으로 읽기 전용으로 만들지 않는다. 참조는 이 예제에서 원본 수명을 연장하지 않으므로 사용하는 동안 원본이 살아 있어야 한다.

## Java와 비교

Java에서 객체 참조를 매개변수로 전달하면 같은 객체의 필드를 변경할 수 있다. final 매개변수는 다른 참조를 대입하지 못하게 하지만 객체 필드 변경까지 막지는 않는다. 따라서 Java의 final MotorState와 C++의 const MotorState&는 같지 않다.

## 예제

```cpp
#include <iostream>
#include <memory>

class MotorState
{
public:
    int speed = 3;
    ~MotorState()
    {
        std::cout << "destroyed\n";
    }
};

void printState(const MotorState& state)
{
    std::cout << "speed=" << state.speed << '\n';
}

void increaseSpeed(MotorState& state)
{
    state.speed += 1;
}

int main()
{
    std::unique_ptr<MotorState> owner = std::make_unique<MotorState>();
    printState(*owner);
    increaseSpeed(*owner);
    printState(*owner);
    std::cout << "main ending\n";
    return 0;
}
```

출력:

```text
speed=3
speed=4
main ending
destroyed
```

owner는 스마트 포인터이고 *owner는 관리 대상 MotorState 객체다. 참조 매개변수에 전달하므로 원본을 사용한다. += 1은 기존 값에 1을 더해 저장한다. 함수 호출 동안 소유자는 계속 owner이며 main 종료 시 owner가 객체를 정리한다.

```bash
g++ -std=c++17 -Wall -Wextra main.cpp -o borrow_demo
./borrow_demo
```

## 연습 질문과 답변·피드백

### 1. 소유권 확인

질문: printState(*owner) 후 owner == nullptr의 결과와 정리 책임은?

제출: false이다. 읽기 전용이지 소유권 자체를 넘기지 않았다. 정리 책임은 unique_ptr에 있다.

피드백: 정답. 정확히는 owner라는 unique_ptr가 정리 책임을 유지한다. 함수는 원본을 읽었을 뿐이다.

### 2. const의 범위

```cpp
void showState(const MotorState& state)
{
    state.speed = 9;
    std::cout << state.speed << '\n';
}
```

질문: 컴파일되는가? 매개변수의 const가 호출자의 원본 변경까지 막는가?

최초 제출: const로 받은 파라미터 값을 변경하기 때문에 컴파일되지 않고 에러가 발생한다.

피드백: 컴파일 오류 판단은 정답. 호출자의 변경 가능 여부에 대한 보충 답변을 요청했다.

보충 제출: 컴파일되지 않고 호출자의 원본은 변경할 수 있다.

최종 피드백: 정답. const 참조를 통해 변경하는 문장은 오류지만 원본이 변경 가능한 객체라면 호출자는 계속 수정할 수 있다.

```cpp
void showState(const MotorState& state)
{
    std::cout << state.speed << '\n';
}

// 호출자 코드
MotorState original;
showState(original);
original.speed = 7; // 가능
```

### 3. 원본 속도를 0으로 변경

질문: 반환값 없이 원본을 참조로 받아 소유권 이동 없이 속도를 0으로 만드는 stopMotor 함수를 작성한다.

제출 코드:

```cpp
void stopMoter(MoterState& state) {
    state.speed = 0;
}
```

피드백: 참조 전달과 값 변경은 정확하다. 예제에 맞춰 MotorState와 stopMotor로 철자를 수정해야 한다. 중괄호 위치는 문법 문제가 아니며 다음 줄 스타일로 정리한다.

```cpp
void stopMotor(MotorState& state)
{
    state.speed = 0;
}
```

호출: stopMotor(*owner);

## 복습 핵심

- 객체 사용과 소유권 이전을 구별한다.
- 읽기에는 const 참조, 원본 변경에는 변경 가능한 참조를 사용할 수 있다.
- const 참조를 전달해도 호출자의 변경 가능한 원본은 그대로 변경 가능하다.
- 함수 호출이 끝나도 기존 unique_ptr의 소유권은 유지된다.
