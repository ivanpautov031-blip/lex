#include "Semant.h"
#include <cstring>
#include <cstdio>
#include <cstdlib>

Semant::Semant(UzlDer* koren, Hashtab* tab)
    : derevo(koren), hashtab(tab),
    spisokOsh(nullptr), posledOsh(nullptr),
    schetOsh(0), postfixLen(0), postfixCap(512) {
    postfix = new char[postfixCap];
    postfix[0] = 0;
}

Semant::~Semant() {
    OshLeks* o = spisokOsh;
    while (o) {
        OshLeks* v = o;
        o = o->sled;
        delete v;
    }
    delete[] postfix;
}

int Semant::vzyatInt(const char* s) {
    if (!s || !*s) {
        return 0;
    }
    return atoi(s);
}

void Semant::dobavitVPostfix(const char* s) {
    int dl = (int)strlen(s);
    int nuzhno = postfixLen + dl + 2;
    if (nuzhno >= postfixCap) {
        int nc = postfixCap * 2;
        while (nc <= nuzhno) {
            nc *= 2;
        }
        char* np = new char[nc];
        for (int i = 0; i < postfixLen; ++i) {
            np[i] = postfix[i];
        }
        np[postfixLen] = 0;
        delete[] postfix;
        postfix = np;
        postfixCap = nc;
    }
    if (postfixLen > 0 && postfix[postfixLen - 1] != '\n') {
        postfix[postfixLen++] = ' ';
    }
    for (int i = 0; i < dl; ++i) {
        postfix[postfixLen++] = s[i];
    }
    postfix[postfixLen] = 0;
}

void Semant::novayaStrokaPostfix() {
    if (postfixLen > 0 && postfix[postfixLen - 1] != '\n') {
        if (postfixLen + 2 >= postfixCap) {
            int nc = postfixCap * 2;
            char* np = new char[nc];
            for (int i = 0; i < postfixLen; ++i) {
                np[i] = postfix[i];
            }
            np[postfixLen] = 0;
            delete[] postfix;
            postfix = np;
            postfixCap = nc;
        }
        postfix[postfixLen++] = '\n';
        postfix[postfixLen] = 0;
    }
}

void Semant::genPostfixExpr(UzlDer* u) {
    if (!u) {
        return;
    }
    if (strcmp(u->nazvanie, "SimpleExpr") == 0) {
        UzlDer* c = u->perviyRebenok;
        while (c) {
            if (strcmp(c->nazvanie, "Id") == 0 ||
                strcmp(c->nazvanie, "Const") == 0) {
                dobavitVPostfix(c->znachenie);
            }
            else if (strcmp(c->nazvanie, "Expr") == 0) {
                genPostfixExpr(c);
            }
            c = c->sledBrat;
        }
        return;
    }
    if (strcmp(u->nazvanie, "Expr") == 0) {
        UzlDer* first = u->perviyRebenok;
        if (!first) {
            return;
        }
        genPostfixExpr(first);
        UzlDer* op = first->sledBrat;
        if (op && (strcmp(op->znachenie, "+") == 0 ||
            strcmp(op->znachenie, "-") == 0)) {
            UzlDer* right = op->sledBrat;
            if (right) {
                genPostfixExpr(right);
            }
            dobavitVPostfix(op->znachenie);
        }
    }
}

void Semant::genPostfixCond(UzlDer* u) {
    if (!u) {
        return;
    }
    UzlDer* e1 = u->perviyRebenok;
    if (!e1) {
        return;
    }
    UzlDer* rel = e1->sledBrat;
    if (!rel) {
        return;
    }
    UzlDer* e2 = rel->sledBrat;
    if (!e2) {
        return;
    }
    genPostfixExpr(e1);
    genPostfixExpr(e2);
    UzlDer* op = rel->perviyRebenok;
    if (op) {
        dobavitVPostfix(op->znachenie);
    }
}

void Semant::genPostfixOps(UzlDer* u) {
    if (!u) {
        return;
    }
    UzlDer* c = u->perviyRebenok;
    while (c) {
        if (strcmp(c->nazvanie, "Op") == 0) {
            obrabotatOp(c);
        }
        else if (strcmp(c->nazvanie, "Operators") == 0) {
            genPostfixOps(c);
        }
        c = c->sledBrat;
    }
}

bool Semant::vychislitExpr(UzlDer* u, int& rezultat) {
    if (!u) {
        return false;
    }
    if (strcmp(u->nazvanie, "Expr") == 0) {
        UzlDer* first = u->perviyRebenok;
        if (!first) {
            return false;
        }
        int a = 0;
        int b = 0;
        if (!vychislitExpr(first, a)) {
            return false;
        }
        UzlDer* op = first->sledBrat;
        if (op && (strcmp(op->znachenie, "+") == 0 ||
            strcmp(op->znachenie, "-") == 0)) {
            UzlDer* right = op->sledBrat;
            if (!right || !vychislitExpr(right, b)) {
                return false;
            }
            if (op->znachenie[0] == '+') {
                rezultat = a + b;
            }
            else {
                rezultat = a - b;
            }
            return true;
        }
        rezultat = a;
        return true;
    }
    if (strcmp(u->nazvanie, "SimpleExpr") == 0) {
        UzlDer* c = u->perviyRebenok;
        while (c) {
            if (strcmp(c->nazvanie, "Const") == 0) {
                rezultat = vzyatInt(c->znachenie);
                return true;
            }
            if (strcmp(c->nazvanie, "Id") == 0) {
                UzlHash* h = hashtab->naytiUzel(c->znachenie);
                if (h) {
                    rezultat = h->znachenie;
                }
                else {
                    rezultat = 0;
                }
                return true;
            }
            if (strcmp(c->nazvanie, "Expr") == 0) {
                return vychislitExpr(c, rezultat);
            }
            c = c->sledBrat;
        }
    }
    return false;
}

bool Semant::vychislitCondition(UzlDer* u, int& rezultat) {
    if (!u) {
        return false;
    }
    UzlDer* e1 = u->perviyRebenok;
    if (!e1) {
        return false;
    }
    UzlDer* rel = e1->sledBrat;
    if (!rel) {
        return false;
    }
    UzlDer* e2 = rel->sledBrat;
    if (!e2) {
        return false;
    }
    int a = 0;
    int b = 0;
    vychislitExpr(e1, a);
    vychislitExpr(e2, b);
    UzlDer* op = rel->perviyRebenok;
    if (!op) {
        return false;
    }
    if (strcmp(op->znachenie, "<") == 0) { rezultat = (a < b);  return true; }
    if (strcmp(op->znachenie, ">") == 0) { rezultat = (a > b);  return true; }
    if (strcmp(op->znachenie, "<=") == 0) { rezultat = (a <= b); return true; }
    if (strcmp(op->znachenie, ">=") == 0) { rezultat = (a >= b); return true; }
    if (strcmp(op->znachenie, "==") == 0) { rezultat = (a == b); return true; }
    if (strcmp(op->znachenie, "!=") == 0) { rezultat = (a != b); return true; }
    return false;
}

void Semant::sobratObYavleniya(UzlDer* u) {
    if (!u) {
        return;
    }
    if (strcmp(u->nazvanie, "Descr") == 0) {
        obrabotatDescr(u);
    }
    UzlDer* r = u->perviyRebenok;
    while (r) {
        sobratObYavleniya(r);
        r = r->sledBrat;
    }
}

void Semant::proveritIspolzovanie(UzlDer* u) {
    if (!u) {
        return;
    }
    if (strcmp(u->nazvanie, "Op") == 0) {
        obrabotatOp(u);
        return;
    }
    if (strcmp(u->nazvanie, "End") == 0) {
        obrabotatEnd(u);
        return;
    }
    UzlDer* r = u->perviyRebenok;
    while (r) {
        proveritIspolzovanie(r);
        r = r->sledBrat;
    }
}

void Semant::obrabotatDescr(UzlDer* u) {
    UzlDer* r = u->perviyRebenok;
    while (r) {
        if (strcmp(r->nazvanie, "VarList") == 0) {
            UzlDer* v = r->perviyRebenok;
            while (v) {
                if (strcmp(v->nazvanie, "Id") == 0) {
                    dobavitSim(v->znachenie, 1, v->stroka, v->poz);
                }
                v = v->sledBrat;
            }
        }
        r = r->sledBrat;
    }
}

void Semant::obrabotatOp(UzlDer* u) {
    UzlDer* reb = u->perviyRebenok;
    if (!reb) {
        return;
    }
    if (strcmp(reb->nazvanie, "Id") == 0) {
        UzlDer* next = reb->sledBrat;
        if (next && strcmp(next->znachenie, "=") == 0) {
            if (!hashtab->obyavlena(reb->znachenie)) {
                char buf[512];
                sprintf_s(buf, 512, "Необъявленная переменная '%s'",
                    reb->znachenie);
                dobavitOsh(buf, reb->stroka, reb->poz);
            }
            UzlDer* expr = next->sledBrat;
            if (expr && strcmp(expr->nazvanie, "Expr") == 0) {
                int val = 0;
                if (vychislitExpr(expr, val)) {
                    UzlHash* h = hashtab->naytiUzel(reb->znachenie);
                    if (h) {
                        h->znachenie = val;
                    }
                }
                genPostfixExpr(expr);
                dobavitVPostfix(reb->znachenie);
                dobavitVPostfix("=");
                novayaStrokaPostfix();
            }
        }
    }
    else if (strcmp(reb->znachenie, "for") == 0) {
        obrabotatFor(u);
    }
}

void Semant::obrabotatFor(UzlDer* u) {
    UzlDer* c = u->perviyRebenok;
    while (c && strcmp(c->nazvanie, "for") != 0) {
        c = c->sledBrat;
    }
    if (!c) {
        return;
    }
    c = c->sledBrat;

    char imyaFor[150];
    imyaFor[0] = 0;
    UzlDer* init = nullptr;
    UzlDer* cond = nullptr;
    UzlDer* step = nullptr;
    UzlDer* body = nullptr;
    bool nashliId = false;

    while (c) {
        if (!nashliId && strcmp(c->nazvanie, "Id") == 0) {
            kopir(imyaFor, c->znachenie, 150);
            nashliId = true;
            if (!hashtab->obyavlena(c->znachenie)) {
                char buf[512];
                sprintf_s(buf, 512, "Необъявленная переменная в for '%s'",
                    c->znachenie);
                dobavitOsh(buf, c->stroka, c->poz);
            }
        }
        else if (strcmp(c->nazvanie, "Expr") == 0) {
            if (!init) {
                init = c;
            }
            else {
                step = c;
            }
        }
        else if (strcmp(c->nazvanie, "Condition") == 0) {
            cond = c;
        }
        else if (strcmp(c->nazvanie, "Operators") == 0) {
            body = c;
        }
        c = c->sledBrat;
    }

    if (!cond || !body) {
        return;
    }

    if (init) {
        int nachalo = 0;
        vychislitExpr(init, nachalo);
        genPostfixExpr(init);
        dobavitVPostfix(imyaFor);
        dobavitVPostfix("=");
        novayaStrokaPostfix();
        UzlHash* hz = hashtab->naytiUzel(imyaFor);
        if (hz) {
            hz->znachenie = nachalo;
        }
    }

    int istek = 0;
    while (istek < 1000) {
        int uslRez = 0;
        if (!vychislitCondition(cond, uslRez)) {
            break;
        }
        if (!uslRez) {
            break;
        }
        genPostfixOps(body);
        if (step) {
            int newZ = 0;
            if (vychislitExpr(step, newZ)) {
                UzlHash* hz = hashtab->naytiUzel(imyaFor);
                if (hz) {
                    hz->znachenie = newZ;
                }
            }
            genPostfixExpr(step);
            novayaStrokaPostfix();
        }
        genPostfixCond(cond);
        novayaStrokaPostfix();
        istek++;
    }
}

void Semant::obrabotatEnd(UzlDer* u) {
    UzlDer* r = u->perviyRebenok;
    while (r) {
        if (strcmp(r->nazvanie, "Id") == 0) {
            if (!hashtab->obyavlena(r->znachenie)) {
                char buf[512];
                sprintf_s(buf, 512, "Возврат необъявленной переменной '%s'",
                    r->znachenie);
                dobavitOsh(buf, r->stroka, r->poz);
            }
            dobavitVPostfix(r->znachenie);
            dobavitVPostfix("return");
            novayaStrokaPostfix();
            break;
        }
        r = r->sledBrat;
    }
}

void Semant::kopir(char* kuda, const char* otkuda, size_t maxD) {
    if (maxD == 0) {
        return;
    }
    strncpy_s(kuda, maxD, otkuda, maxD - 1);
}

void Semant::dobavitOsh(const char* soob, int str, int poz) {
    OshLeks* t = spisokOsh;
    while (t) {
        if (t->stroka == str && t->poz == poz &&
            strcmp(t->soobshenie, soob) == 0) {
            return;
        }
        t = t->sled;
    }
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
    schetOsh++;
}

void Semant::dobavitSim(const char* imya, int tip, int str, int poz) {
    if (!hashtab) {
        return;
    }
    UzlHash* u = hashtab->naytiUzel(imya);
    if (!u) {
        hashtab->vstavka(imya, IDENTIF);
        u = hashtab->naytiUzel(imya);
        if (!u) {
            return;
        }
        u->obyavlen = true;
        return;
    }
    if (u->obyavlen) {
        char buf[512];
        sprintf_s(buf, 512, "Повторное объявление '%s'", imya);
        dobavitOsh(buf, str, poz);
        return;
    }
    u->obyavlen = true;
}

void Semant::analizirovat() {
    if (!derevo || !hashtab) {
        return;
    }
    sobratObYavleniya(derevo);
    proveritIspolzovanie(derevo);
}

void Semant::pechatOsh(FILE* v) {
    OshLeks* t = spisokOsh;
    while (t) {
        fprintf(v, "Семантическая ошибка (строка %d, позиция %d): %s\n",
            t->stroka, t->poz, t->soobshenie);
        t = t->sled;
    }
    if (!spisokOsh) {
        fprintf(v, "Семантических ошибок не обнаружено\n");
    }
}

void Semant::pechatPostfix(FILE* v) {
    fprintf(v, "\nПостфиксная запись \n");
    fprintf(v, "%s\n", postfix);
}