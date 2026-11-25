# 15회차 — 헤더·소스 분리와 컴파일·링크

## 목적

선언은 사용법을 알려주고 함수 정의는 실제 동작을 제공한다. 일반적으로 헤더(.h)에 클래스 정의와 멤버 함수 선언을 두고 소스(.cpp)에 함수 본문을 둔다. 헤더는 Java interface와 다르며 private 멤버도 포함할 수 있다. 파일 분리는 프로세스나 스레드를 만드는 작업이 아니다.

## 세 파일 예제

### DeviceController.h

```cpp
#ifndef DEVICE_CONTROLLER_H
#define DEVICE_CONTROLLER_H

class DeviceController
{
private:
    int speed = 0;
public:
    void setSpeed(int requestedSpeed);
    int getSpeed() const;
};

#endif
```

### DeviceController.cpp

```cpp
#include "DeviceController.h"

void DeviceController::setSpeed(int requestedSpeed)
{
    speed = requestedSpeed;
}

int DeviceController::getSpeed() const
{
    return speed;
}
```

### main.cpp

```cpp
#include <iostream>
#include "DeviceController.h"

int main()
{
    DeviceController device;
    device.setSpeed(3);
    std::cout << device.getSpeed() << '\n';
    return 0;
}
```

출력은 3이다. DeviceController::는 클래스 소속 멤버 함수를 정의한다는 뜻이다. 선언과 정의에서 const 여부도 일치해야 한다.

## 빌드

```bash
g++ -std=c++17 -Wall -Wextra main.cpp DeviceController.cpp -o device_demo
./device_demo
```

분리해서 실행하면:

```bash
g++ -std=c++17 -Wall -Wextra -c main.cpp -o main.o
g++ -std=c++17 -Wall -Wextra -c DeviceController.cpp -o DeviceController.o
g++ main.o DeviceController.o -o device_demo
```

-c는 링크하지 않고 오브젝트 파일까지 생성한다. 링크는 함수 호출과 정의를 연결하여 실행 파일을 만든다. 헤더 포함은 구현 소스를 자동으로 빌드하는 기능이 아니다. main.cpp만 빌드하면 이 예제에서는 함수 정의를 찾지 못해 undefined reference 링크 오류가 발생한다.

## 연습·답변·피드백

### 1. 구현 누락

질문: 헤더를 포함했는데 main.cpp만 빌드하면 왜 실패하며 어떻게 수정하는가?

사용자 답변: 두 파일을 연결하는 명령어가 빠졌기 때문이다.

```bash
g++ -std=c++17 -Wall -Wextra main.cpp DeviceController.cpp -o device_demo
```

피드백: 정답. 더 정확히는 기존 명령도 링크를 시도하지만 구현이 링크 대상에 빠져 있었다.

### 2. main.o 생성 후

질문: -c main.cpp -o main.o 실행 후 프로그램이 완성되었는가?

사용자 답변: 완성되지 않았다. DeviceControll.c를 컴파일하고 main.c와 연결하는 단계가 필요하다.

피드백: 개념은 정답. 정확한 파일명은 DeviceController.cpp이며, 이를 DeviceController.o로 컴파일한 뒤 main.o와 링크한다.

### 3. stop 선언·정의

사용자 코드:

```cpp
// DeviceController.h
void stop();

// DeviceController.cpp
void stop()
{
    speed = 0;
};
```

피드백: 선언은 클래스 public 영역에 넣으면 맞다. 정의에는 클래스 이름이 필요하다.

```cpp
void DeviceController::stop()
{
    speed = 0;
}
```

void stop()은 클래스에 속하지 않은 일반 함수이며 이 예제에서는 speed를 찾지 못한다. 멤버 함수는 호출한 객체의 private speed에 접근한다. 함수 정의 뒤에는 세미콜론이 필요하지 않다. 클래스 정의 끝의 };와 구분한다.

## 추가 질문 — include guard의 적용 범위

질문: 서로 다른 .cpp에서 헤더를 각각 포함하는 것은 정상이며 프로젝트 전체에서 단 한 번만 포함하는 장치가 아니라는 뜻은?

하나의 .cpp와 포함된 헤더들을 전처리한 결과가 하나의 번역 단위다. include guard 표시는 각 번역 단위에서 별도로 관리된다. main.cpp에서 정의된 매크로 표시는 DeviceController.cpp를 처리하는 과정으로 전달되지 않는다. 두 소스 모두 클래스 구조를 알아야 하므로 각각 헤더를 포함한다.

동일 번역 단위에서는 간접 포함 때문에 중복될 수 있다.

```cpp
// StatusPrinter.h
#include "DeviceController.h"

// main.cpp
#include "DeviceController.h"
#include "StatusPrinter.h"
```

main.cpp 처리 중 직접 헤더를 포함할 때 DEVICE_CONTROLLER_H를 정의한다. StatusPrinter.h를 통해 다시 만나면 이미 정의되어 있으므로 본문을 건너뛴다. 가드가 없다면 같은 클래스 정의가 동일 번역 단위 안에 두 번 나타나 오류가 발생한다. 가드는 프로젝트 전체 중복 제거가 아니라 번역 단위 안의 반복 포함 방지 장치다.
