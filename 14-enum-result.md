# 14회차 — enum class로 실패 이유 전달하기

## 목적과 원리

bool은 성공 여부만 나타낸다. 연결되지 않음과 범위 오류를 구분하려면 이름이 있는 결과 자료형이 필요하다. enum class는 정해진 선택지에 이름을 붙이는 열거형이다. Java enum과 목적이 비슷하지만 C++에서는 SetSpeedResult::Success처럼 범위 지정 연산자 ::를 사용한다. 정수나 bool로 자동 변환되지 않으므로 명시적으로 비교한다.

## 예제

```cpp
#include <iostream>
using std::cout;

enum class SetSpeedResult
{
    Success,
    NotConnected,
    OutOfRange
};

class DeviceController
{
private:
    int speed = 0;
    bool connected = false;
public:
    void connect()
    {
        connected = true;
    }
    SetSpeedResult setSpeed(int requestedSpeed)
    {
        if (!connected)
        {
            return SetSpeedResult::NotConnected;
        }
        if (requestedSpeed < 0 || requestedSpeed > 5)
        {
            return SetSpeedResult::OutOfRange;
        }
        speed = requestedSpeed;
        return SetSpeedResult::Success;
    }
    int getSpeed() const
    {
        return speed;
    }
};

void printResult(SetSpeedResult result)
{
    if (result == SetSpeedResult::Success)
    {
        cout << "success\n";
    }
    else if (result == SetSpeedResult::NotConnected)
    {
        cout << "not connected\n";
    }
    else
    {
        cout << "out of range\n";
    }
}

int main()
{
    DeviceController device;
    SetSpeedResult first = device.setSpeed(3);
    printResult(first);
    device.connect();
    SetSpeedResult second = device.setSpeed(4);
    printResult(second);
    SetSpeedResult third = device.setSpeed(9);
    printResult(third);
    cout << "speed: " << device.getSpeed() << '\n';
    return 0;
}
```

출력은 not connected, success, out of range, speed: 4 순서다. 연결 검사 → 범위 검사 → 상태 대입 → 성공 반환 순으로 실행된다. 실패하면 대입까지 도달하지 않으므로 기존 속도를 유지한다.

빌드: `g++ -std=c++17 -Wall -Wextra main.cpp -o result_demo`
실행: `./result_demo`

## Android와 연결

서비스는 결과를 결정하고 UI는 그 결과에 맞는 문구를 선택할 수 있다. 예제는 같은 프로세스의 일반 함수 호출이다. Success는 메모리 상태 변경을 의미하며 실제 하드웨어 동작 완료나 IPC 응답을 확인한 것은 아니다.

## 연습 및 피드백

### 1. 연결 전 setSpeed(9)

질문: 새 장비에서 연결 없이 setSpeed(9)를 호출하면 결과와 속도는 무엇이며 왜 그런가?

사용자 답변: result = SetSpeedResult::NotConnected, device.getSpeed() = 0. 연결되지 않았을 때 예외처리 코드 때문에 스피드 설정이 되지 않아 default 값 0으로 설정.

피드백: 결과는 정답. 0으로 새로 설정되는 것이 아니라 초기값 0이 유지된다. 연결 검사가 먼저 실패하여 범위 검사도 수행하지 않는다. C++의 throw/try/catch 예외 처리가 아니라 조건 검사와 반환값을 통한 오류 처리이다.

### 2. 속도 5에서 setSpeed(-2)

질문: 연결 후 속도 5를 설정하고 -2를 요청하면 결과와 속도는? 결과 전달과 상태 변경의 차이는?

사용자 답변: result = SetSpeedResult::OutofRange, device.getSpeed() = 5. 질문이 잘 이해되지 않으며 내부 속도 정상 변경 시 Success가 반환된다.

피드백: 핵심 정답. 정확한 이름은 OutOfRange이다. 질문의 의도는 return 자체가 속도를 변경하지 않는다는 점이다. return은 호출자에게 결과를 전달하고 speed = requestedSpeed는 내부 상태를 변경한다. 실패 경로에서는 대입을 실행하지 않는다. 성공 경로에서는 상태를 변경한 뒤 Success를 반환한다.

### 3. 성공 시 출력

질문: result가 성공일 때만 updated를 출력하는 if 문 작성.

사용자 코드:

```cpp
if (result == SetSpeedResult::Success) {
    cout << "updated\n";
}
```

피드백: 정답. 열거형을 명시적으로 비교했다. 학습 스타일에 맞춘 코드는 다음과 같다.

```cpp
if (result == SetSpeedResult::Success)
{
    cout << "updated\n";
}
```
