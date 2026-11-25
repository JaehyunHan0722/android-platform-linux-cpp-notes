# 16회차 — 실행 파일·프로세스와 독립적인 상태

## 핵심 개념

실행 파일은 디스크에 저장된 코드 등의 파일이며 프로세스는 실행 중인 프로그램의 인스턴스다. 같은 실행 파일을 여러 번 실행하면 별도 프로세스가 될 수 있다. 각 프로세스는 자신의 메모리 공간을 가지므로 같은 이름의 변수도 자동 공유되지 않는다. 실행 중 바뀐 변수는 실행 파일에 자동 저장되지 않는다.

하나의 main에서 DeviceController first와 second를 만들면 같은 프로세스 안의 두 객체다. Android에서도 Activity 객체와 앱 프로세스는 다르다. JNI 호출 자체는 프로세스를 만들지 않는다. 별도 서비스 프로세스와 상태를 주고받으려면 Binder 등 IPC가 필요하다.

## 예제

```cpp
#include <iostream>
#include <unistd.h>

int main()
{
    int speed = 0;
    std::cout << "PID: " << getpid() << '\n';
    std::cout << "initial speed: " << speed << '\n';
    std::cout << "Enter speed: ";
    if (!(std::cin >> speed))
    {
        std::cout << "Invalid input\n";
        return 1;
    }
    std::cout << "current speed: " << speed << '\n';
    int finish = 0;
    std::cout << "Enter 0 to finish: ";
    std::cin >> finish;
    return 0;
}
```

getpid는 현재 프로세스 PID를 반환하는 Linux/POSIX API다. cin >> speed는 정수를 입력받으며 !(cin >> speed)는 입력 실패를 검사한다. 마지막 입력은 프로세스를 유지하기 위한 것으로 0 외의 정수를 입력해도 종료한다.

```bash
g++ -std=c++17 -Wall -Wextra process_demo.cpp -o process_demo
./process_demo
```

두 터미널에서 각각 실행하여 A에 3, B에 5를 입력하고 종료 입력은 보류한다. 서로 다른 PID와 독립적인 speed를 확인할 수 있다. ps -p 실제PID -o pid,comm으로 프로세스를 조회한다. 종료 후 재실행하면 int speed = 0이 다시 실행된다.

## 사용자 공간과 커널 공간

C++ 코드와 speed 변수는 사용자 공간에 있다. 커널은 프로세스 실행, 메모리 보호, 입출력을 관리한다. 네이티브 서비스도 보통 사용자 공간 프로그램이다. Linux API를 호출한다고 프로그램 전체가 커널 코드로 바뀌지 않는다.

## 질문·사용자 답변·피드백

### 1. 프로세스 사이 변수 변경

질문: A의 speed가 3, B가 5일 때 A에서 speed = 0을 실행하면 B도 바뀌는가?

사용자 답변: 0이 되지 않고 5로 유지된다. 서로 다른 프로세스이기 때문에 영향을 주지 않는다.

피드백: 정답. 별개 메모리 공간의 변수다. IPC나 공유 메모리를 명시적으로 사용하면 정보를 전달할 수 있지만 이 예제에는 없다.

### 2. 재실행의 초기값

질문: speed를 4로 바꾸고 저장 없이 종료한 뒤 재실행하면?

사용자 답변: 0이다. 실행 파일은 컴파일한 결과라 재실행하면 처음부터 실행되어 0으로 초기화된다.

피드백: 정답. 코드의 int speed = 0이 다시 실행되기 때문이다. 모든 지역 변수가 자동으로 0이 되는 것은 아니다. int other;처럼 초기화하지 않은 지역 int는 대입 전에 읽으면 안 된다. 이전 실행의 4는 메모리에만 있었고 실행 파일에 기록되지 않았다.

### 3. 객체와 프로세스 구분

질문: main 안의 DeviceController first; DeviceController second;는 프로세스를 두 개 만드는가? 별도 프로세스의 객체를 일반 참조로 수정할 수 있는가?

사용자 답변: 두 개를 만들지 않는다. 별도 프로세스라면 수정할 수 없다.

피드백: 정답. 같은 프로세스 안에 객체 두 개를 만든다. 별도 프로세스의 객체는 일반 포인터나 참조 전달만으로 수정할 수 없다. Binder로 요청하면 수신 서비스가 자기 객체를 수정한다.

## 참고자료

- Linux man-pages: https://www.man7.org/linux/man-pages/man2/getpid.2.html
