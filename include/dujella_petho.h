#ifndef DUJELLA_PETHO_H
#define DUJELLA_PETHO_H

/*****************************************************************************
 *                                                                           *
 *****************************************************************************/

#include <gmp.h>
#include <mpfr.h>

/* ************************************************************************* */

struct dp_struct
{
    mpfr_prec_t prec;

    mpfr_t sigma;
    mpfr_t mu;
    mpfr_t A;
    mpfr_t B;
    mpfr_t eps;

    mpz_t N;
    mpz_t q;
    mpz_t M;
};

typedef struct dp_struct dp_t[1];
typedef struct dp_struct *dp_ptr;

/* ************************************************************************* */

void dp_init(dp_ptr dp, mpfr_prec_t prec);
void dp_clear(dp_ptr dp);

/* ************************************************************************* */

void dujella_petho(dp_ptr dp);

/* ************************************************************************* */

#endif