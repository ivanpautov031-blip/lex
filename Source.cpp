#include "Leks.h"
#include "Parser.h"
#include "Semant.h"
#include <cstdio>

int main() {
    const char* imyaVhoda = "input.txt";
    const char* imyaVykhoda = "output.txt";

    FILE* vihodFail = nullptr;
    errno_t osh = fopen_s(&vihodFail, imyaVykhoda, "w");
    if (osh != 0 || vihodFail == nullptr) {
        printf("Ошибка открытия выходного файла '%s'\n", imyaVykhoda);
        return 1;
    }

    Leks leks(imyaVhoda);
    Tok t;
    do {
        t = leks.vzyatSledTok();
    } while (t.tip != KON_FAYLA);

    if (leks.vzyatSpTok() == nullptr) {
        fclose(vihodFail);
        return 1;
    }

    Parser parser(leks.vzyatSpTok());
    parser.analizirovat();

    Semant semant(parser.vzyatKoren(), leks.vzyatHash());
    semant.analizirovat();

    fprintf(vihodFail, " Лексические ошибки \n");
    leks.pechatOsh(vihodFail);

    leks.vzyatHash()->pechatVFail(vihodFail);
    leks.pechatPosled(vihodFail);

    fprintf(vihodFail, "\n Синтаксические ошибки \n");
    parser.pechatOsh(vihodFail);

    fprintf(vihodFail, "\n Дерево разбора \n");
    parser.pechatDereva(vihodFail);

    fprintf(vihodFail, "\n Семантические ошибки \n");
    semant.pechatOsh(vihodFail);

    semant.pechatPostfix(vihodFail);

    fclose(vihodFail);
    printf("Готово: %s\n", imyaVykhoda);
    return 0;
}