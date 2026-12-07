#include "matveev.h"

#include <stdlib.h>

/* ************************************************************************* */

void mat_init(mat_ptr mat, mpfr_prec_t prec, size_t t)
{
    mat->prec = prec;
    mat->t = t;
    mat->D = 1;

    mat->alpha = calloc(t, sizeof(mpfr_t));
    mat->A = calloc(t, sizeof(mpfr_t));
    for (size_t i = 0; i < t; i++)
        mpfr_inits2(prec, mat->alpha[i], mat->A[i], (mpfr_ptr)NULL);

    mpfr_init2(mat->C, prec);
}

void mat_clear(mat_ptr mat)
{
    for (size_t i = 0; i < mat->t; i++)
        mpfr_clears(mat->alpha[i], mat->A[i], (mpfr_ptr)NULL);
    free(mat->alpha);
    free(mat->A);

    mpfr_clear(mat->C);
}

/* ************************************************************************* */

void matveev(mat_ptr mat)
{
    mpfr_t temp, pi, A;
    mpfr_inits2(mat->prec, temp, pi, A, (mpfr_ptr)NULL);

    mpfr_set_str(mat->C, "1.4", 10, MPFR_RNDU);

    mpfr_set_ui(temp, 30, MPFR_RNDU);
    mpfr_pow_ui(temp, temp, mat->t + 3, MPFR_RNDU);
    mpfr_mul(mat->C, mat->C, temp, MPFR_RNDU);

    mpfr_set_ui(temp, mat->t, MPFR_RNDU);
    mpfr_pow_ui(temp, temp, 4, MPFR_RNDU);
    mpfr_mul(mat->C, mat->C, temp, MPFR_RNDU);
    mpfr_sqrt_ui(temp, mat->t, MPFR_RNDU);
    mpfr_mul(mat->C, mat->C, temp, MPFR_RNDU);

    mpfr_set_ui(temp, mat->D, MPFR_RNDU);
    mpfr_pow_ui(temp, temp, 2, MPFR_RNDU);
    mpfr_mul(mat->C, mat->C, temp, MPFR_RNDU);

    mpfr_set_ui(temp, mat->D, MPFR_RNDU);
    mpfr_log(temp, temp, MPFR_RNDU);
    mpfr_add_ui(temp, temp, 1, MPFR_RNDU);
    mpfr_mul(mat->C, mat->C, temp, MPFR_RNDU);

    mpfr_const_pi(pi, MPFR_RNDU);
    mpfr_pow_ui(pi, pi, 2, MPFR_RNDU);

    for (size_t i = 0; i < mat->t; i++)
    {
        mpfr_set(A, mat->A[i], MPFR_RNDU);
        mpfr_mul_ui(A, A, mat->D, MPFR_RNDU);

        if (mpfr_sgn(mat->alpha[i]) > 0)
        {
            mpfr_log(temp, mat->alpha[i], MPFR_RNDA);
            mpfr_abs(temp, temp, MPFR_RNDU);
        }
        else
        {
            mpfr_abs(temp, mat->alpha[i], MPFR_RNDU);
            mpfr_log(temp, temp, MPFR_RNDA);
            mpfr_pow_ui(temp, temp, 2, MPFR_RNDU);
            mpfr_add(temp, temp, pi, MPFR_RNDU);
            mpfr_sqrt(temp, temp, MPFR_RNDU);
        }

        if (mpfr_cmp(temp, A) > 0)
            mpfr_set(A, temp, MPFR_RNDU);

        mpfr_set_str(temp, "0.16", 10, MPFR_RNDU);
        if (mpfr_cmp(temp, A) > 0)
            mpfr_set(A, temp, MPFR_RNDU);

        mpfr_mul(mat->C, mat->C, A, MPFR_RNDU);
    }

    mpfr_clears(temp, A, pi, (mpfr_ptr)NULL);
}

/* ************************************************************************* */
