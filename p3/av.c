#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <gmp.h>

#include "utils.h"

/* Factorizacion de RSA mediante el conocimiento de d */
int factorizar_vegas(const mpz_t n, const mpz_t e, const mpz_t d, mpz_t p, mpz_t q) {

    mpz_t ed_1, m, w, x, y, gcd, aux, n_1;
    unsigned long t = 0;
    unsigned long j;
    int encontrado = 0;

    mpz_inits(ed_1, m, w, x, y, gcd, aux, n_1, NULL);

    /* 1. Expresar ed - 1 = 2^t * m, con t > 0 y m impar */
    mpz_mul(ed_1, e, d);
    mpz_sub_ui(ed_1, ed_1, 1);

    if (mpz_sgn(ed_1) <= 0 || !mpz_even_p(ed_1)) {
        mpz_clears(ed_1, m, w, x, y, gcd, aux, n_1, NULL);
        return 0;
    }

    mpz_set(m, ed_1);

    while (mpz_even_p(m)) {
        mpz_fdiv_q_2exp(m, m, 1);
        t++;
    }

    mpz_sub_ui(n_1, n, 1);

    /* Repetir hasta encontrar p y q */
    while (!encontrado) {

        /* 2. Elegir un numero aleatorio w, con 1 < w < n-1 */
        if (!random_base(w, n)) {
            mpz_clears(ed_1, m, w, x, y, gcd, aux, n_1, NULL);
            return 0;
        }

        /* 3. Si el mcd 𝑤, 𝑛 = ℎ > 1 ⇒ ó 𝑝 = ℎ, ó q = ℎ. */
        mpz_gcd(gcd, w, n);

        if (mpz_cmp_ui(gcd, 1) > 0 && mpz_cmp(gcd, n) < 0) {
            mpz_set(p, gcd);
            mpz_divexact(q, n, p);
            encontrado = 1;
            break;
        }

        /* Si el mcd 𝑤, 𝑛 = 1 entonces pasamos al punto 4 */
        /* 4. Expresamos ed−1 = 2^𝑡 · 𝑚, con t > 0 y 𝑚 impar (ES EL PUNTO 1)*/
        mpz_powm(x, w, m, n);

        /* 1, no responde*/
        /* n-1, no responde*/
        if (mpz_cmp_ui(x, 1) == 0 || mpz_cmp(x, n_1) == 0) {
            continue;
        }

        /* Elevar sucesivamente al cuadrado, sin calcular el ultimo residuo */
        for (j = 1; j < t; j++) {

            /* Calcular el siguiente residuo: y = x^2 mod n */
            mpz_mul(y, x, x);
            mpz_mod(y, y, n);

            /* 1, m𝑐𝑑 (n, 𝑥 + 1) = 𝑝 ó q */
            if (mpz_cmp_ui(y, 1) == 0) {

                /* Calcular mcd(n,x+1)*/
                mpz_add_ui(aux, x, 1);
                mpz_gcd(gcd, n, aux);

                /* Si no obtenemos un factor, probar mcd(n,x-1) */
                if (mpz_cmp_ui(gcd, 1) == 0 || mpz_cmp(gcd, n) == 0) {
                    mpz_sub_ui(aux, x, 1);
                    mpz_gcd(gcd, n, aux);
                }

                /* Comprobar que el MCD es un factor no trivial */
                if (mpz_cmp_ui(gcd, 1) > 0 && mpz_cmp(gcd, n) < 0) {
                    mpz_set(p, gcd);
                    mpz_divexact(q, n, p);
                    encontrado = 1;
                }

                break;
            }

            /* n-1, no responde*/
            if (mpz_cmp(y, n_1) == 0) {
                break;
            }

            /* Continuar con el siguiente residuo */
            mpz_set(x, y);
        }

        /* Comprobar el ultimo residuo es x*/
        if (mpz_cmp_ui(x, 1) != 0 && mpz_cmp(x, n_1) != 0) {

            mpz_add_ui(aux, x, 1);
            mpz_gcd(gcd, n, aux);

            if (mpz_cmp_ui(gcd, 1) == 0 || mpz_cmp(gcd, n) == 0) {
                mpz_sub_ui(aux, x, 1);
                mpz_gcd(gcd, n, aux);
            }

            if (mpz_cmp_ui(gcd, 1) > 0 && mpz_cmp(gcd, n) < 0) {
                mpz_set(p, gcd);
                mpz_divexact(q, n, p);
                encontrado = 1;
            }
        }
    }

    mpz_clears(ed_1, m, w, x, y, gcd, aux, n_1, NULL);

    return 1;
}


int main(int argc, char *argv[]) {

    mpz_t n, e, d, p, q, producto;
    int rounds = 40;
    clock_t inicio, fin;
    double tiempo;

    srand(time(NULL));

    if (argc != 4) {
        printf("Uso: %s n e d\n", argv[0]);
        return 1;
    }

    mpz_inits(n, e, d, p, q, producto, NULL);

    /* Leer los valores en decimal */
    if (mpz_set_str(n, argv[1], 10) != 0 ||
        mpz_set_str(e, argv[2], 10) != 0 ||
        mpz_set_str(d, argv[3], 10) != 0) {

        printf("Error: valores numericos invalidos.\n");
        mpz_clears(n, e, d, p, q, producto, NULL);
        return 1;
    }

    if (mpz_cmp_ui(n, 3) <= 0 || mpz_even_p(n)) {
        printf("Error: el modulo n debe ser impar y mayor que 3.\n");
        mpz_clears(n, e, d, p, q, producto, NULL);
        return 1;
    }

    printf("Modulo RSA: %lu bits\n", mpz_sizeinbase(n, 2));
    printf("Iniciando factorizacion de Las Vegas...\n");

    inicio = clock();

    if (!factorizar_vegas(n, e, d, p, q)) {
        printf("Error durante la factorizacion.\n");
        mpz_clears(n, e, d, p, q, producto, NULL);
        return 1;
    }

    fin = clock();
    tiempo = (double)(fin - inicio) / CLOCKS_PER_SEC;

    /* Comprobar que p*q = n */
    mpz_mul(producto, p, q);

    if (mpz_cmp(producto, n) != 0) {
        printf("Error: los factores no son validos.\n");
        mpz_clears(n, e, d, p, q, producto, NULL);
        return 1;
    }

    printf("\nFactores encontrados:\n\n");

    gmp_printf("p = %Zd\n\n", p);
    gmp_printf("q = %Zd\n\n", q);

    printf("Comprobacion p*q = n: correcta.\n");

    /* Comprobar la primalidad con Miller-Rabin */
    printf("\nComprobando los factores con Miller-Rabin...\n");

    if (miller_rabin(p, rounds) == 1 &&
        miller_rabin(q, rounds) == 1) {

        printf("p supera Miller-Rabin.\n");
        printf("q supera Miller-Rabin.\n");

    } else {

        printf("Error: algun factor no ha superado Miller-Rabin.\n");
        mpz_clears(n, e, d, p, q, producto, NULL);
        return 1;
    }

    printf("\nNumero de rondas Miller-Rabin: %d\n", rounds);
    printf("Tiempo de factorizacion: %.6f segundos\n", tiempo);

    mpz_clears(n, e, d, p, q, producto, NULL);

    return 0;
}
