# 12회차 — struct로 장비 상태 묶기

## 원리

관련된 이름·속도·연결 상태를 하나의 자료형으로 묶으면 서로 다른 장비의 값을 잘못 조합하는 실수를 줄인다. struct의 멤버는 기본 public이며 class의 멤버는 기본 private이다. 두 방식 모두 접근 지정자를 명시할 수 있고 함수·생성자를 가질 수 있다.

```cpp
#include <iostream>
#include <string>
using std::string;
using std::cout;

struct DeviceState
{
    string name;
    int speed = 0;
    bool connected = false;
};

void printState(const DeviceState& state)
{
    cout << state.name << ": speed=" << state.speed
         << ", connected=" << state.connected << '\n';
}

void stopDevice(DeviceState& state)
{
    state.speed = 0;
}

int main()
{
    DeviceState motor{"motor", 3, true};
    DeviceState snapshot = motor;
    stopDevice(motor);
    printState(motor);
    printState(snapshot);
    return 0;
}
```

출력: motor: speed=0, connected=1 / motor: speed=3, connected=1.

중괄호 초기값은 이 구조체의 멤버 선언 순서대로 대응한다. bool은 true/false를 저장하고 cout 기본 출력은 1/0이다. snapshot은 별도 객체로 각 멤버를 복사한다. 이번 string/int/bool 멤버들은 독립적으로 변경 가능하다. 포인터 멤버의 대상까지 자동 복제된다는 뜻은 아니다. main 종료 시 지역 객체와 string 멤버도 정리된다.

```bash
g++ -std=c++17 -Wall -Wextra main.cpp -o device_state_demo
./device_state_demo
```

## Java 비교

Java의 객체 변수 대입은 참조를 복사한다. 이번 C++ DeviceState 변수 대입은 멤버 값을 복사한다. DeviceState&는 원본 참조, const DeviceState&는 그 참조를 통한 변경을 제한한다. 지역 객체는 new 없이 생성 가능하다. 이 예제는 단일 스레드이며 동시 접근 동기화는 별도 주제다.

## 연습 질문과 제출 답변·피드백

### 1. 복사 후 변경

문제: first{"motor", 3, true}를 second에 복사한 후 second.name = "fan", second.speed = 7을 실행한다.

제출: first(name="motor", speed=3), second(name="fan", speed=7).

피드백: 정답. 복사된 두 상태 객체는 독립적으로 변경된다.

### 2. 값 매개변수

문제: stopDevice(DeviceState state) 내부에서 speed를 0으로 바꾸면 원래 속도 5인 motor는 어떻게 되는가? 원본 변경을 위한 선언은?

제출: 그대로 5. void stopDevice(DeviceState& state)로 선언해야 한다.

피드백: 정답. 값 전달은 복사본, 참조 전달은 원본을 변경한다.

### 3. 연결 해제

문제: disconnectDevice(DeviceState& state) 본문에서 연결 해제와 속도 0을 설정한다.

제출:

```cpp
state.speed = 0;
state.connected = false;
```

피드백: 정답.

## 추가 질문 — string 기본값과 null

std::string name;은 기본 생성자가 실행되어 빈 문자열이 된다. 초기화되지 않은 상태로 두는 것이 아니다. 지역 int speed;와 int* pointer;는 자동으로 0/null이 되지 않으므로 값을 지정하기 전에 읽으면 안 된다. int speed = 0;와 int* pointer = nullptr;처럼 초기화한다.

Java의 String 필드는 기본 null이지만 지역 변수는 초기화 없이 읽으면 컴파일 오류다. C++ string 변수는 문자열 객체 자체이고, string* 포인터는 nullptr일 수 있다. 빈 문자열 객체가 존재하는 것과 아무 객체도 가리키지 않는 것은 다르다. 소문자 null 키워드는 없으며 현대 C++에서는 NULL 대신 nullptr를 사용한다.

## 추가 질문 — struct와 class 사용 구분

public 객체/private 객체라는 구분이 아니라 멤버 기본 접근 권한의 차이다. 관련 데이터를 전달하는 DTO에는 struct, 내부 상태를 감추고 규칙에 따라 변경하는 관리자에는 class를 흔히 사용한다. 이는 관례이며 강제는 아니다.

```cpp
class MotorController
{
private:
    int speed = 0;
public:
    void setSpeed(int newSpeed)
    {
        if (newSpeed >= 0 && newSpeed <= 5)
        {
            speed = newSpeed;
        }
    }
    int getSpeed() const
    {
        return speed;
    }
};
```

setSpeed(3)은 적용되고 setSpeed(99)는 기존 값을 유지한다. 외부에서 speed에 직접 접근하면 private 때문에 컴파일 오류다. 함수 뒤 const는 해당 멤버 함수가 일반 멤버 상태를 변경하지 않는다는 의미다.

## 추가 질문 — int도 복사 후 독립적인가?

```cpp
int a = 3;
int b = a;
a = 5; // b는 여전히 3
```

대입은 두 변수를 연결하지 않고 그 순간 값을 복사한다. Java int도 같다.

```cpp
int a = 3;
int& b = a;
a = 5; // b로 읽어도 5
```

참조에서는 정수 하나를 두 이름으로 사용한다. b = 7이면 a도 7이다. DeviceState B = A는 별도 객체에 복사, DeviceState& B = A는 원본의 별명이라는 동일한 구분을 적용한다.
