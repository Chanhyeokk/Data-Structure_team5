# Data-Structure_team5

## 1. 구성원
- 20223137 / 정찬혁
- 20222016 / 정원제
- 20243110 / 서효린
- 20253157 / 강지훈

## 2. GitHub 주소
- https://github.com/Chanhyeokk/Data-Structure_team5

## 3. OS 환경에 따른 컴파일 방법

### Windows
1.  `MSYS2 MinGW 64-bit` 터미널을 엽니다.
2.  너구리게임 파일이 있는 디렉토리로 이동합니다.
3.  `make` 명령어에 `-f Makefile.win` 옵션을 붙여 실행합니다.

    ```bash
    # 컴파일
    make -f Makefile.win

    # 실행
    ./Diablo.exe
    ```

### macOS / Linux
1.  `터미널`(Terminal)을 엽니다.
2.  너구리게임 파일이 있는 디렉토리로 이동합니다.
3.  `make` 명령어에 `-f Makefile.mac` 옵션을 붙여 실행합니다.

    ```bash
    # 컴파일
    make -f Makefile.mac

    # 실행
    ./Diablo
    ```

## 4. 구현 기능 리스트 및 게임 스크린샷


## 5. 개발 중 발생 OS 호완성 문제와 해결 과정
**1. usleep() 함수 Window 호완성 문제**
- usleep() 함수는 마이크로초 단위로 대기하는 리눅스 함수
- Window 에서는 밀리초 단위로 대기하는 Sleep() 함수
- **sleep_time()** 함수를 정의해서, ms 단위로 파라미터를 받되, 리눅스의 usleep()에는 ms*1000으로 넘겨줌으로서 해결

**2. kbhit() 및 getch() 비동기 입력 감지 Window 호완성 문제**
- 기존에, kbhit()는 fcnt1과 termios 구조체를 통해 조작하여 구현되어 있으며, getch()는 enable_raw_mode() 함수 및 disable_raw_mode 함수로 터미널설정을 변경해주고, getchar()를 사용해서, getch()를 구현
-  Window 에서는 fcnt1, temios가 지원되지 않음. Window는 <conio.h> 라이브러리에서 기본 제공하는 _kbhit() 및 _getch() 함수를 사용
-  메인 코드에서 헷갈리지 않게, **kbhit()** 와 **getch()** 함수로 각 OS 버전을 래핑하여 구현

**3. 화면 지우기 Window 호완성 문제**
- 필요한 라인마다, ANSI 이스케이프 코드로 화면을 지움과 동시에, 커서를 이동하도록 구현되어 있음
- Window 에서는 system("cls") 명령어를 통해 화면을 지우고, 커서를 옮기기 위해서 gotoxy() 함수 또한 따로 구현
- **clear_terminal()** 함수로 각 os 버전을 구현하고, 기존 ANSI 이스케이프 코드를 통해 화면지우기를 실행하던 라인을 이 함수로 대체
