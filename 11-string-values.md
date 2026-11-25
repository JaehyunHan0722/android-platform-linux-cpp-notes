# 11회차 — std::string과 문자열의 값 복사

## 원리와 Java 비교

std::string은 문자열 내용과 저장 공간을 관리한다. <string> 헤더가 필요하며, 소멸 시 자원을 정리하므로 직접 delete하지 않는다. 기본 생성한 string은 빈 문자열이다. +=는 뒤에 추가, =는 내용 변경, empty()는 비어 있는지 확인, ==는 내용 비교다.

Java String은 변경 불가능한 객체이며 +=는 새 문자열을 참조하게 한다. C++ string은 내용을 변경할 수 있다. Java의 equals에 해당하는 내용 비교를 C++ string에서는 ==로 한다. string을 복사하면 별도 객체이므로 한쪽 변경은 다른 쪽에 영향을 주지 않는다.

## 예제

```cpp
#include <iostream>
#include <string>

void printDevice(const std::string& name, int speed)
{
    std::cout << name << ": speed=" << speed << '\n';
}

void handleCommand(const std::string& command, int& speed)
{
    if (command == "stop")
    {
        speed = 0;
    }
}

int main()
{
    std::string deviceName = "motor";
    std::string displayName = deviceName;
    displayName += "-left";
    int speed = 3;
    printDevice(displayName, speed);
    handleCommand("stop", speed);
    printDevice(displayName, speed);
    std::cout << "original=" << deviceName << '\n';
    return 0;
}
```

출력은 motor-left: speed=3, motor-left: speed=0, original=motor 순서다. 복사본 이름만 바뀌고 speed는 참조를 통해 원본이 바뀐다. 문자열 객체는 범위 종료 시 정리된다. 실제 장비 제어 없이 메모리 값만 변경하는 동일 프로세스의 일반 함수 호출이며 JNI나 IPC는 없다.

문자열 리터럴 "stop"을 위 함수에 전달하면 임시 string이 만들어져 const 참조로 전달된다. 임시 객체는 호출 동안 유효하다.

```bash
g++ -std=c++17 -Wall -Wextra main.cpp -o string_demo
./string_demo
```

## 연습 질문·답변·피드백

### 1. 값 복사

문제: original = "motor"를 copied에 복사한 뒤 copied에 "-right"를 추가하고 original을 "sensor"로 바꾼다. 각각의 내용은?

제출: original은 sensor, copied는 motor-right.

피드백: 정답. 두 문자열 객체의 내용 변경은 독립적이다.

### 2. 명령과 비교

문제: speed = 5, command = "stop"으로 handleCommand(command, speed)를 호출한 결과와 비교 방식은?

제출: speed = 0, 내용을 비교한다.

피드백: 정답. string의 ==는 내용 비교이며 speed는 참조로 전달되어 호출자의 값이 바뀐다.

### 3. 원본에 추가

문제: markReady(std::string& name)의 본문에서 "-ready"를 추가한다.

제출:

```cpp
name += "-ready";
```

피드백: 정답.

```cpp
void markReady(std::string& name)
{
    name += "-ready";
}
```

## 추가 질문 — std:: 생략

std는 표준 라이브러리의 이름을 담는 네임스페이스다. 필요한 이름을 using 선언으로 가져올 수 있다. include는 여전히 필요하다.

```cpp
#include <memory>
#include <string>
#include <vector>
using std::string;
using std::vector;
using std::unique_ptr;
using std::make_unique;
```

이후 string name = "motor";처럼 사용한다. using namespace std;도 가능하지만 이름 충돌과 모호성이 생길 수 있어 특히 헤더의 전역 범위에서는 피한다. 함수 내부에 using 선언을 두어 적용 범위를 줄일 수도 있다.

## 추가 질문 — const와 안전성

const는 읽기 의도를 표현하고 해당 참조를 통한 변경을 컴파일 단계에서 막는다. const string&에서 &는 원본 복사를 피하고 const는 해당 참조를 통한 변경을 제한한다. 값 매개변수 const int는 함수 내부 복사본 변경을 제한하므로 원본 보호와 구별한다.

## 추가 질문 — 주소 비교 방법과 용도

```cpp
std::string first = "motor";
std::string second = "motor";
std::string& alias = first;
// first == second: true
// &first == &second: false
// &first == &alias: true
```

&first는 문자열 객체 자체의 주소이며 내부 문자 저장 공간 주소와 다르다. 내용 비교는 이름·명령이 같은지, 주소 비교는 두 참조가 정확히 같은 객체를 나타내는지 확인할 때 사용한다. Java 객체의 ==에 해당하는 동일 객체 확인을 이 예제에서는 객체 주소 비교로 표현한다.
