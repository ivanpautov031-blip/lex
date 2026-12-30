#ifndef PARSER_H
#define PARSER_H

#include "Token.h"
#include <cstdio>

struct UzlDer {
    char nazvanie[150];
    char znachenie[150];
    int stroka;
    int poz;
    UzlDer* perviyRebenok;
    UzlDer* sledBrat;
};

class Parser {
private:
    UzlSpTok* tekushiyTok;
    UzlDer* korenDereva;
    OshLeks* spisokOsh;
    OshLeks* posledOsh;
    int schetOsh;

    UzlDer* sozdatUzel(const char* nazv, const char* zn, int str, int poz);
    void dobavitReb(UzlDer* rod, UzlDer* reb);
    Tok tekushiy();
    bool proveryet(TipTok tip, const char* zn = nullptr);
    Tok vzyat();
    void oshibka(const char* soob, const char* ozh);
    void propustDoSinh();
    void pechatDer(UzlDer* u, FILE* f, int ur);
    void osvobDer(UzlDer* u);

    UzlDer* parseFunc();
    UzlDer* parseHead();
    UzlDer* parseTail();
    UzlDer* parseFnName();
    UzlDer* parseDecls();
    UzlDer* parseStmts();
    UzlDer* parseDecl();
    UzlDer* parseIds();
    UzlDer* parseTyp();
    UzlDer* parseStmt();
    UzlDer* parseAtom();
    UzlDer* parseAdd();
    UzlDer* parseCond();
    UzlDer* parseRel();

public:
    Parser(UzlSpTok* spisok);
    ~Parser();
    void analizirovat();
    void pechatDereva(FILE* f);
    void pechatOsh(FILE* v);
    UzlDer* vzyatKoren() { return korenDereva; }
};

#endif