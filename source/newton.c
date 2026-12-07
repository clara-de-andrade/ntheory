#include "newton.h"

/* ************************************************************************* */

void newton(mpfr_ptr rop, fun_t fun, fun_t dfun, mpfr_srcptr init, ...)
{
    mpfr_prec_t prec = mpfr_get_prec(rop);

    mpfr_t x, x_new, fx, dfx, step, eps;
    mpfr_inits2(prec, x, x_new, fx, dfx, step, eps, (mpfr_ptr)NULL);

    mpfr_set(x, init, MPFR_RNDN);
    mpfr_exp_t init_exp = -(mpfr_exp_t)(prec + 8);

    va_list ap, ap_copy;
    va_start(ap, init);

    size_t max_iter = (size_t)prec * 4 + 64;
    for (size_t i = 0; i < max_iter; i++)
    {
        va_copy(ap_copy, ap);
        fun(fx, x, ap_copy);
        va_end(ap_copy);

        if (mpfr_zero_p(fx))
            break;

        va_copy(ap_copy, ap);
        dfun(dfx, x, ap_copy);
        va_end(ap_copy);

        if (mpfr_zero_p(dfx))
            break;

        mpfr_div(step, fx, dfx, MPFR_RNDN);
        mpfr_sub(x_new, x, step, MPFR_RNDN);

        if (mpfr_cmp(x_new, x) == 0)
            break;

        mpfr_exp_t exp = init_exp;
        if (!mpfr_zero_p(x) && mpfr_get_exp(x) > 0)
            exp += mpfr_get_exp(x);
        mpfr_set_ui_2exp(eps, 1, exp, MPFR_RNDN);

        if (mpfr_cmp_abs(step, eps) <= 0)
            break;

        mpfr_set(x, x_new, MPFR_RNDN);
    }

    mpfr_set(rop, x, MPFR_RNDN);

    va_end(ap);
    mpfr_clears(x, x_new, fx, dfx, step, eps, (mpfr_ptr)NULL);
}

/* ************************************************************************* */