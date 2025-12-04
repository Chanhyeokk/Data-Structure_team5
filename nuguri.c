#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#else
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>
#endif

// 맵 및 게임 요소 정의 (수정된 부분)
// define으로 선언된 정적 맵 크기 변수들 제거
#define MAX_STAGES 2
#define MAX_ENEMIES 15
#define MAX_COINS 30

typedef struct {
    int x, y;
    int dir;
} Enemy;

typedef struct {
    int x, y;
    int collected;
} Coin;

// 전역 변수
char*** map; // 3차원 맵 포인터
int* stage_height; // 각 스테이지 높이와 길이 저장
int* stage_width;

int player_x, player_y;
int stage = 0;
int score = 0;
int mogsum = 3; // 목숨(mogsum) = 3개


// 플레이어 상태
int is_jumping = 0;
int velocity_y = 0;
int on_ladder = 0;

Enemy enemies[MAX_ENEMIES];
int enemy_count = 0;
Coin coins[MAX_COINS];
int coin_count = 0;

// 터미널 설정
#ifndef _WIN32
struct termios orig_termios;
#endif

// 함수 선언
void measure_map();
void disable_raw_mode();
void enable_raw_mode();
void load_maps();
void init_stage();
void draw_game();
void update_game(char input);
void move_player(char input);
void move_enemies();
void check_collisions();
void play_sound(int type);
// type 0 : enemy collision
// type 1 : coin collect
// type 2 : stage clear
// type 3 : jump
void platform_sleep(int milliseconds);
int kbhit();
int getch();
void clear_terminal();
void sleep_time(int ms);
void title();
void gameover();
void gotoxy(int x, int y);
void gameclear();

int main() {
    /* window 버전 분리 */
#ifdef _WIN32
    /* 윈도우 텍스트 깨짐 현상 픽스 - 출력 인코딩을 'UTF-8'로 설정 */
    SetConsoleOutputCP(65001);
    /* 입력 인코딩을 'UTF-8'로 설정 */
    SetConsoleCP(65001);
#endif
    title();
    srand(time(NULL));

    clear_terminal();
    #ifndef _WIN32
        enable_raw_mode();
    #endif
    // 맵 길이 높이를 측정하기 전에, 스테이지 수만큼 메모리를 할당
    stage_height = (int*)malloc(sizeof(int) * MAX_STAGES);
    stage_width = (int*)malloc(sizeof(int) * MAX_STAGES);
    // 맵 길이를 측정함
    measure_map();

    load_maps();
    init_stage();
    
    char c = '\0';
    int game_over = 0;

    while (!game_over && stage < MAX_STAGES && mogsum > 0) {

        if (kbhit()) {
            c = getch(); //getchar 윈도우, 리눅스 분리
            if (c == 'q') {
                game_over = 1;
                continue;
            }

#ifdef _WIN32
            if (c == -32 || c == 0) { 
                c = getch(); 
                switch (c) {
                    case 72: c = 'w'; break; // Up
                    case 80: c = 's'; break; // Down
                    case 75: c = 'a'; break; // Left
                    case 77: c = 'd'; break; // Right
                }
            }
#else
            if (c == '\x1b') {
                getch(); // '['
                switch (getch()) {
                    case 'A': c = 'w'; break; // Up
                    case 'B': c = 's'; break; // Down
                    case 'C': c = 'd'; break; // Right
                    case 'D': c = 'a'; break; // Left
                }
            }
#endif
        } else {
            c = '\0';
        }

        if (c == 'q') break;

        update_game(c);
        draw_game();
        sleep_time(90);
        
        if (map[stage][player_y][player_x] == 'E') {
            play_sound(2);
            stage++;
            score += 100;
            if (stage < MAX_STAGES) {
                init_stage();
            } else {
                game_over = 1;
                gameclear();
            }
        }
    }

#ifndef _WIN32
    disable_raw_mode();
#endif
    return 0;
}

// 터미널 Raw 모드 활성화/비활성화
#ifndef _WIN32
void disable_raw_mode() { tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios); }
void enable_raw_mode() {
    tcgetattr(STDIN_FILENO, &orig_termios);
    atexit(disable_raw_mode);
    struct termios raw = orig_termios;
    raw.c_lflag &= ~(ECHO | ICANON);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}
#endif

// map 파일을 읽어서, 각 스테이지별 크기를 측정하는 함수
void measure_map(){
    FILE* f = fopen("map.txt", "r");
    if(!f){
        perror("map.txt 파일을 열 수 없습니다.");
        exit(1);
    }
    int height=0, width=0, s = 0;
    char line[128];
    // fgets는 EOF에 도달했을 때, I/O 에러가 발생했을 때, 빈 파일에 호출되었을 때에 NULL이 반환된다.
    while(fgets(line, sizeof(line), f)){
        if((line[0] == '\n' || line[0] == '\r') && height > 0){ // 한 스테이지를 다 읽고, 빈 줄에 도착했을 때(스테이지 구분) = 첫글자가 'r' 혹은 'n'이고, 스테이지의 첫줄이 아닐 때.
            // 측정한 높이와 길이를 현재 스테이지에 맞게 높이 저장
            stage_height[s] = height; 
            stage_width[s] = width;   
            height = 0; width = 0;
            s++;
            continue;
        }
        
        int len = strcspn(line, "\n\r");
        if (len > width)
            width = len;
        height++;
    }
    // EOF 도달 이후 while이 끝나면서 마지막 스테이지는 측정이 안됨
    if (height > 0){
        stage_height[s] = height;
        stage_width[s] = width;
    }
    fclose(f);
}

// 맵 읽어오는 함수
void load_maps() {

    map = (char ***)malloc(sizeof(char**) * MAX_STAGES);

    for (int s = 0; s < MAX_STAGES; s++) {
        map[s] = (char **)malloc(sizeof(char*) * stage_height[s]);

        for (int r = 0; r < stage_height[s]; r++) {
            map[s][r] = (char *)malloc(stage_width[s] + 1);
        }
    }

    FILE *f = fopen("map.txt", "r");
    if (!f) {
        perror("파일 열기 실패");
        exit(1);
    }

    char line[128];
    int s = 0, r = 0;

    while (fgets(line, sizeof(line), f)) {
        if((line[0] == '\n' || line[0] == '\r') && r > 0){
            s++;
            r = 0;
            continue;
        }
        
        if (r < stage_height[s]) {
            line[strcspn(line, "\n\r")] = 0;
            strncpy(map[s][r], line, stage_width[s]);
            map[s][r][stage_width[s]] = '\0';
            r++;
        }
    }

    fclose(f);
}



// 현재 스테이지 초기화
void init_stage() {
    enemy_count = 0;
    coin_count = 0;
    is_jumping = 0;
    velocity_y = 0;

    for (int y = 0; y < stage_height[stage]; y++) {
        for (int x = 0; x < stage_width[stage]; x++) {
            char cell = map[stage][y][x];
            if (cell == 'S') {
                player_x = x;
                player_y = y;
            } else if (cell == 'X' && enemy_count < MAX_ENEMIES) {
                enemies[enemy_count] = (Enemy){x, y, (rand() % 2) * 2 - 1};
                enemy_count++;
            } else if (cell == 'C' && coin_count < MAX_COINS) {
                coins[coin_count++] = (Coin){x, y, 0};
            }
        }
    }
}

// 게임 화면 그리기
void draw_game() {
    clear_terminal();
    printf("Stage: %d | Score: %d\n", stage + 1, score);
    printf("조작: ← → (이동), ↑ ↓ (사다리), Space (점프), q (종료)\n");
    printf("목숨: %d\n", mogsum); // 목숨

    char display_map[stage_height[stage]][stage_width[stage] + 1];
    for(int y=0; y < stage_height[stage]; y++) {
        for(int x=0; x < stage_width[stage]; x++) {
            char cell = map[stage][y][x];
            display_map[y][x] = (cell == 'S' || cell == 'X' || cell == 'C') ? ' ' : cell;
        }
    }

    for(int i=0; i<coin_count; i++)
        if(!coins[i].collected)
            display_map[coins[i].y][coins[i].x]='C';

    for(int i=0; i<enemy_count; i++)
        display_map[enemies[i].y][enemies[i].x]='X';

    display_map[player_y][player_x]='P';

    for (int y = 0; y < stage_height[stage]; y++) {
        for(int x=0; x< stage_width[stage]; x++){
            printf("%c", display_map[y][x]);
        }
        printf("\n");
    }
}


void update_game(char input){
    move_player(input);
    check_collisions(); //동시에 좌표 이동시 충돌감지를 못하여 한번더 추가하여 감지
    move_enemies();
    check_collisions();
}


void move_player(char input){
    int next_x = player_x, next_y = player_y;
    char floor_tile = (player_y + 1 < stage_height[stage]) ? map[stage][player_y + 1][player_x] : '#';
    char current_tile = map[stage][player_y][player_x];

    on_ladder = (current_tile=='H');

    switch(input){
        case 'a': next_x--; break;
        case 'd': next_x++; break;
        case 'w': if (on_ladder) next_y--; break;
        case 's': if (on_ladder && (player_y + 1 < stage_height[stage]) && map[stage][player_y + 1][player_x] != '#') next_y++; break;
        case ' ':
            if(!is_jumping && (floor_tile=='#' || on_ladder)){
                is_jumping = 1;
                velocity_y = -2;
                play_sound(3);
            }
            break;
    }

    if (next_x >= 0 && next_x < stage_width[stage] && map[stage][player_y][next_x] != '#') player_x = next_x;
    
    if (on_ladder && (input == 'w' || input == 's')) {
        if(next_y >= 0 && next_y < stage_height[stage] && map[stage][next_y][player_x] != '#') {
            player_y = next_y;
            is_jumping=0;
            velocity_y=0;
        }
    } else {
        if(is_jumping){
            next_y = player_y + velocity_y;
            
            // 위로 이동 시 천장 충돌 체크
            if(velocity_y<0){
                int is_ceiling = 0; //천장 체크 변수
                for (int y = player_y - 1; y >= next_y; y--) { // 현재 위치에서 목표 위치까지
                    if(next_y>=0 && map[stage][y][player_x] == '#') { //천장 검사
                        if(!(map[stage][player_y][player_x] == 'H' && map[stage][next_y][player_x] != '#')){ //사다리에서는 천장 위로 올라가야 하므로 통과
                            player_y = y + 1; // 목표 위치 사이에 천장이 있다면 천장 아래까지 점프
                            is_jumping = 0;   
                            velocity_y = 0;
                            is_ceiling = 1;
                        }
                        break;
                    }
                    if(map[stage][y][player_x] == 'C'){ //경로에 코인이 있다면
                        player_y--; //한 칸씩 이동하여 충돌 검사
                        check_collisions();
                    }
                }
                if(!is_ceiling) {
                    player_y = next_y;
                }
            }
            else { // 아래로 낙하 시 바닥 충돌 체크
                int is_floor = 0; // 경로에 #가 있는지 나타내는 변수
                for (int y = player_y + 1; y <= next_y; y++) { // 한칸 아래에서, 목표 위치까지. 
                    // 경로 사이에 바닥(#)이 있는지 검사
                    if (map[stage][y][player_x] == '#') {
                        player_y = y - 1; // 있으면 바닥의 한칸 위에 플레이어를 위치
                        is_jumping = 0;   
                        velocity_y = 0;   
                        is_floor = 1;    // 경로에 #이 있으니 1로 변경
                        break; 
                    }
                    if (map[stage][y][player_x] == 'C'){
                        player_y++;
                        check_collisions();
                    }
                }
                // 경로에 #이 없었다면 목표 위치로 이동
                if (!is_floor) {
                    player_y = next_y;
                }
            }
            velocity_y++;

        } else {
            if(floor_tile!='#' && floor_tile!='H')
                player_y++;
        }
    }
}


void move_enemies() {
    for (int i = 0; i < enemy_count; i++) {
        int next_x = enemies[i].x + enemies[i].dir;
        if (next_x < 0 || next_x >= stage_width[stage] || map[stage][enemies[i].y][next_x] == '#' || (enemies[i].y + 1 < stage_height[stage] && map[stage][enemies[i].y + 1][next_x] == ' ')) {
            enemies[i].dir *= -1;
        } else {
            enemies[i].x = next_x;
        }
    }
}

// 충돌 감지 로직
void check_collisions(){
    for(int i=0;i<enemy_count;i++)
        if(player_x==enemies[i].x && player_y==enemies[i].y){
            mogsum--;
            play_sound(0);
            
            if(mogsum <= 0) {
                clear_terminal();
                gameover();
            }

            init_stage();
            return;

        }
    for (int i = 0; i < coin_count; i++) {
        if (!coins[i].collected && player_x == coins[i].x && player_y == coins[i].y) {
            coins[i].collected = 1;
            score += 20;
            play_sound(1);
        }
    }
}
//화면 클리어
void clear_terminal(){
    #ifdef _WIN32
        system("cls");
		gotoxy(1, 1);
    #else
        printf("\x1b[2J\x1b[H");
    #endif
}

//대기 시간
void sleep_time(int ms){
    #ifdef _WIN32
        Sleep(ms); 
    #else
        usleep(ms * 1000);
    #endif
}

// 비동기 키보드 입력 확인
int kbhit() {
    #ifdef _WIN32
        return _kbhit();
    
    #else
    struct termios oldt, newt;
    int ch;
    int oldf;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    fcntl(STDIN_FILENO, F_SETFL, oldf);
    if(ch != EOF) {
        ungetc(ch, stdin);
        return 1;
    }
    return 0;

    #endif
}

int getch(){
    #ifdef _WIN32
        return _getch();
    #else
        return getchar();
    #endif
}

void title(){
    printf("\n\n");
	printf("\n            ┏━━━━━━━━━━━━━━━━━━━━━━━━━━━━┓");
	printf("\n            ┃                            ┃");
	printf("\n            ┃         Nuguri game        ┃");
	printf("\n            ┃                            ┃");
	printf("\n            ┃                            ┃");
	printf("\n            ┃    Press enter to start    ┃");
	printf("\n            ┃                            ┃");
	printf("\n            ┗━━━━━━━━━━━━━━━━━━━━━━━━━━━━┛");
    getchar();
}

void gotoxy(int x, int y) {
#ifdef _WIN32
    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
    COORD position = {x - 1, y-1};
    SetConsoleCursorPosition(console, position);
#else
    printf("\033[%d;%dH", y, x);
#endif
}

void gameover(){
    char c; //재도전, 종료 선택
    while(1){
    clear_terminal();
#ifndef _WIN32
    disable_raw_mode();
#endif
    printf("\n            ┏━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┓");
	printf("\n            ┃                                       ┃");
	printf("\n            ┃               GAME OVER               ┃");
	printf("\n            ┃                                       ┃");
	printf("\n            ┃                                       ┃");
	printf("\n            ┃      생명력을 모두 소진하였습니다.    ┃");
	printf("\n            ┃                       점수 :%4d      ┃", score);
	printf("\n            ┃     다시 도전하시겠습니까?(y/n) :     ┃");
	printf("\n            ┃                                       ┃");
	printf("\n            ┗━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┛");
    gotoxy(49,9);
    scanf(" %c", &c);
    if(c == 'y' || c == 'Y'){
        mogsum = 3;
        score = 0;
        stage = 0;
#ifndef _WIN32
        enable_raw_mode();
#endif
        return;
    }
    else if (c == 'n' || c == 'N'){
        clear_terminal();
        exit(0);
    }
    else continue;
    }
}

void gameclear(){
    clear_terminal();
    printf("\n            ┏━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┓");
	printf("\n            ┃                                       ┃");
	printf("\n            ┃              GAME CLEAR!!!            ┃");
	printf("\n            ┃                                       ┃");
	printf("\n            ┃                                       ┃");
	printf("\n            ┃               축하합니다!             ┃");
	printf("\n            ┃    모든 스테이지를 클리어했습니다!    ┃");
	printf("\n            ┃               최종 점수 :%4d         ┃", score);
	printf("\n            ┃                                       ┃");
	printf("\n            ┗━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┛");
    printf("\n");
}


void play_sound(int type){
    // os 구분 처리
    // win -> beep()
    // mac/linux -> terminal or system('afplay')
    int freq = 0;
    int duration = 0;

    switch (type)
    {
    case 0:
        freq = 200; duration =150; 
        break;
    case 1:
        freq = 700; duration =50; 
        break;
    case 2:
        freq = 800; duration =100; 
        break;
    case 3:
        freq = 500; duration =30; 
        break;
    default:
        return;
    }

    #ifdef _WIN32
    Beep(freq, duration);
    #else
    printf("\a");
    fflush(stdout);
    #endif
}
