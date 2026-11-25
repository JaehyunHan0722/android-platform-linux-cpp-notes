# 8회차 — unique_ptr의 소유권 이동

## 원리

소유권은 객체를 마지막에 정리할 책임이다. 일반 포인터를 복사하면 주소만 복사되며, 대상 객체가 추가로 만들어지지 않는다. 두 포인터로 같은 객체를 각각 delete하면 잘못된 동작이다. unique_ptr는 복사를 금지하고 이동을 지원하여 단독 소유권을 유지한다.

```cpp
#include <memory>
#include <utility>

std::unique_ptr<int> first = std::make_unique<int>(3);
std::unique_ptr<int> second = std::move(first);
```

이동 후 first는 비어 있고 second가 기존 int를 소유한다. 동적 정수는 하나이며 값과 주소는 그대로다. std::move는 이동에 사용할 수 있는 표현을 만들고, 이를 받은 unique_ptr의 이동 생성 또는 이동 대입이 실제 소유권을 넘긴다.

Java의 객체 참조 대입은 양쪽 변수가 같은 객체를 참조하게 하며 원래 변수를 null로 만들지 않는다. unique_ptr의 소유권 이동은 원래 소유자를 비운다는 차이가 있다.

## 예제와 실행 흐름

```cpp
#include <iostream>
#include <memory>
#include <utility>

int main()
{
    std::unique_ptr<int> first = std::make_unique<int>(3);
    std::cout << "A: " << *first << '\n';
    {
        std::unique_ptr<int> second = std::move(first);
        if (first == nullptr)
        {
            std::cout << "B: first is empty\n";
        }
        *second = 7;
        std::cout << "C: " << *second << '\n';
    }
    std::cout << "D: inner block ended\n";
    return 0;
}
```

출력은 A: 3, B: first is empty, C: 7, D: inner block ended 순서다. 내부 블록 끝에서 second가 소멸하며 int를 해제한다. main 종료 때 first도 소멸하지만 해제할 대상이 없다.

```bash
g++ -std=c++17 -Wall -Wextra main.cpp -o ownership_demo
./ownership_demo
```

## 연습 질문·제출 답변·피드백

### 1. 이동 후 상태와 객체 수

```cpp
std::unique_ptr<int> a = std::make_unique<int>(5);
std::unique_ptr<int> b = std::move(a);
*b = 9;
```

질문: a == nullptr, *b의 결과와 동적 정수의 개수는?

제출: true, 9, a와 b 두 개.

피드백: true와 9는 맞다. 관리 객체는 a와 b 두 개지만 동적으로 생성된 int는 하나다. make_unique를 한 번 호출했으며 이동은 정수를 새로 만들지 않는다.

### 2. 해제 시점과 담당 객체

```cpp
int main()
{
    std::unique_ptr<int> owner;
    {
        std::unique_ptr<int> temporary = std::make_unique<int>(3);
        owner = std::move(temporary);
    } // A
    std::cout << *owner << '\n';
    return 0;
} // B
```

질문: A와 B 중 언제 해제되며 누가 담당하는가?

제출: 내부 블록에서 정의된 정수를 외부 블록으로 move했으므로 B에서 해제되며 owner가 담당한다.

피드백: 결론은 맞다. 정확히는 정수를 블록 사이로 옮기는 것이 아니라 소유권을 넘긴 것이다. A에서 temporary는 비어 있으므로 정수를 해제하지 않는다. B에서 owner가 소멸하면서 정수를 해제한다. 동적 객체 수명은 생성 코드가 위치한 블록 끝에 자동으로 묶이지 않는다.

### 3. 소유권 이동 후 값 변경

질문: pending이 소유한 int를 새 변수 active로 넘기고 값을 7로 바꾼다.

```cpp
std::unique_ptr<int> pending = std::make_unique<int>(3);
```

제출:

```cpp
std::unique_ptr active = std::move(pending);
*active = 7;
```

피드백: C++17에서는 클래스 템플릿 인수 추론(CTAD)으로 올바른 코드다. 초기화 식으로부터 int를 추론한다. 다음처럼 명시해도 된다.

```cpp
std::unique_ptr<int> active = std::move(pending);
*active = 7;
```

## 추가 질문 — 비어 있다는 것은 nullptr인가?

이 예제에서는 그렇다. 이동 후 first == nullptr는 true다. first라는 unique_ptr 객체 자체는 살아 있지만 보관하는 포인터가 null이다. 비어 있는지 비교할 수 있으나 *first로 역참조하면 안 된다. 모든 자료형이 std::move 후 null이 된다는 의미는 아니다.

## 복습

- 관리 객체 개수와 동적 대상 객체 개수를 구별한다.
- 이동은 기존 대상의 소유권을 넘긴다.
- 이동 후 빈 unique_ptr도 변수 자체는 존재한다.
- 마지막 소유자의 소멸 시점에 대상이 정리된다.
