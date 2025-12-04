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
    ./nuguri.exe
    ```

### macOS / Linux
1.  `터미널`(Terminal)을 엽니다.
2.  너구리게임 파일이 있는 디렉토리로 이동합니다.
3.  `make` 명령어에 `-f Makefile.mac` 옵션을 붙여 실행합니다.

    ```bash
    # 컴파일
    make -f Makefile.mac

    # 실행
    ./nuguri
    ```

<div style="page-break-after: always;"></div>

## 4. 구현 기능 리스트 및 게임 스크린샷
1.  크로스 플랫폼 지원 : Windows, Linux, MacOS
2.  생명력 시스템 : 3개의 생명이 주어지며, 적과 충돌 시 진행상황이 초기화 되며 생명이 -1된다. 생명이 0이 될 경우 game over
3.  타이틀 및 엔딩화면 : 게임 시작 전 타이틀 화면 및 게임 오버 및 클리어 시의 엔딩 화면을 구현
4.  동적 맵 할당 : map.txt을 읽어서 각 맵의 크기를 측정하고, 그 크기에 맞게 동적으로 메모리를 할당한다.
5.  사운드 효과 : 적과 충돌, 코인, 점프 시에 효과음을 구현
6.  버그 수정
- 낙하 시 바닥 뚫는 버그 해결
- 점프 시 천장 뚫는 버그 해결
- map.txt 구조 상, 클리어 할 수 없는 구조 수정
- 플레이어 위에 천장이 있을 경우 점프가 안되는 버그 수정
- 몬스터 및 코인 충돌 판정이 나지 않는 경우 수정

#### 스크린샷
- 타이틀 화면
![Title](./images/title.png)
- 스테이지1
![Stage1](./images/stage1.png)
- 스테이지2
![Stage2](./images/stage2.png)
- 클리어 화면
![Clear](./images/clear.png)
- 게임오버 화면
![Game_over](./images/gameover.png)

<div style="page-break-after: always;"></div>

## 5. 개발 중 발생 OS 호환성 문제와 해결 과정
**1. usleep() 함수 Windows 호환성 문제**
- usleep() 함수는 마이크로초 단위로 대기하는 리눅스 함수
- Windows 에서는 밀리초 단위로 대기하는 Sleep() 함수
- **sleep_time()** 함수를 정의해서, ms 단위로 파라미터를 받되, 리눅스의 usleep()에는 ms*1000으로 넘겨줌으로서 해결

**2. kbhit() 및 getch() 비동기 입력 감지 Windows 호환성 문제**
- 기존에, kbhit()는 fcnt1과 termios 구조체를 통해 조작하여 구현되어 있으며, getch()는 enable_raw_mode() 함수 및 disable_raw_mode 함수로 터미널설정을 변경해주고, getchar()를 사용해서, getch()를 구현
-  Windows 에서는 fcnt1, temios가 지원되지 않음. Window는 <conio.h> 라이브러리에서 기본 제공하는 _kbhit() 및 _getch() 함수를 사용
-  메인 코드에서 헷갈리지 않게, **kbhit()** 와 **getch()** 함수로 각 OS 버전을 래핑하여 구현

**3. 화면 지우기 Windows 호환성 문제**
- 필요한 라인마다, ANSI 이스케이프 코드로 화면을 지움과 동시에, 커서를 이동하도록 구현되어 있음
- Windows 에서는 system("cls") 명령어를 통해 화면을 지우고, 커서를 옮기기 위해서 gotoxy() 함수 또한 따로 구현
- **clear_terminal()** 함수로 각 os 버전을 구현하고, 기존 ANSI 이스케이프 코드를 통해 화면지우기를 실행하던 라인을 이 함수로 대체

**4. 글자 깨짐 현상 및 방향키 이동 기능 추가 Windows**
- Windows 에서 한글이 깨지는 현상을 출력 인코딩을 UTF-8로 수정해서 해결
- WIndows 에서 방향키를 입력받을 경우, w, a, s, d로 매핑해서, 방향키로 이동할 수 있도록 수정
