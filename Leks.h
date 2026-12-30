#ifndef LEKS_H
#define LEKS_H

#include "Token.h"
#include "HashTable.h"
#include <cstdio>

class Leks {
private:
    FILE* fail;
    int tekSim;
    int tekStroka;
    int tekPoz;
    Hashtab* hashtab;
    OshLeks* spisokOsh;
    OshLeks* posledOsh;
    UzlSpTok* perviyTok;
    UzlSpTok* posledTok;

    void propustProbeli();
    void shagnut();
    bool etoCifra(int s);
    bool etoBukva(int s);
    bool etoOperaStart(int s);
    void kopir(char* kuda, const char* otkuda, size_t maxD);
    Tok sozdatTok(TipTok tip, const char* zn, int str, int poz);
    void dobavitTok(const Tok& t);
    void dobavitOsh(const char* soob, int str, int poz);
    void vstavkaVHash(const char* leks, TipTok tip, int str, int poz);

public:
    Leks(const char* imyaFaila);
    ~Leks();
    Tok vzyatSledTok();
    Hashtab* vzyatHash() { return hashtab; }
    UzlSpTok* vzyatSpTok() { return perviyTok; }
    void pechatOsh(FILE* vihod);
    void pechatPosled(FILE* vihod);
};

#endif