# 10회차 — std::vector와 반복문의 값·참조

## 목적과 원리

여러 모터 속도나 센서 기록처럼 같은 자료형의 값을 순서대로 관리할 때 std::vector를 사용한다. 실행 중 원소를 추가할 수 있으며 내부 저장 공간을 자동 관리한다. 지역 vector가 소멸하면 원소와 내부 저장 공간도 정리된다.

```cpp
#include <vector>
std::vector<int> speeds = {3, 5, 7};
speeds.push_back(9);
```

vector<int>는 정수를 저장하는 자료형이다. push_back은 마지막에 원소를 추가한다. size는 원소 개수, at은 지정 인덱스의 원소 접근이며 인덱스는 0부터 시작한다. at은 범위를 검사하고 잘못된 인덱스에는 예외를 발생시킨다.

## Java와 비교

| 작업 | ArrayList<Integer> | std::vector<int> |
| --- | --- | --- |
| 추가 | add(7) | push_back(7) |
| 개수 | size() | size() |
| 접근 | get(0) | at(0) |
| 변경 | set(0, 9) | at(0) = 9 |

vector<int>는 Integer로 감싸지 않고 정수 값을 저장한다.

## 예제와 실행 흐름

```cpp
#include <iostream>
#include <vector>

void printSpeeds(const std::vector<int>& speeds)
{
    for (int speed : speeds)
    {
        std::cout << speed << ' ';
    }
    std::cout << '\n';
}

int main()
{
    std::vector<int> speeds = {3, 5};
    speeds.push_back(7);
    std::cout << "count=" << speeds.size() << '\n';
    printSpeeds(speeds);
    for (int& speed : speeds)
    {
        speed += 1;
    }
    printSpeeds(speeds);
    return 0;
}
```

출력:

```text
count=3
3 5 7
4 6 8
```

1. 정수 3과 5를 저장한다.
2. 7을 추가하여 원소가 세 개가 된다.
3. 출력 함수가 원본 vector를 const 참조로 읽는다.
4. 참조 반복문이 원본 원소를 각각 증가시킨다.
5. main 종료 때 vector가 저장 공간을 정리한다.

```bash
g++ -std=c++17 -Wall -Wextra main.cpp -o vector_demo
./vector_demo
```

## 값 반복과 참조 반복

| 선언 | 의미 | 대입의 영향 |
| --- | --- | --- |
| int speed : speeds | 원소 값을 복사 | 복사본만 변경 |
| int& speed : speeds | 원소 참조 | 원본 원소 변경 |

함수의 const vector 참조는 전체 컨테이너 복사를 피한다. 내부 반복문의 int는 각 정수 하나를 복사한다. 둘은 별개의 선택이다. 순회 중 push_back 등 구조 변경은 재할당이나 반복 위치 무효화를 일으킬 수 있으므로 이 예제에서는 추가 후 순회한다.

## 연습 질문·제출 답변·피드백

### 1. 최종 값

```cpp
std::vector<int> speeds = {2, 4};
for (int speed : speeds)
{
    speed = 0;
}
for (int& speed : speeds)
{
    speed += 1;
}
```

질문: 최종 원소 값은?

제출: &로 참조하기 때문에 {3, 5}.

피드백: 정답. 첫 반복문은 복사본만 0으로 바꾸므로 원본은 {2, 4}다. 두 번째 반복문이 원본에 1씩 더해 {3, 5}가 된다.

### 2. 개수·인덱스·정리

```cpp
std::vector<int> speeds = {3};
speeds.push_back(8);
speeds.push_back(5);
```

질문: size(), at(1)의 결과와 직접 delete 필요 여부는?

제출: size() = 3, at(1) = 8. 호출할 필요 없다. vector가 소멸될 때 자동으로 같이 소멸된다.

피드백: 모두 정답. 값은 {3, 8, 5}이며 vector<int>의 소멸 시 원소와 내부 저장 공간이 정리된다.

### 3. 모든 원소를 0으로 변경

질문: stopAll(std::vector<int>& speeds)의 본문을 범위 기반 for문으로 작성한다.

제출:

```cpp
for (int& speed : speeds) {
    speed = 0;
}
```

피드백: 정답. 전체 함수와 다음 줄 중괄호 스타일은 다음과 같다.

```cpp
void stopAll(std::vector<int>& speeds)
{
    for (int& speed : speeds)
    {
        speed = 0;
    }
}
```

매개변수의 &는 원본 vector 사용, 반복 변수의 &는 원본 원소 변경을 뜻한다. 이 코드에서 어느 한쪽을 값 복사로 바꾸면 호출자의 모든 원소를 0으로 바꿀 수 없다.

## 복습 핵심

- vector는 내부 저장 공간을 관리한다.
- 원소 접근 인덱스는 0부터 시작한다.
- 값 복사 반복과 참조 반복을 구별한다.
- 함수 매개변수와 반복 변수 양쪽의 참조 여부를 확인한다.
