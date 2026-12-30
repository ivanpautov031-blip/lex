#include "Parser.h"
#include <cstring>
#include <cstdio>

Parser::Parser(UzlSpTok* spisok)
    : tekushiyTok(spisok), korenDereva(nullptr),
    spisokOsh(nullptr), posledOsh(nullptr), schetOsh(0) {
}

Parser::~Parser() {
    osvobDer(korenDereva);
    OshLeks* t = spisokOsh;
    while (t) {
        OshLeks* v = t;
        t = t->sled;
        delete v;
    }
}

UzlDer* Parser::sozdatUzel(const char* nazv, const char* zn,
    int str, int poz) {
    UzlDer* u = new UzlDer;
    strncpy_s(u->nazvanie, nazv, 149);
    u->nazvanie[149] = 0;
    strncpy_s(u->znachenie, zn ? zn : "", 149);
    u->znachenie[149] = 0;
    u->stroka = str;
    u->poz = poz;
    u->perviyRebenok = nullptr;
    u->sledBrat = nullptr;
    return u;
}

void Parser::dobavitReb(UzlDer* rod, UzlDer* reb) {
    if (!rod || !reb) {
        return;
    }
    if (!rod->perviyRebenok) {
        rod->perviyRebenok = reb;
    }
    else {
        UzlDer* t = rod->perviyRebenok;
        while (t->sledBrat) {
            t = t->sledBrat;
        }
        t->sledBrat = reb;
    }
}

Tok Parser::tekushiy() {
    if (tekushiyTok) {
        return tekushiyTok->tok;
    }
    Tok t;
    t.tip = KON_FAYLA;
    t.znachenie[0] = 0;
    t.stroka = 0;
    t.poz = 0;
    return t;
}

bool Parser::proveryet(TipTok tip, const char* zn) {
    Tok t = tekushiy();
    if (t.tip != tip) {
        return false;
    }
    if (zn && strcmp(t.znachenie, zn) != 0) {
        return false;
    }
    return true;
}

Tok Parser::vzyat() {
    Tok t = tekushiy();
    if (tekushiyTok) {
        tekushiyTok = tekushiyTok->sled;
    }
    return t;
}

void Parser::oshibka(const char* soob, const char* ozh) {
    Tok t = tekushiy();
    OshLeks* nov = new OshLeks;
    char buf[512];
    sprintf_s(buf, 512, "%s (ожидалось %s, получено '%s')",
        soob, ozh, t.znachenie);
    strncpy_s(nov->soobshenie, buf, 511);
    nov->soobshenie[511] = 0;
    nov->stroka = t.stroka;
    nov->poz = t.poz;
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

void Parser::propustDoSinh() {
    while (tekushiyTok && tekushiyTok->tok.tip != KON_FAYLA) {
        Tok t = tekushiyTok->tok;
        if (t.tip == RAZD &&
            (strcmp(t.znachenie, ";") == 0 ||
                strcmp(t.znachenie, "}") == 0)) {
            vzyat();
            break;
        }
        if (t.tip == KLUCH_SLOVO &&
            (strcmp(t.znachenie, "return") == 0 ||
                strcmp(t.znachenie, "for") == 0)) {
            break;
        }
        vzyat();
    }
}

UzlDer* Parser::parseTail() {
    UzlDer* u = sozdatUzel("End", "", tekushiy().stroka, tekushiy().poz);
    if (proveryet(KLUCH_SLOVO, "return")) {
        Tok tk = vzyat();
        dobavitReb(u, sozdatUzel("return", "return", tk.stroka, tk.poz));
    }
    else {
        oshibka("Ожидалось ключевое слово", "return");
        return u;
    }
    if (proveryet(IDENTIF)) {
        Tok tk = vzyat();
        dobavitReb(u, sozdatUzel("Id", tk.znachenie, tk.stroka, tk.poz));
    }
    else {
        oshibka("Ожидался идентификатор после return", "Id");
    }
    if (proveryet(RAZD, ";")) {
        Tok tk = vzyat();
        dobavitReb(u, sozdatUzel(";", ";", tk.stroka, tk.poz));
    }
    else {
        oshibka("Ожидалась точка с запятой", ";");
    }
    if (proveryet(RAZD, "}")) {
        Tok tk = vzyat();
        dobavitReb(u, sozdatUzel("}", "}", tk.stroka, tk.poz));
    }
    else {
        oshibka("Ожидалась закрывающая фигурная скобка", "}");
    }
    return u;
}

UzlDer* Parser::parseRel() {
    UzlDer* u = sozdatUzel("RelationOperators", "",
        tekushiy().stroka, tekushiy().poz);
    Tok t = tekushiy();
    if (t.tip == OPER) {
        if (strcmp(t.znachenie, "==") == 0 ||
            strcmp(t.znachenie, "!=") == 0 ||
            strcmp(t.znachenie, "<") == 0 ||
            strcmp(t.znachenie, ">") == 0 ||
            strcmp(t.znachenie, "<=") == 0 ||
            strcmp(t.znachenie, ">=") == 0) {
            Tok op = vzyat();
            dobavitReb(u, sozdatUzel(op.znachenie, op.znachenie,
                op.stroka, op.poz));
        }
        else {
            oshibka("Ожидался оператор отношения", "==, !=, <, >, <=, >=");
        }
    }
    else {
        oshibka("Неожиданный токен вместо оператора отношения",
            "==, !=, <, >, <=, >=");
    }
    return u;
}

UzlDer* Parser::parseCond() {
    UzlDer* u = sozdatUzel("Condition", "",
        tekushiy().stroka, tekushiy().poz);
    UzlDer* e1 = parseAdd();
    if (e1) {
        dobavitReb(u, e1);
    }
    UzlDer* rel = parseRel();
    if (rel) {
        dobavitReb(u, rel);
    }
    UzlDer* e2 = parseAdd();
    if (e2) {
        dobavitReb(u, e2);
    }
    return u;
}

UzlDer* Parser::parseAtom() {
    UzlDer* u = sozdatUzel("SimpleExpr", "",
        tekushiy().stroka, tekushiy().poz);
    Tok t = tekushiy();
    if (t.tip == IDENTIF) {
        Tok id = vzyat();
        dobavitReb(u, sozdatUzel("Id", id.znachenie, id.stroka, id.poz));
    }
    else if (t.tip == KONST) {
        Tok k = vzyat();
        dobavitReb(u, sozdatUzel("Const", k.znachenie, k.stroka, k.poz));
    }
    else if (t.tip == RAZD && strcmp(t.znachenie, "(") == 0) {
        Tok sk = vzyat();
        dobavitReb(u, sozdatUzel("(", "(", sk.stroka, sk.poz));
        UzlDer* e = parseAdd();
        if (e) {
            dobavitReb(u, e);
        }
        if (proveryet(RAZD, ")")) {
            Tok sk2 = vzyat();
            dobavitReb(u, sozdatUzel(")", ")", sk2.stroka, sk2.poz));
        }
        else {
            oshibka("Ожидалась ')'", ")");
        }
    }
    else {
        oshibka("Неожиданный токен в простом выражении",
            "Id, Const или '('");
        if (t.tip != KON_FAYLA) {
            vzyat();
        }
    }
    return u;
}

UzlDer* Parser::parseAdd() {
    UzlDer* u = sozdatUzel("Expr", "", tekushiy().stroka, tekushiy().poz);
    UzlDer* s = parseAtom();
    if (s) {
        dobavitReb(u, s);
    }
    Tok t = tekushiy();
    if (t.tip == OPER &&
        (strcmp(t.znachenie, "+") == 0 ||
            strcmp(t.znachenie, "-") == 0)) {
        Tok op = vzyat();
        dobavitReb(u, sozdatUzel(op.znachenie, op.znachenie,
            op.stroka, op.poz));
        UzlDer* e = parseAdd();
        if (e) {
            dobavitReb(u, e);
        }
    }
    return u;
}

UzlDer* Parser::parseStmt() {
    UzlDer* u = sozdatUzel("Op", "", tekushiy().stroka, tekushiy().poz);
    Tok t = tekushiy();

    if (t.tip == IDENTIF) {
        Tok id = vzyat();
        dobavitReb(u, sozdatUzel("Id", id.znachenie, id.stroka, id.poz));
        if (proveryet(OPER, "=")) {
            Tok op = vzyat();
            dobavitReb(u, sozdatUzel("=", "=", op.stroka, op.poz));
        }
        else {
            oshibka("Ожидался оператор '='", "=");
            propustDoSinh();
            return u;
        }
        UzlDer* e = parseAdd();
        if (e) {
            dobavitReb(u, e);
        }
        if (proveryet(RAZD, ";")) {
            Tok t2 = vzyat();
            dobavitReb(u, sozdatUzel(";", ";", t2.stroka, t2.poz));
        }
        else {
            oshibka("Ожидалась точка с запятой", ";");
            propustDoSinh();
        }
    }
    else if (t.tip == KLUCH_SLOVO && strcmp(t.znachenie, "for") == 0) {
        Tok ft = vzyat();
        dobavitReb(u, sozdatUzel("for", "for", ft.stroka, ft.poz));

        if (proveryet(RAZD, "(")) {
            Tok sk = vzyat();
            dobavitReb(u, sozdatUzel("(", "(", sk.stroka, sk.poz));
        }
        else {
            oshibka("Ожидалась '(' после for", "(");
            propustDoSinh();
            return u;
        }

        if (proveryet(IDENTIF)) {
            Tok id = vzyat();
            dobavitReb(u, sozdatUzel("Id", id.znachenie, id.stroka, id.poz));
        }
        else {
            oshibka("Ожидался идентификатор в for", "Id");
        }

        if (proveryet(OPER, "=")) {
            Tok op = vzyat();
            dobavitReb(u, sozdatUzel("=", "=", op.stroka, op.poz));
        }
        else {
            oshibka("Ожидался '=' в for", "=");
        }

        UzlDer* e1 = parseAdd();
        if (e1) {
            dobavitReb(u, e1);
        }

        if (proveryet(RAZD, ";")) {
            Tok t2 = vzyat();
            dobavitReb(u, sozdatUzel(";", ";", t2.stroka, t2.poz));
        }
        else {
            oshibka("Ожидалась ';' после инициализации", ";");
        }

        UzlDer* cond = parseCond();
        if (cond) {
            dobavitReb(u, cond);
        }

        if (proveryet(RAZD, ";")) {
            Tok t3 = vzyat();
            dobavitReb(u, sozdatUzel(";", ";", t3.stroka, t3.poz));
        }
        else {
            oshibka("Ожидалась ';' после условия", ";");
        }

        UzlDer* e2 = parseAdd();
        if (e2) {
            dobavitReb(u, e2);
        }

        if (proveryet(RAZD, ")")) {
            Tok sk2 = vzyat();
            dobavitReb(u, sozdatUzel(")", ")", sk2.stroka, sk2.poz));
        }
        else {
            oshibka("Ожидалась ')'", ")");
        }

        if (proveryet(RAZD, "{")) {
            Tok sk3 = vzyat();
            dobavitReb(u, sozdatUzel("{", "{", sk3.stroka, sk3.poz));
        }
        else {
            oshibka("Ожидалась '{'", "{");
        }

        UzlDer* ops = parseStmts();
        if (ops) {
            dobavitReb(u, ops);
        }

        if (proveryet(RAZD, "}")) {
            Tok sk4 = vzyat();
            dobavitReb(u, sozdatUzel("}", "}", sk4.stroka, sk4.poz));
        }
        else {
            oshibka("Ожидалась '}'", "}");
        }
    }
    else {
        oshibka("Неожиданный токен в операторе", "Id или for");
        propustDoSinh();
    }
    return u;
}

UzlDer* Parser::parseTyp() {
    UzlDer* u = sozdatUzel("Type", "", tekushiy().stroka, tekushiy().poz);
    if (proveryet(KLUCH_SLOVO, "int")) {
        Tok tk = vzyat();
        dobavitReb(u, sozdatUzel("int", "int", tk.stroka, tk.poz));
    }
    else {
        Tok t = tekushiy();
        if (t.tip != KLUCH_SLOVO) {
            oshibka("Неожиданный токен вместо типа", "int");
        }
        else {
            oshibka("Ожидался тип", "int");
        }
    }
    return u;
}

UzlDer* Parser::parseIds() {
    UzlDer* u = sozdatUzel("VarList", "", tekushiy().stroka, tekushiy().poz);
    if (proveryet(IDENTIF)) {
        Tok tk = vzyat();
        dobavitReb(u, sozdatUzel("Id", tk.znachenie, tk.stroka, tk.poz));
        while (proveryet(RAZD, ",")) {
            Tok zap = vzyat();
            dobavitReb(u, sozdatUzel(",", ",", zap.stroka, zap.poz));
            if (proveryet(IDENTIF)) {
                Tok t2 = vzyat();
                dobavitReb(u, sozdatUzel("Id", t2.znachenie,
                    t2.stroka, t2.poz));
            }
            else {
                oshibka("Ожидался идентификатор после запятой", "Id");
                break;
            }
        }
    }
    else {
        oshibka("Ожидался идентификатор в списке переменных", "Id");
    }
    return u;
}

UzlDer* Parser::parseDecl() {
    UzlDer* u = sozdatUzel("Descr", "", tekushiy().stroka, tekushiy().poz);
    UzlDer* t = parseTyp();
    if (t) {
        dobavitReb(u, t);
    }
    UzlDer* vl = parseIds();
    if (vl) {
        dobavitReb(u, vl);
    }
    if (proveryet(RAZD, ";")) {
        Tok tk = vzyat();
        dobavitReb(u, sozdatUzel(";", ";", tk.stroka, tk.poz));
    }
    else {
        oshibka("Ожидалась точка с запятой", ";");
        propustDoSinh();
    }
    return u;
}

UzlDer* Parser::parseDecls() {
    UzlDer* u = sozdatUzel("Descriptions", "",
        tekushiy().stroka, tekushiy().poz);
    while (proveryet(KLUCH_SLOVO, "int")) {
        UzlDer* d = parseDecl();
        if (d) {
            dobavitReb(u, d);
        }
    }
    return u;
}

UzlDer* Parser::parseStmts() {
    UzlDer* u = sozdatUzel("Operators", "",
        tekushiy().stroka, tekushiy().poz);
    while (tekushiyTok && tekushiyTok->tok.tip != KON_FAYLA) {
        Tok t = tekushiy();
        if (t.tip == RAZD && strcmp(t.znachenie, "}") == 0) {
            break;
        }
        if (t.tip == IDENTIF ||
            (t.tip == KLUCH_SLOVO && strcmp(t.znachenie, "for") == 0)) {
            UzlSpTok* doOp = tekushiyTok;
            UzlDer* op = parseStmt();
            if (op) {
                dobavitReb(u, op);
            }
            if (tekushiyTok == doOp) {
                vzyat();
            }
        }
        else if (t.tip == KLUCH_SLOVO &&
            strcmp(t.znachenie, "return") == 0) {
            break;
        }
        else {
            UzlSpTok* doOp = tekushiyTok;
            oshibka("Неожиданный токен в блоке операторов", "Id или for");
            propustDoSinh();
            if (tekushiyTok == doOp) {
                vzyat();
            }
        }
    }
    return u;
}

UzlDer* Parser::parseFnName() {
    UzlDer* u = sozdatUzel("FunctionName", "",
        tekushiy().stroka, tekushiy().poz);
    if (proveryet(IDENTIF)) {
        Tok tk = vzyat();
        dobavitReb(u, sozdatUzel("Id", tk.znachenie, tk.stroka, tk.poz));
    }
    else {
        oshibka("Ожидалось имя функции", "Id");
    }
    return u;
}

UzlDer* Parser::parseHead() {
    UzlDer* u = sozdatUzel("Begin", "", tekushiy().stroka, tekushiy().poz);
    UzlDer* t = parseTyp();
    if (t) {
        dobavitReb(u, t);
    }
    UzlDer* fn = parseFnName();
    if (fn) {
        dobavitReb(u, fn);
    }
    if (proveryet(RAZD, "(")) {
        Tok tk = vzyat();
        dobavitReb(u, sozdatUzel("(", "(", tk.stroka, tk.poz));
    }
    else {
        oshibka("Ожидалась открывающая скобка", "(");
        propustDoSinh();
    }
    if (proveryet(RAZD, ")")) {
        Tok tk = vzyat();
        dobavitReb(u, sozdatUzel(")", ")", tk.stroka, tk.poz));
    }
    else {
        oshibka("Ожидалась закрывающая скобка", ")");
        propustDoSinh();
    }
    if (proveryet(RAZD, "{")) {
        Tok tk = vzyat();
        dobavitReb(u, sozdatUzel("{", "{", tk.stroka, tk.poz));
    }
    else {
        oshibka("Ожидалась фигурная скобка", "{");
        propustDoSinh();
    }
    return u;
}

UzlDer* Parser::parseFunc() {
    UzlDer* u = sozdatUzel("Function", "",
        tekushiy().stroka, tekushiy().poz);
    UzlDer* b = parseHead();
    if (b) {
        dobavitReb(u, b);
    }
    UzlDer* d = parseDecls();
    if (d) {
        dobavitReb(u, d);
    }
    UzlDer* o = parseStmts();
    if (o) {
        dobavitReb(u, o);
    }
    UzlDer* e = parseTail();
    if (e) {
        dobavitReb(u, e);
    }
    return u;
}

void Parser::pechatDer(UzlDer* u, FILE* f, int ur) {
    if (!u) {
        return;
    }
    for (int i = 0; i < ur; i++) {
        fprintf(f, "  ");
    }
    if (strlen(u->znachenie) > 0) {
        fprintf(f, "%s: %s\n", u->nazvanie, u->znachenie);
    }
    else {
        fprintf(f, "%s\n", u->nazvanie);
    }
    UzlDer* r = u->perviyRebenok;
    while (r) {
        pechatDer(r, f, ur + 1);
        r = r->sledBrat;
    }
}

void Parser::osvobDer(UzlDer* u) {
    if (!u) {
        return;
    }
    UzlDer* r = u->perviyRebenok;
    while (r) {
        UzlDer* sled = r->sledBrat;
        osvobDer(r);
        r = sled;
    }
    delete u;
}

void Parser::analizirovat() {
    korenDereva = parseFunc();
}

void Parser::pechatDereva(FILE* f) {
    pechatDer(korenDereva, f, 0);
}

void Parser::pechatOsh(FILE* v) {
    OshLeks* t = spisokOsh;
    while (t) {
        fprintf(v, "Синтаксическая ошибка (строка %d, позиция %d): %s\n",
            t->stroka, t->poz, t->soobshenie);
        t = t->sled;
    }
}