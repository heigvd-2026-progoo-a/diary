#include <stdio.h>
#include <setjmp.h>

static jmp_buf env;

#define TRY          switch (setjmp(env)) { case 0:
#define CATCH(e)     break; case (e):
#define CATCH_ALL    break; default:
#define THROW(e)     longjmp(env, (e))
#define END_TRY      }

#define ERR_DIV_ZERO 1
#define ERR_NEGATIVE 2

int division(int a, int b)
{
    if (b == 0)
        THROW(ERR_DIV_ZERO);

    if (b < 0)
        THROW(ERR_NEGATIVE);

    return a / b;
}

int main(void)
{
    TRY
    {
        printf("Debut du TRY\n");
        printf("%d\n", division(10, 0));
        printf("Jamais execute\n");
    }
    CATCH(ERR_DIV_ZERO)
    {
        printf("Erreur : division par zero\n");
    }
    CATCH(ERR_NEGATIVE)
    {
        printf("Erreur : nombre negatif\n");
    }
    CATCH_ALL
    {
        printf("Erreur inconnue\n");
    }
    END_TRY;

    printf("Fin du programme\n");

    return 0;
}