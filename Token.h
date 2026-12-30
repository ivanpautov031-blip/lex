#ifndef TOKEN_H
#define TOKEN_H

enum TipTok {
    KON_FAYLA,
    RAZD,
    OPER,
    KONST,
    IDENTIF,
    KLUCH_SLOVO
};

static const char* tipTokVStroku(TipTok tip) {
    switch (tip) {
    case KLUCH_SLOVO:
        return "КЛЮЧЕВОЕ_СЛОВО";
    case IDENTIF:
        return "ИДЕНТИФИКАТОР";
    case KONST:
        return "КОНСТАНТА";
    case OPER:
        return "ОПЕРАТОР";
    case RAZD:
        return "РАЗДЕЛИТЕЛЬ";
    case KON_FAYLA:
        return "КОНЕЦ_ФАЙЛА";
    default:
        return "НЕИЗВЕСТНО";
    }
}

struct OshLeks {
    char soobshenie[512];
    int stroka;
    int poz;
    OshLeks* sled;
};

struct Tok {
    TipTok tip;
    char znachenie[150];
    int stroka;
    int poz;
};

struct UzlSpTok {
    Tok tok;
    UzlSpTok* sled;
};

#endif