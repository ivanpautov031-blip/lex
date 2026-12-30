#include "Leks.h"
#include <cstring>
#include <cstdio>

Leks::Leks(const char* imyaFaila)
    : tekStroka(1), tekPoz(1),
    spisokOsh(nullptr), posledOsh(nullptr),
    perviyTok(nullptr), posledTok(nullptr) {
    fail = nullptr;
    errno_t osh = fopen_s(&fail, imyaFaila, "rb");
    if (osh != 0 || fail == nullptr) {
        dobavitOsh("Не удалось открыть входной файл", 0, 0);
        tekSim = EOF;
    }
    else {
        tekSim = fgetc(fail);
    }
    hashtab = new Hashtab();
}

Leks::~Leks() {
    if (fail) {
        fclose(fail);
    }
    delete hashtab;
    OshLeks* t = spisokOsh;
    while (t) {
        OshLeks* v = t;
        t = t->sled;
        delete v;
    }
    UzlSpTok* u = perviyTok;
    while (u) {
        UzlSpTok* v = u;
        u = u->sled;
        delete v;
    }
}

void Leks::kopir(char* kuda, const char* otkuda, size_t maxD) {
    strncpy_s(kuda, maxD, otkuda, _TRUNCATE);
}

bool Leks::etoCifra(int s) {
    if (s >= '0' && s <= '9') {
        return true;
    }
    return false;
}

bool Leks::etoBukva(int s) {
    if ((s >= 'a' && s <= 'z') || (s >= 'A' && s <= 'Z')) {
        return true;
    }
    return false;
}

bool Leks::etoOperaStart(int s) {
    if (s == '=' || s == '!' || s == '<' || s == '>') {
        return true;
    }
    return false;
}

void Leks::shagnut() {
    if (tekSim == '\n') {
        tekStroka++;
        tekPoz = 1;
    }
    else if (tekSim != EOF) {
        tekPoz++;
    }
    if (fail) {
        tekSim = fgetc(fail);
    }
    else {
        tekSim = EOF;
    }
}

void Leks::propustProbeli() {
    while (tekSim != EOF) {
        if (tekSim == ' ' || tekSim == '\t' ||
            tekSim == '\r' || tekSim == '\n') {
            shagnut();
        }
        else {
            break;
        }
    }
}

Tok Leks::sozdatTok(TipTok tip, const char* zn, int str, int poz) {
    Tok t;
    t.tip = tip;
    kopir(t.znachenie, zn, 150);
    t.stroka = str;
    t.poz = poz;
    return t;
}

void Leks::dobavitTok(const Tok& t) {
    UzlSpTok* nov = new UzlSpTok;
    nov->tok = t;
    nov->sled = nullptr;
    if (!perviyTok) {
        perviyTok = nov;
        posledTok = nov;
    }
    else {
        posledTok->sled = nov;
        posledTok = nov;
    }
}

void Leks::dobavitOsh(const char* soob, int str, int poz) {
    OshLeks* nov = new OshLeks;
    kopir(nov->soobshenie, soob, 512);
    nov->stroka = str;
    nov->poz = poz;
    nov->sled = nullptr;
    if (!spisokOsh) {
        spisokOsh = nov;
        posledOsh = nov;
    }
    else {
        posledOsh->sled = nov;
        posledOsh = nov;
    }
}

void Leks::vstavkaVHash(const char* leks, TipTok tip, int str, int poz) {
    if (hashtab->vstavka(leks, tip) == -1) {
        char buf[512];
        sprintf_s(buf, 512,
            "Переполнение хеш-таблицы: нет свободных ячеек для '%s'", leks);
        dobavitOsh(buf, str, poz);
    }
}

void Leks::pechatOsh(FILE* vihod) {
    OshLeks* t = spisokOsh;
    while (t) {
        fprintf(vihod, "Лексическая ошибка (строка %d, позиция %d): %s\n",
            t->stroka, t->poz, t->soobshenie);
        t = t->sled;
    }
}

void Leks::pechatPosled(FILE* vihod) {
    fprintf(vihod, "\n=== Последовательность токенов ===\n");
    UzlSpTok* t = perviyTok;
    while (t) {
        fprintf(vihod, "%d:%d %s '%s'\n",
            t->tok.stroka, t->tok.poz,
            tipTokVStroku(t->tok.tip),
            t->tok.znachenie);
        t = t->sled;
    }
}

Tok Leks::vzyatSledTok() {
    while (true) {
        propustProbeli();

        if (tekSim == EOF) {
            Tok t;
            t.tip = KON_FAYLA;
            kopir(t.znachenie, "", 150);
            t.stroka = tekStroka;
            t.poz = tekPoz;
            dobavitTok(t);
            return t;
        }

        int sim = tekSim;
        int nStr = tekStroka;
        int nPoz = tekPoz;

        if (sim == '(' || sim == ')' ||
            sim == '{' || sim == '}' ||
            sim == ',' || sim == ';' ||
            sim == '+' || sim == '-') {
            char buf[4];
            buf[0] = (char)sim;
            buf[1] = 0;
            shagnut();
            TipTok tip;
            if (sim == '+' || sim == '-') {
                tip = OPER;
            }
            else {
                tip = RAZD;
            }
            vstavkaVHash(buf, tip, nStr, nPoz);
            Tok t = sozdatTok(tip, buf, nStr, nPoz);
            dobavitTok(t);
            return t;
        }

        if (etoOperaStart(sim)) {
            char buf[5];
            buf[0] = (char)sim;
            buf[1] = 0;
            buf[2] = 0;
            shagnut();
            if (tekSim != EOF) {
                char sled = (char)tekSim;
                if ((sim == '=' && sled == '=') ||
                    (sim == '!' && sled == '=') ||
                    (sim == '<' && sled == '=') ||
                    (sim == '>' && sled == '=')) {
                    buf[1] = sled;
                    buf[2] = 0;
                    shagnut();
                }
                else if (sim == '!') {
                    char bo[512];
                    sprintf_s(bo, 512,
                        "Недопустимый символ '!' (ожидался оператор '!=')");
                    dobavitOsh(bo, nStr, nPoz);
                    continue;
                }
            }
            else if (sim == '!') {
                char bo[512];
                sprintf_s(bo, 512,
                    "Недопустимый символ '!' (ожидался оператор '!=')");
                dobavitOsh(bo, nStr, nPoz);
                continue;
            }
            vstavkaVHash(buf, OPER, nStr, nPoz);
            Tok t = sozdatTok(OPER, buf, nStr, nPoz);
            dobavitTok(t);
            return t;
        }

        if (etoCifra(sim)) {
            char buf[150];
            int d = 0;
            while (tekSim != EOF && etoCifra(tekSim)) {
                if (d < 149) {
                    buf[d++] = (char)tekSim;
                }
                shagnut();
            }
            if (tekSim != EOF && etoBukva(tekSim)) {
                while (tekSim != EOF &&
                    (etoBukva(tekSim) || etoCifra(tekSim))) {
                    if (d < 149) {
                        buf[d++] = (char)tekSim;
                    }
                    shagnut();
                }
                buf[d] = 0;
                char bo[512];
                sprintf_s(bo, 512,
                    "Некорректная лексема '%s' (число не может содержать буквы)",
                    buf);
                dobavitOsh(bo, nStr, nPoz);
                continue;
            }
            buf[d] = 0;
            if (d > 1 && buf[0] == '0') {
                char bo[512];
                sprintf_s(bo, 512,
                    "Некорректная лексема '%s' (число не может начинаться с нуля)",
                    buf);
                dobavitOsh(bo, nStr, nPoz);
                continue;
            }
            vstavkaVHash(buf, KONST, nStr, nPoz);
            Tok t = sozdatTok(KONST, buf, nStr, nPoz);
            dobavitTok(t);
            return t;
        }

        if (etoBukva(sim)) {
            char buf[150];
            int d = 0;
            while (tekSim != EOF && etoBukva(tekSim)) {
                if (d < 149) {
                    buf[d++] = (char)tekSim;
                }
                shagnut();
            }
            if (tekSim != EOF && etoCifra(tekSim)) {
                while (tekSim != EOF &&
                    (etoBukva(tekSim) || etoCifra(tekSim))) {
                    if (d < 149) {
                        buf[d++] = (char)tekSim;
                    }
                    shagnut();
                }
                buf[d] = 0;
                char bo[512];
                sprintf_s(bo, 512,
                    "Некорректная лексема '%s' (идентификатор не может содержать цифры)",
                    buf);
                dobavitOsh(bo, nStr, nPoz);
                continue;
            }
            buf[d] = 0;
            if (strcmp(buf, "int") == 0 ||
                strcmp(buf, "return") == 0 ||
                strcmp(buf, "for") == 0) {
                vstavkaVHash(buf, KLUCH_SLOVO, nStr, nPoz);
                Tok t = sozdatTok(KLUCH_SLOVO, buf, nStr, nPoz);
                dobavitTok(t);
                return t;
            }
            else {
                vstavkaVHash(buf, IDENTIF, nStr, nPoz);
                Tok t = sozdatTok(IDENTIF, buf, nStr, nPoz);
                dobavitTok(t);
                return t;
            }
        }

        char bo[150];
        sprintf_s(bo, 150, "Недопустимый символ '%c'", (char)sim);
        dobavitOsh(bo, nStr, nPoz);
        shagnut();
    }
}