#ifndef UTILS_H
#define UTILS_H

#include <gmp.h>

int random_base(mpz_t a, const mpz_t N);
int miller_rabin(const mpz_t N, int rounds);

#endif