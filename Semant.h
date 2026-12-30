#ifndef SEMANT_H
#define SEMANT_H

#include "Parser.h"
#include "HashTable.h"
#include <cstdio>

class Semant {
private:
    UzlDer* derevo;
    Hashtab* hashtab;
    OshLeks* spisokOsh;
    OshLeks* posledOsh;
    int schetOsh;

    char* postfix;
    int postfixLen;
    int postfixCap;

    int vzyatInt(const char* s);
    bool vychislitExpr(UzlDer* u, int& rezultat);
    bool vychislitCondition(UzlDer* u, int& rezultat);

    void dobavitVPostfix(const char* s);
    void novayaStrokaPostfix();
    void genPostfixExpr(UzlDer* u);
    void genPostfixCond(UzlDer* u);
    void genPostfixOps(UzlDer* u);

    void sobratObYavleniya(UzlDer* u);
    void proveritIspolzovanie(UzlDer* u);
    void obrabotatDescr(UzlDer* u);
    void obrabotatOp(UzlDer* u);
    void obrabotatEnd(UzlDer* u);
    void obrabotatFor(UzlDer* u);

    void kopir(char* kuda, const char* otkuda, size_t maxD);
    void dobavitOsh(const char* soob, int str, int poz);
    void dobavitSim(const char* imya, int tip, int str, int poz);

public:
    Semant(UzlDer* koren, Hashtab* tab);
    ~Semant();
    void analizirovat();
    void pechatOsh(FILE* v);
    void pechatPostfix(FILE* v);
};

#endif