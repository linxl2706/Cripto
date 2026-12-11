#include <stdlib.h>
#include <gmp.h>
#include "utils.h"

/* Selecciona una base uniforme entre 2 y N-2 */
int random_base(mpz_t a, const mpz_t N) {

    mpz_t range;
    unsigned long bits;
    unsigned long i;

    mpz_init(range);

    mpz_sub_ui(range, N, 3);

    bits = mpz_sizeinbase(range, 2);

    do {

        mpz_set_ui(a, 0);

        for (i = 0; i < bits; i++) {
            mpz_mul_2exp(a, a, 1);
            mpz_add_ui(a, a, rand() % 2);
        }

    } while (mpz_cmp(a, range) >= 0);

    mpz_add_ui(a, a, 2);

    mpz_clear(range);

    return 1;
}


/*
   Devuelve:
    1: Posible primo.
    0: Compuesto.
   -1: Error aleatorio.
*/
int miller_rabin(const mpz_t N, int rounds) {
    mpz_t m, p_1, a, x;
    unsigned long t;
    int i;
    int posible_primo;
    unsigned long j;

    if (mpz_cmp_ui(N, 2) < 0)
        return 0;

    if (mpz_cmp_ui(N, 2) == 0)
        return 1;

    if (mpz_even_p(N))
        return 0;

    mpz_inits(m, p_1, a, x, NULL);

    /* Descomposicion p-1 = 2^t · m */
    mpz_sub_ui(p_1, N, 1);
    mpz_set(m, p_1);

    t = 0;

    while (mpz_even_p(m)) {

        mpz_fdiv_q_2exp(m, m, 1);
        t++;
    }

    /* Realizar las rondas */
    for (i = 0; i < rounds; i++) {

        /*Elegimos un número aleatorio 𝑎.*/
        if (!random_base(a, N)) {
            mpz_clears(m, p_1, a, x, NULL);
            return -1;
        }

        /* Primer intento*/
        mpz_powm(x, a, m, N);

        /*1, no responde*/
        /*p-1, no responde*/
        if (mpz_cmp_ui(x, 1) == 0 || mpz_cmp(x, p_1) == 0)
            continue;

        posible_primo = 0;

        /* Probar hasta los t-1 (t veces)*/
        for (j = 1; j <= t - 1; j++) {
            /*Elevar x^2 y mod N*/
            mpz_mul(x, x, x);
            mpz_mod(x, x, N);

            /*p-1, no responde*/
            if (mpz_cmp(x, p_1) == 0) {
                posible_primo = 1;
                break;
            }

            /*1, compuesto*/
            if (mpz_cmp_ui(x, 1) == 0)
                break;
        }
        /*x, compuesto (Al salir del bucle significa en t-1)*/

        if (!posible_primo) {
            mpz_clears(m, p_1, a, x, NULL);
            return 0;
        }
    }

    mpz_clears(m, p_1, a, x, NULL);

    return 1;
}