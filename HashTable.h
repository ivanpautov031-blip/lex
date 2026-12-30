#ifndef HASHTAB_H
#define HASHTAB_H

#include <cstring>
#include <cstdio>
#include "Token.h"

const int RAZM_TAB = 211;
const int MAKS_LEKS = 20000;

struct UzlHash {
    char* leksema;
    TipTok tip;
    int indeks;
    bool obyavlen;
    int znachenie;
    UzlHash* sled;
};

class Hashtab {
private:
    UzlHash* tablica[RAZM_TAB];
    int sledIndex;

    unsigned int hesh(const char* str) {
        unsigned int h = 0;
        while (*str) {
            h = h * 37 + (unsigned char)*str++;
        }
        return h % RAZM_TAB;
    }

    char* dublikat(const char* s) {
        size_t d = strlen(s);
        char* kopiya = new char[d + 1];
        strcpy_s(kopiya, d + 1, s);
        return kopiya;
    }

public:
    Hashtab() : sledIndex(0) {
        for (int i = 0; i < RAZM_TAB; ++i) {
            tablica[i] = nullptr;
        }
    }

    ~Hashtab() {
        for (int i = 0; i < RAZM_TAB; ++i) {
            UzlHash* t = tablica[i];
            while (t) {
                UzlHash* v = t;
                t = t->sled;
                delete[] v->leksema;
                delete v;
            }
        }
    }

    void pechatVFail(FILE* vihod) {
        fprintf(vihod, "\n Хеш-таблица \n");
        fprintf(vihod, "Тип лексемы | Лексема | Индекс в хеш-таблице\n");
        for (int i = 0; i < RAZM_TAB; ++i) {
            UzlHash* t = tablica[i];
            while (t) {
                fprintf(vihod, "%s | %s | %d\n",
                    tipTokVStroku(t->tip),
                    t->leksema,
                    t->indeks);
                t = t->sled;
            }
        }
    }

    UzlHash* naytiUzel(const char* leksema) {
        unsigned int h = hesh(leksema);
        UzlHash* t = tablica[h];
        while (t) {
            if (strcmp(t->leksema, leksema) == 0) {
                return t;
            }
            t = t->sled;
        }
        return nullptr;
    }

    int nayti(const char* leksema) {
        UzlHash* u = naytiUzel(leksema);
        if (u) {
            return u->indeks;
        }
        return -1;
    }

    bool obyavlena(const char* leksema) {
        UzlHash* u = naytiUzel(leksema);
        if (!u) {
            return false;
        }
        return u->obyavlen;
    }

    int vstavka(const char* leksema, TipTok tip) {
        UzlHash* sush = naytiUzel(leksema);
        if (sush != nullptr) {
            return sush->indeks;
        }

        if (sledIndex >= MAKS_LEKS) {
            return -1;
        }

        unsigned int h = hesh(leksema);

        UzlHash* nov = new UzlHash;
        nov->leksema = dublikat(leksema);
        nov->tip = tip;
        nov->indeks = sledIndex++;
        nov->obyavlen = false;
        nov->znachenie = 0;
        nov->sled = tablica[h];

        tablica[h] = nov;
        return nov->indeks;
    }
};

#endif