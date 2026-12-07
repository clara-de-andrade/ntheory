#ifndef KBONACCI_H
#define KBONACCI_H

/*****************************************************************************
 *                                                                           *
 *****************************************************************************/

#include <stddef.h>

#include <gmp.h>
#include <mpfr.h>

/* ************************************************************************* */

void kbonacci_gamma(mpfr_ptr rop, size_t k);
void kbonacci_g(mpfr_ptr rop, size_t k);

void kbonacci_F(mpz_ptr rop, size_t k, size_t n);

/* ************************************************************************* */

#endif
