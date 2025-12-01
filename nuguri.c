#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#define usleep(x) Sleep((x)/1000)
#else
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>
#endif

#define MAP_WIDTH 40
#define MAP_HEIGHT 20
#define MAX_STAGES 2
#define MAX_ENEMIES 15
#define MAX_COINS 30

/*
40번째 줄: 목숨 전역 변수 추가
96번째 줄: while 조건 수정
          (and조건에 목숨이 0 보다 많으면 계속 와알문 작동하도록 추가)
139번째 줄: 목숨 출력
237번째 줄: void check_collisions() 수정
           (목숨 감소 + 소멸 시 게임 종료 + 스테이지 리셋)
*/

typedef struct {
    int x, y;
    int dir;
} Enemy;

typedef struct {
    int x, y;
    int collected;
} Coin;

char map[MAX_STAGES][MAP_HEIGHT][MAP_WIDTH + 1];
int player_x, player_y;
int stage = 0;
int score = 0;
int mogsum = 3; // 목숨(mogsum) = 3개

int is_jumping = 0;
int velocity_y = 0;
int on_ladder = 0;

Enemy enemies[MAX_ENEMIES];
int enemy_count = 0;
Coin coins[MAX_COINS];
int coin_count = 0;

#ifndef _WIN32
struct termios orig_termios;
#endif

void disable_raw_mode();
void enable_raw_mode();
void load_maps();
void init_stage();
void draw_game();
void update_game(char input);
void move_player(char input);
void move_enemies();
void check_collisions();
int kbhit();

int main() {
    srand(time(NULL));

#ifdef _WIN32
    system("cls");
#else
    enable_raw_mode();
#endif

    printf("프로그램 시작됨!\n");

    load_maps();
    init_stage();

    printf("게임 준비 완료! 아무 키나 누르면 시작!\n");
    while (!kbhit()) {}
#ifdef _WIN32
    _getch();
#else
    getchar();
#endif

    char c = '\0';
    int game_over = 0;

    while (!game_over && stage < MAX_STAGES && mogsum > 0) {

        if (kbhit()) {
#ifdef _WIN32
            c = _getch();
#else
            c = getchar();
#endif
        } else {
            c = '\0';
        }

        if (c == 'q') break;

        update_game(c);
        draw_game();
        usleep(80000);

        if (map[stage][player_y][player_x] == 'E') {
            stage++;
            score += 100;
            if (stage < MAX_STAGES) {
                init_stage();
            } else {
                printf("축하합니다! 모든 스테이지 클리어했습니다!\n");
                printf("최종 점수: %d\n", score);
                break;
            }
        }
    }

#ifndef _WIN32
    disable_raw_mode();
#endif
    return 0;
}


void draw_game() {
#ifdef _WIN32
    system("cls");
#else
    printf("\x1b[2J\x1b[H");
#endif

    printf("Stage: %d | Score: %d\n", stage + 1, score);
    printf("조작: ← → (이동), ↑ ↓ (사다리), Space (점프), q (종료)\n");
    printf("목숨: %d\n", mogsum); // 목숨

    char display_map[MAP_HEIGHT][MAP_WIDTH + 1];

    for(int y=0; y<MAP_HEIGHT; y++){
        for(int x=0; x<MAP_WIDTH; x++){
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

    for(int y=0; y<MAP_HEIGHT; y++){
        for(int x=0; x<MAP_WIDTH; x++)
            printf("%c", display_map[y][x]);
        printf("\n");
    }
}


void update_game(char input){
    move_player(input);
    move_enemies();
    check_collisions();
}


void move_player(char input){
    int next_x = player_x, next_y = player_y;
    char floor_tile = (player_y+1 < MAP_HEIGHT)? map[stage][player_y+1][player_x] : '#';
    char current_tile = map[stage][player_y][player_x];

    on_ladder = (current_tile=='H');

    switch(input){
        case 'a': next_x--; break;
        case 'd': next_x++; break;
        case 'w': if(on_ladder) next_y--; break;
        case 's': if(on_ladder && map[stage][player_y+1][player_x]!='#') next_y++; break;
        case ' ':
            if(!is_jumping && (floor_tile=='#' || on_ladder)){
                is_jumping = 1;
                velocity_y = -2;
            }
            break;
    }

    if(next_x>=0 && next_x<MAP_WIDTH && map[stage][player_y][next_x]!='#')
        player_x = next_x;

    if(on_ladder && (input=='w' || input=='s')){
        if(next_y>=0 && next_y<MAP_HEIGHT && map[stage][next_y][player_x]!='#'){
            player_y = next_y;
            is_jumping=0;
            velocity_y=0;
        }
    } else {
        if(is_jumping){
            next_y = player_y + velocity_y;
            if(next_y<0) next_y=0;
            velocity_y++;

            if(next_y<MAP_HEIGHT)
                player_y = next_y;

            if(map[stage][player_y+1][player_x]=='#'){
                is_jumping=0;
                velocity_y=0;
            }
        } else {
            if(floor_tile!='#' && floor_tile!='H')
                player_y++;
        }
    }
}


void move_enemies(){
    for(int i=0;i<enemy_count;i++){
        int nx=enemies[i].x+enemies[i].dir;
        if(nx<0 || nx>=MAP_WIDTH || map[stage][enemies[i].y][nx]=='#')
            enemies[i].dir*=-1;
        else
            enemies[i].x=nx;
    }
}


void check_collisions(){
    for(int i=0;i<enemy_count;i++)
        if(player_x==enemies[i].x && player_y==enemies[i].y){
            mogsum--;
            
            if(mogsum <= 0) {
                #ifdef _WIN32
                    system("cls");
                #else
                    printf("\x1b[2J\x1b[H");
                #endif
                    printf("게임 종료\n");
                    printf("점수: %d\n", score);
                    exit(0);
            }

            init_stage();
            return;

        }

    for(int i=0;i<coin_count;i++)
        if(!coins[i].collected && player_x==coins[i].x && player_y==coins[i].y){
            coins[i].collected=1;
            score+=20;
        }
}


int kbhit(){
#ifdef _WIN32
    return _kbhit();
#else
    struct termios oldt,newt;
    int ch,oldf;
    tcgetattr(STDIN_FILENO,&oldt);
    newt=oldt;
    newt.c_lflag &= ~(ICANON|ECHO);
    tcsetattr(STDIN_FILENO,TCSANOW,&newt);
    oldf=fcntl(STDIN_FILENO,F_GETFL,0);
    fcntl(STDIN_FILENO,F_SETFL,oldf|O_NONBLOCK);
    ch=getchar();
    tcsetattr(STDIN_FILENO,TCSANOW,&oldt);
    fcntl(STDIN_FILENO,F_SETFL,oldf);
    if(ch!=EOF){
        ungetc(ch,stdin);
        return 1;
    }
    return 0;
#endif
}
