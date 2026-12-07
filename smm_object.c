#include "smm_object.h"

/* 노드, 음식카드, 축제카드, 수강 이력을 모두 표현하는 단일 구조체 (이 파일 내부에서만 사용) */
typedef struct {
    char name[MAX_CHARNAME];  /* 노드 이름 / 음식 이름 / 축제 미션 / 강의 이름 */
    smmObjType_e objType;     /* 객체 종류 */
    int type;                 /* 노드 유형 (노드일 때만 의미) */
    int credit;               /* 학점 (강의 노드, 수강 이력) */
    int energy;               /* 소요/보충 에너지 (노드, 음식카드) */
    smmGrade_e grade;         /* 성적 (수강 이력) */
} smmObject_t;

static const char *const typeNames[SMMNODE_TYPE_MAX] = {
    "강의", "식당", "실험실", "집", "실험", "보충찬스", "축제"
};
static const char *const gradeNames[GRADE_MAX] = {
    "A+", "A0", "A-", "B+", "B0", "B-", "C+", "C0", "C-"
};

void *smmObj_genObject(const char *name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade) {
    smmObject_t *p;
    if (name == NULL) return NULL;
    if (objType == SMMOBJ_NODE && (type < 0 || type >= SMMNODE_TYPE_MAX)) return NULL;
    if (objType == SMMOBJ_GRADE && ((int)grade < 0 || (int)grade >= GRADE_MAX)) return NULL;

    p = (smmObject_t *)calloc(1, sizeof(smmObject_t));
    if (p == NULL) return NULL;

    strncpy(p->name, name, MAX_CHARNAME - 1);
    p->name[MAX_CHARNAME - 1] = '\0';
    p->objType = objType;
    p->type = type;
    p->credit = credit;
    p->energy = energy;
    p->grade = grade;
    return p;
}

void smmObj_free(void *obj) { free(obj); }

const char *smmObj_getName(const void *obj) {
    return obj ? ((const smmObject_t *)obj)->name : "";
}
smmObjType_e smmObj_getObjType(const void *obj) {
    return obj ? ((const smmObject_t *)obj)->objType : SMMOBJ_NODE;
}
int smmObj_getType(const void *obj) {
    return obj ? ((const smmObject_t *)obj)->type : -1;
}
int smmObj_getCredit(const void *obj) {
    return obj ? ((const smmObject_t *)obj)->credit : 0;
}
int smmObj_getEnergy(const void *obj) {
    return obj ? ((const smmObject_t *)obj)->energy : 0;
}
smmGrade_e smmObj_getGrade(const void *obj) {
    return obj ? ((const smmObject_t *)obj)->grade : GRADE_MAX;
}

const char *smmObj_getTypeName(int type) {
    return (type >= 0 && type < SMMNODE_TYPE_MAX) ? typeNames[type] : "알 수 없음";
}
const char *smmObj_getGradeName(smmGrade_e grade) {
    return ((int)grade >= 0 && (int)grade < GRADE_MAX) ? gradeNames[grade] : "N/A";
}
