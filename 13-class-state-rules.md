# 13회차 — 상태 변경 규칙을 클래스 안에 모으기

## 핵심 개념

캡슐화는 상태와 상태 변경 규칙을 한곳에 모으는 설계다. private 멤버는 외부에서 직접 수정하지 못하고 public 함수를 통해 변경한다. Java의 private 필드와 setter와 유사하다. 단순 setter를 만드는 것보다 유효한 상태만 허용하는 것이 목적이다.

장비 규칙: 연결된 경우에만 속도 설정 가능, 속도 범위는 0~5, 연결 해제 시 속도는 0. 실패하면 기존 속도를 유지한다. bool 반환값은 이 예제의 메모리 상태 변경 성공 여부이며 실제 하드웨어 응답을 의미하지 않는다.

## 전체 예제

```cpp
#include <iostream>
using std::cout;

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
    void disconnect()
    {
        connected = false;
        speed = 0;
    }
    bool setSpeed(int requestedSpeed)
    {
        if (!connected)
        {
            return false;
        }
        if (requestedSpeed < 0 || requestedSpeed > 5)
        {
            return false;
        }
        speed = requestedSpeed;
        return true;
    }
    int getSpeed() const
    {
        return speed;
    }
};

int main()
{
    DeviceController device;
    bool firstResult = device.setSpeed(3);
    cout << firstResult << ", " << device.getSpeed() << '\n';
    device.connect();
    bool secondResult = device.setSpeed(3);
    cout << secondResult << ", " << device.getSpeed() << '\n';
    bool thirdResult = device.setSpeed(9);
    cout << thirdResult << ", " << device.getSpeed() << '\n';
    device.disconnect();
    cout << device.getSpeed() << '\n';
    return 0;
}
```

출력: `0, 0` → `1, 3` → `0, 3` → `0`.

`!`는 논리 부정, `||`는 논리 OR이다. return은 즉시 함수를 종료한다. 검증을 먼저 하므로 실패 시 상태를 변경하지 않는다. getSpeed 뒤의 const는 일반 멤버를 변경하지 않는 멤버 함수임을 뜻하며 반환값 int를 const로 만드는 것이 아니다. 값으로 반환한 int는 별도 값이므로 호출자가 바꾸어도 내부 상태는 그대로다.

빌드: `g++ -std=c++17 -Wall -Wextra main.cpp -o controller_demo`
실행: `./controller_demo`

## 연습 질문·답변·피드백

### 1. 실패한 설정 이후 상태

연결 후 setSpeed(4), 이어서 bool result = device.setSpeed(-1)을 실행한다. result와 getSpeed()는?

사용자 답변: `result = 0; (false) / devvice.getSpeed() = 4;`

피드백: 정답. 범위 검증에서 false를 반환하므로 대입에 도달하지 않는다. 기존 속도 4가 유지된다. 객체 이름은 device이다.

### 2. 반환값 복사

연결 후 속도를 3으로 설정한다. int copiedSpeed = device.getSpeed(); copiedSpeed = 5; 이후 두 값은?

사용자 답변: copiedSpeed = 5; device.getSpeed() = 3; copiedSpeed는 마지막에 5로 재정의해서 5. getSpeed는 speed 값이 바뀌지 않았으므로 여전히 3.

피드백: 결과와 원리 모두 정답. 재정의가 아니라 기존 변수에 5를 대입한 것이다. int copiedSpeed = ...는 정의와 초기화, copiedSpeed = 5는 대입이다. 반환값 복사는 내부 speed와 독립적이다.

### 3. stop 구현

public 함수 stop()을 작성한다. 반환값 없이 속도만 0으로 만들고 연결 상태를 유지하며 연결 여부와 관계없이 호출할 수 있어야 한다.

사용자 코드:

```cpp
void stop() {
    speed = 0;
}
```

피드백: 정답. 클래스 public 영역에 넣는다. connected를 검사하거나 수정하지 않는다. 학습 코드 스타일로 정리하면 다음과 같다.

```cpp
void stop()
{
    speed = 0;
}
```

## 설계 적용

앱에서 잘못된 값 입력을 막더라도 서비스 내부에서도 값을 검증해야 한다. 호출 경로가 늘어나도 같은 규칙이 적용되도록 상태 변경 책임을 클래스에 모은다. 현재 예제는 같은 프로세스의 일반 함수 호출이며 IPC나 커널 접근을 수행하지 않는다.
