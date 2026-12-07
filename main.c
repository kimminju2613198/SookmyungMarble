#include "smm_common.h"
#include "smm_object.h"
#include "smm_database.h"
#ifdef _WIN32
#include <windows.h>
#endif

#define BOARDFILEPATH     "marbleBoardConfig.txt"
#define FOODFILEPATH      "marbleFoodConfig.txt"
#define FESTFILEPATH      "marbleFestConfig.txt"      /* 문제 정의서의 파일명 */
#define FESTFILEPATH_ALT  "marbleFestivalConfig.txt"  /* 베이스코드의 파일명 */

/* 플레이어 정보 */
typedef struct {
    char name[MAX_CHARNAME];
    int position;       /* 현재 노드 번호 */
    int energy;         /* 현재 에너지 (음수 가능) */
    int credit;         /* 누적 학점 */
    int experimenting;  /* 실험중 상태 여부 */
    int expThreshold;   /* 실험 성공 기준값 */
} smmPlayer_t;

static int board_nr, food_nr, festival_nr, player_nr;
static int lab_pos = -1;   /* 실험실 노드 번호 */
static smmPlayer_t *players;

/* ---------------- 입력 ---------------- */

/* 문자열 끝에서 잘린 UTF-8 한글(멀티바이트) 조각을 제거 */
static void trim_partial_utf8(char *s) {
    size_t len = strlen(s), start = len, need;
    unsigned char c;
    while (start > 0 && ((unsigned char)s[start - 1] & 0xC0) == 0x80) start--;
    if (start == 0) return;
    c = (unsigned char)s[start - 1];
    if (c < 0x80) return;                       /* 마지막 글자가 ASCII */
    need = (c >= 0xF0) ? 4 : (c >= 0xE0) ? 3 : 2;
    if (len - (start - 1) < need) s[start - 1] = '\0';
}

/* 문자열 앞의 UTF-8 BOM(메모장 저장 시 생김) 제거 */
static void strip_bom(char *s) {
    if ((unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF)
        memmove(s, s + 3, strlen(s + 3) + 1);
}

/* 한 줄을 읽고 버퍼에 다 들어가지 않은 나머지는 버림. EOF면 0 반환 */
static int read_line(char *buf, int size) {
    size_t len;
    fflush(stdout);  /* 입력 전에 안내 문구가 반드시 보이도록 */
    if (fgets(buf, size, stdin) == NULL) return 0;
    len = strcspn(buf, "\r\n");
    if (buf[len] == '\0') {  /* 줄바꿈이 없음 = 입력이 버퍼보다 김 */
        int c;
        while ((c = getchar()) != '\n' && c != EOF) ;
        trim_partial_utf8(buf);
    } else {
        buf[len] = '\0';
    }
    return 1;
}

/* ---------------- 설정 파일 읽기 ---------------- */

static int load_config(void) {
    FILE *fp;
    char name[MAX_CHARNAME];
    int type, credit, energy, i;
    void *obj;

    /* 1. 보드 */
    fp = fopen(BOARDFILEPATH, "r");
    if (fp == NULL) {
        fprintf(stderr, "[ERROR] %s 파일을 열 수 없습니다. 실행 파일과 같은 폴더에 두세요.\n", BOARDFILEPATH);
        return 0;
    }
    while (fscanf(fp, "%199s %d %d %d", name, &type, &credit, &energy) == 4) {
        strip_bom(name);
        obj = smmObj_genObject(name, SMMOBJ_NODE, type, credit, energy, GRADE_AP);
        if (obj == NULL) {
            fprintf(stderr, "[ERROR] 잘못된 노드 설정입니다: %s %d\n", name, type);
            fclose(fp);
            return 0;
        }
        if (smmdb_addTail(LISTNO_NODE, obj) != 0) { smmObj_free(obj); fclose(fp); return 0; }
        board_nr++;
    }
    if (!feof(fp)) {
        fprintf(stderr, "[ERROR] %s %d번째 줄의 형식이 잘못되었습니다. (이름 유형 학점 에너지)\n", BOARDFILEPATH, board_nr + 1);
        fclose(fp);
        return 0;
    }
    fclose(fp);

    if (board_nr == 0) {
        fprintf(stderr, "[ERROR] 보드 노드가 하나도 없습니다.\n");
        return 0;
    }
    if (smmObj_getType(smmdb_getData(LISTNO_NODE, 0)) != SMMNODE_HOME) {
        fprintf(stderr, "[ERROR] 첫 번째 노드는 반드시 '집'(유형 3)이어야 합니다.\n");
        return 0;
    }
    for (i = 0; i < board_nr; i++) {
        if (smmObj_getType(smmdb_getData(LISTNO_NODE, i)) == SMMNODE_LABORATORY) { lab_pos = i; break; }
    }

    /* 2. 음식카드 */
    fp = fopen(FOODFILEPATH, "r");
    if (fp == NULL) { fprintf(stderr, "[ERROR] %s 파일을 열 수 없습니다.\n", FOODFILEPATH); return 0; }
    while (fscanf(fp, "%199s %d", name, &energy) == 2) {
        strip_bom(name);
        obj = smmObj_genObject(name, SMMOBJ_FOOD, 0, 0, energy, GRADE_AP);
        if (obj == NULL || smmdb_addTail(LISTNO_FOODCARD, obj) != 0) { smmObj_free(obj); fclose(fp); return 0; }
        food_nr++;
    }
    if (!feof(fp)) {
        fprintf(stderr, "[ERROR] %s %d번째 줄의 형식이 잘못되었습니다. (이름 에너지)\n", FOODFILEPATH, food_nr + 1);
        fclose(fp);
        return 0;
    }
    fclose(fp);

    /* 3. 축제카드 (한 줄 = 카드 한 장) */
    fp = fopen(FESTFILEPATH, "r");
    if (fp == NULL) fp = fopen(FESTFILEPATH_ALT, "r");
    if (fp == NULL) {
        fprintf(stderr, "[ERROR] %s (또는 %s) 파일을 열 수 없습니다.\n", FESTFILEPATH, FESTFILEPATH_ALT);
        return 0;
    }
    while (fgets(name, sizeof(name), fp) != NULL) {
        size_t len = strcspn(name, "\r\n");
        if (name[len] == '\0') {  /* 한 줄이 너무 길면 나머지는 버림 (다음 카드로 넘어가지 않게) */
            int c;
            while ((c = fgetc(fp)) != '\n' && c != EOF) ;
            trim_partial_utf8(name);
        }
        name[len] = '\0';
        strip_bom(name);
        if (name[0] == '\0') continue;
        obj = smmObj_genObject(name, SMMOBJ_FEST, 0, 0, 0, GRADE_AP);
        if (obj == NULL || smmdb_addTail(LISTNO_FESTCARD, obj) != 0) { smmObj_free(obj); fclose(fp); return 0; }
        festival_nr++;
    }
    fclose(fp);
    return 1;
}

/* ---------------- 출력 ---------------- */

static void print_board(void) {
    int i;
    void *node;
    puts("\n[보드 구성]");
    for (i = 0; i < board_nr; i++) {
        node = smmdb_getData(LISTNO_NODE, i);
        printf("  %2d. %s (%s) 학점:%d 에너지:%d\n", i, smmObj_getName(node),
               smmObj_getTypeName(smmObj_getType(node)), smmObj_getCredit(node), smmObj_getEnergy(node));
    }
}

static void print_player_status(void) {
    int i;
    puts("\n================ 플레이어 현황 ================");
    for (i = 0; i < player_nr; i++) {
        smmPlayer_t *p = &players[i];
        printf("%d. %s | 위치: %d번 %s | ", i + 1, p->name, p->position,
               smmObj_getName(smmdb_getData(LISTNO_NODE, p->position)));
        if (p->experimenting) printf("실험중(성공 기준 %d 이상)", p->expThreshold);
        else printf("실험중 아님");
        printf(" | 누적학점: %d/%d | 에너지: %d\n", p->credit, GRADUATE_CREDIT, p->energy);
    }
    puts("================================================");
}

static void print_grades(int player) {
    int i, list = LISTNO_OFFSET_GRADE + player, len = smmdb_len(list);
    void *g;
    printf("\n[%s의 수강 이력]\n", players[player].name);
    if (len == 0) { puts("  아직 수강한 강의가 없습니다."); return; }
    for (i = 0; i < len; i++) {
        g = smmdb_getData(list, i);
        printf("  - 강의: %s, 학점: %d, 성적: %s\n", smmObj_getName(g), smmObj_getCredit(g),
               smmObj_getGradeName(smmObj_getGrade(g)));
    }
}

/* ---------------- 게임 동작 ---------------- */

/* 주사위 굴리기. EOF면 -1 반환 */
static int roll_die(int player) {
    char line[32];
    printf("%s 차례입니다. Enter를 눌러 주사위를 굴리세요 (g: 수강 이력 보기): ", players[player].name);
    if (!read_line(line, sizeof(line))) return -1;
    if (line[0] == 'g' || line[0] == 'G') {
        print_grades(player);
        printf("Enter를 눌러 주사위를 굴리세요: ");
        if (!read_line(line, sizeof(line))) return -1;
    }
    return rand() % MAX_DIE + 1;
}

static int has_taken_lecture(int player, const char *name) {
    int i, list = LISTNO_OFFSET_GRADE + player, len = smmdb_len(list);
    for (i = 0; i < len; i++) {
        if (strcmp(smmObj_getName(smmdb_getData(list, i)), name) == 0) return 1;
    }
    return 0;
}

/* 한 칸씩 이동하며 지나가는 노드를 출력. 집을 지나면 에너지 보충.
   졸업 학점을 채운 상태로 집에 도착하면 1 반환 (게임 즉시 종료) */
static int move_player(int player, int steps) {
    smmPlayer_t *p = &players[player];
    void *home = smmdb_getData(LISTNO_NODE, 0);
    int i;

    printf("이동 경로: %s", smmObj_getName(smmdb_getData(LISTNO_NODE, p->position)));
    for (i = 0; i < steps; i++) {
        p->position = (p->position + 1) % board_nr;
        printf(" -> %s", smmObj_getName(smmdb_getData(LISTNO_NODE, p->position)));
        if (p->position == 0) {
            p->energy += smmObj_getEnergy(home);
            printf("(집 통과: 에너지 +%d)", smmObj_getEnergy(home));
            if (p->credit >= GRADUATE_CREDIT) {
                printf("\n");
                return 1;
            }
        }
    }
    printf("\n");
    return 0;
}

/* 실험중인 플레이어의 실험 시도. 성공 1, 실패 0, EOF -1 */
static int try_experiment(int player) {
    smmPlayer_t *p = &players[player];
    void *lab = smmdb_getData(LISTNO_NODE, lab_pos);
    char line[32];
    int die;

    printf("%s님은 실험중입니다 (성공 기준: %d 이상). Enter를 눌러 실험 주사위를 굴리세요: ",
           p->name, p->expThreshold);
    if (!read_line(line, sizeof(line))) return -1;
    die = rand() % MAX_DIE + 1;
    p->energy -= smmObj_getEnergy(lab);
    printf("실험 주사위: %d (에너지 -%d, 현재 에너지 %d)\n", die, smmObj_getEnergy(lab), p->energy);

    if (die >= p->expThreshold) {
        p->experimenting = 0;
        puts("실험 성공! 실험이 종료되어 이번 턴에 이동할 수 있습니다.");
        return 1;
    }
    puts("실험 실패... 이동하지 못하고 실험실에 머무릅니다.");
    return 0;
}

/* 도착한 노드의 동작 수행. EOF면 -1 반환 */
static int action_node(int player) {
    smmPlayer_t *p = &players[player];
    void *node = smmdb_getData(LISTNO_NODE, p->position);
    const char *name = smmObj_getName(node);
    int type = smmObj_getType(node);
    int credit = smmObj_getCredit(node);
    int energy = smmObj_getEnergy(node);
    char line[32];
    void *card;

    printf("\n▶ 도착: %s (%s)\n", name, smmObj_getTypeName(type));

    switch (type) {
    case SMMNODE_LECTURE:
        if (has_taken_lecture(player, name)) {
            puts("이미 수강한 강의입니다. 다시 수강할 수 없습니다.");
        } else if (p->energy < energy) {
            printf("에너지가 부족해 수강할 수 없습니다. (필요 %d, 현재 %d)\n", energy, p->energy);
        } else {
            while (1) {
                printf("'%s' (%d학점, 에너지 %d 소요) 수강하시겠습니까? (y: 수강 / n: 드랍): ", name, credit, energy);
                if (!read_line(line, sizeof(line))) return -1;
                if (line[0] == 'y' || line[0] == 'Y' || line[0] == 'n' || line[0] == 'N') break;
                puts("y 또는 n을 입력하세요.");
            }
            if (line[0] == 'n' || line[0] == 'N') {
                puts("강의를 드랍했습니다.");
            } else {
                smmGrade_e grade = (smmGrade_e)(rand() % GRADE_MAX);
                void *record = smmObj_genObject(name, SMMOBJ_GRADE, 0, credit, 0, grade);
                if (record == NULL || smmdb_addTail(LISTNO_OFFSET_GRADE + player, record) != 0) {
                    smmObj_free(record);
                    puts("[ERROR] 수강 이력 저장에 실패했습니다.");
                    break;
                }
                p->energy -= energy;
                p->credit += credit;
                printf("수강 완료! %d학점 취득, 성적: %s, 에너지 -%d\n", credit, smmObj_getGradeName(grade), energy);
                if (p->credit >= GRADUATE_CREDIT)
                    puts("졸업 학점을 모두 채웠습니다! 집으로 돌아가면 졸업합니다.");
            }
        }
        break;

    case SMMNODE_RESTAURANT:
        p->energy += energy;
        printf("식사를 했습니다. 에너지 +%d\n", energy);
        break;

    case SMMNODE_LABORATORY:
        puts("실험실에 들렀습니다. (실험중 상태가 아니므로 아무 일도 일어나지 않습니다)");
        break;

    case SMMNODE_HOME:
        puts("집에 도착했습니다.");
        break;

    case SMMNODE_GOTOLAB:
        if (lab_pos < 0) {
            puts("보드에 실험실이 없어 실험을 할 수 없습니다.");
            break;
        }
        p->experimenting = 1;
        p->expThreshold = rand() % MAX_DIE + 1;
        p->position = lab_pos;
        printf("실험중 상태가 되어 %s(으)로 이동합니다. (실험 성공 기준: %d 이상)\n",
               smmObj_getName(smmdb_getData(LISTNO_NODE, lab_pos)), p->expThreshold);
        break;

    case SMMNODE_FOODCHANCE:
        if (food_nr == 0) { puts("음식카드가 없습니다."); break; }
        card = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
        p->energy += smmObj_getEnergy(card);
        printf("음식카드: %s! 에너지 %+d\n", smmObj_getName(card), smmObj_getEnergy(card));
        break;

    case SMMNODE_FESTIVAL:
        if (festival_nr == 0) { puts("축제카드가 없습니다."); break; }
        card = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
        printf("축제 미션: %s\n", smmObj_getName(card));
        printf("미션을 수행한 뒤 Enter를 누르세요: ");
        if (!read_line(line, sizeof(line))) return -1;
        puts("미션 완료!");
        break;
    }

    printf("현재 에너지: %d, 누적 학점: %d / %d\n", p->energy, p->credit, GRADUATE_CREDIT);
    return 0;
}

static void cleanup(void) {
    int i;
    smmdb_clear(LISTNO_NODE, smmObj_free);
    smmdb_clear(LISTNO_FOODCARD, smmObj_free);
    smmdb_clear(LISTNO_FESTCARD, smmObj_free);
    for (i = 0; i < MAX_PLAYER; i++) smmdb_clear(LISTNO_OFFSET_GRADE + i, smmObj_free);
    free(players);
}

int main(void) {
    int i, turn = 0, winner = -1;
    char input[MAX_CHARNAME];

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);  /* 한글 출력 깨짐 방지 */
    SetConsoleCP(CP_UTF8);
#endif
    srand((unsigned int)time(NULL));

    puts("===============================================");
    puts("          숙명 모두의마블 : 졸업 대작전");
    puts("===============================================");

    if (!load_config()) { cleanup(); return 1; }
    printf("게임 데이터 로드 완료: 보드 %d칸, 음식카드 %d장, 축제카드 %d장\n", board_nr, food_nr, festival_nr);
    print_board();

    /* 플레이어 설정 */
    do {
        printf("\n플레이어 수를 입력하세요 (1~%d): ", MAX_PLAYER);
        if (!read_line(input, sizeof(input))) { cleanup(); return 1; }
        player_nr = atoi(input);
    } while (player_nr < 1 || player_nr > MAX_PLAYER);

    players = (smmPlayer_t *)calloc((size_t)player_nr, sizeof(smmPlayer_t));
    if (players == NULL) { puts("플레이어 메모리 할당 실패"); cleanup(); return 1; }

    for (i = 0; i < player_nr; i++) {
        printf("플레이어 %d 이름: ", i + 1);
        if (!read_line(players[i].name, sizeof(players[i].name)) || players[i].name[0] == '\0')
            snprintf(players[i].name, sizeof(players[i].name), "Player%d", i + 1);
        players[i].position = 0;
        players[i].energy = smmObj_getEnergy(smmdb_getData(LISTNO_NODE, 0));  /* 집의 보충 에너지로 초기화 */
    }

    printf("\n[게임 규칙] 강의를 수강해 %d학점 이상을 채운 뒤 집으로 돌아오면 졸업합니다!\n", GRADUATE_CREDIT);

    /* 게임 진행 */
    while (1) {
        int player = turn % player_nr, die, result;

        printf("\n\n================== Turn %d : %s ==================", turn + 1, players[player].name);
        print_player_status();

        if (players[player].experimenting) {
            result = try_experiment(player);
            if (result < 0) break;
            if (result == 0) { turn++; continue; }
        }

        die = roll_die(player);
        if (die < 0) break;
        printf("주사위 결과: %d\n", die);

        if (move_player(player, die)) { winner = player; break; }
        if (action_node(player) < 0) break;
        turn++;
    }

    if (winner >= 0) {
        print_player_status();
        printf("\n🎓 축하합니다! %s님이 %d학점을 이수하고 집에 도착해 졸업했습니다!\n",
               players[winner].name, players[winner].credit);
        print_grades(winner);
    } else {
        puts("\n입력이 종료되어 게임을 중단합니다.");
    }

    cleanup();
    puts("\n게임을 종료합니다.");
    return 0;
}
