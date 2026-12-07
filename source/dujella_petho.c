#include "dujella_petho.h"

/* ************************************************************************* */

void dp_init(dp_ptr dp, mpfr_prec_t prec)
{
    dp->prec = prec;
    mpfr_inits2(prec,
                dp->sigma, dp->mu, dp->A, dp->B, dp->eps, (mpfr_ptr)NULL);
    mpz_inits(dp->N, dp->q, dp->M, (mpz_ptr)NULL);
}

void dp_clear(dp_ptr dp)
{
    mpfr_clears(dp->sigma, dp->mu, dp->A, dp->B, dp->eps, (mpfr_ptr)NULL);
    mpz_clears(dp->N, dp->q, dp->M, (mpz_ptr)NULL);
}

/* ************************************************************************* */

void dujella_petho(dp_ptr dp)
{
    mpz_t target;
    mpz_init(target);
    mpz_mul_ui(target, dp->N, 6);

    mpz_t q, q_old, q_new, a;
    mpz_inits(q, q_old, q_new, a, (mpz_ptr)NULL);

    mpz_set_ui(q, 0);
    mpz_set_ui(q_old, 1);

    mpfr_t eta, temp, t1, t2, eps;
    mpfr_inits2(dp->prec, eta, temp, t1, t2, eps, (mpfr_ptr)NULL);

    mpfr_set(eta, dp->sigma, MPFR_RNDN);

    while (1)
    {
        mpfr_get_z(a, eta, MPFR_RNDD);
        mpfr_sub_z(eta, eta, a, MPFR_RNDN);

        mpz_mul(q_new, q, a);
        mpz_add(q_new, q_new, q_old);
        mpz_set(q_old, q);
        mpz_set(q, q_new);

        if (mpfr_zero_p(eta))
            break;
        mpfr_ui_div(eta, 1, eta, MPFR_RNDN);

        if (mpz_cmp(q, target) <= 0)
            continue;

        mpfr_mul_z(t1, dp->mu, q, MPFR_RNDN);
        mpfr_round(temp, t1);
        mpfr_sub(t1, t1, temp, MPFR_RNDN);
        mpfr_abs(t1, t1, MPFR_RNDN);

        mpfr_mul_z(t2, dp->sigma, q, MPFR_RNDN);
        mpfr_round(temp, t2);
        mpfr_sub(t2, t2, temp, MPFR_RNDN);
        mpfr_abs(t2, t2, MPFR_RNDN);
        mpfr_mul_z(t2, t2, dp->N, MPFR_RNDN);

        mpfr_sub(eps, t1, t2, MPFR_RNDD);
        if (mpfr_sgn(eps) <= 0)
            continue;

        break;
    }

    mpz_set(dp->q, q);
    mpfr_set(dp->eps, eps, MPFR_RNDN);

    mpz_clears(target, q, q_old, q_new, a, (mpz_ptr)NULL);
    mpfr_clears(eta, t1, t2, eps, (mpfr_ptr)NULL);

    mpfr_t num, den;
    mpfr_inits2(dp->prec, num, den, (mpfr_ptr)NULL);

    mpfr_mul_z(num, dp->A, dp->q, MPFR_RNDN);
    mpfr_div(num, num, dp->eps, MPFR_RNDN);
    mpfr_log(num, num, MPFR_RNDN);
    mpfr_log(den, dp->B, MPFR_RNDN);
    mpfr_div(temp, num, den, MPFR_RNDU);

    mpfr_get_z(dp->M, temp, MPFR_RNDD);

    mpfr_clears(num, den, temp, (mpfr_ptr)NULL);
}

/* ************************************************************************* */