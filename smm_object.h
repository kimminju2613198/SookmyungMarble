#ifndef SMM_OBJECT_H
#define SMM_OBJECT_H
#include "smm_common.h"

/* 노드 유형 (marbleBoardConfig.txt의 두 번째 값) */
typedef enum {
    SMMNODE_LECTURE,     /* 0 강의 */
    SMMNODE_RESTAURANT,  /* 1 식당 */
    SMMNODE_LABORATORY,  /* 2 실험실 */
    SMMNODE_HOME,        /* 3 집 */
    SMMNODE_GOTOLAB,     /* 4 실험 */
    SMMNODE_FOODCHANCE,  /* 5 보충찬스 */
    SMMNODE_FESTIVAL,    /* 6 축제 */
    SMMNODE_TYPE_MAX
} smmNode_e;

/* 성적 */
typedef enum {
    GRADE_AP, GRADE_A0, GRADE_AM,
    GRADE_BP, GRADE_B0, GRADE_BM,
    GRADE_CP, GRADE_C0, GRADE_CM,
    GRADE_MAX
} smmGrade_e;

/* 객체 종류: 노드, 음식카드, 축제카드, 수강 이력을 하나의 구조체로 표현 */
typedef enum {
    SMMOBJ_NODE,
    SMMOBJ_FOOD,
    SMMOBJ_FEST,
    SMMOBJ_GRADE
} smmObjType_e;

/* 객체 생성/해제 (구조체 정의는 smm_object.c 내부에만 존재) */
void *smmObj_genObject(const char *name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade);
void smmObj_free(void *obj);

/* 멤버 접근 함수 */
const char *smmObj_getName(const void *obj);
smmObjType_e smmObj_getObjType(const void *obj);
int smmObj_getType(const void *obj);
int smmObj_getCredit(const void *obj);
int smmObj_getEnergy(const void *obj);
smmGrade_e smmObj_getGrade(const void *obj);

/* 문자열 변환 */
const char *smmObj_getTypeName(int type);
const char *smmObj_getGradeName(smmGrade_e grade);
#endif
