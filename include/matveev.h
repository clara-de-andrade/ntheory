#ifndef MATVEEV_H
#define MATVEEV_H

/*****************************************************************************
 *                                                                           *
 *****************************************************************************/

#include <stddef.h>

#include <gmp.h>
#include <mpfr.h>

/* ************************************************************************* */

struct mat_struct
{
    mpfr_prec_t prec;

    size_t t;
    mpfr_t *alpha;

    mpfr_t *A;
    size_t D;

    mpfr_t C;
};

typedef struct mat_struct mat_t[1];
typedef struct mat_struct *mat_ptr;

/* ************************************************************************* */

void mat_init(mat_ptr mat, mpfr_prec_t prec, size_t m);
void mat_clear(mat_ptr mat);

/* ************************************************************************* */

void matveev(mat_ptr mat);

/* ************************************************************************* */

#endif
