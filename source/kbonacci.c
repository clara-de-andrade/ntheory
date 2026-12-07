#include "kbonacci.h"

#include <stdlib.h>
#include "newton.h"

/* ************************************************************************* */

static void Phi_k(mpfr_ptr rop, mpfr_srcptr x, va_list args)
{
    size_t k = va_arg(args, size_t);
    mpfr_prec_t p = mpfr_get_prec(x);

    mpfr_t acc;
    mpfr_init2(acc, p);
    mpfr_set_ui(acc, 1, MPFR_RNDN);

    for (size_t i = 0; i < k; i++)
    {
        mpfr_mul(acc, acc, x, MPFR_RNDN);
        mpfr_sub_ui(acc, acc, 1, MPFR_RNDN);
    }

    mpfr_set(rop, acc, MPFR_RNDN);
    mpfr_clear(acc);
}

static void dPhi_k(mpfr_ptr rop, mpfr_srcptr x, va_list args)
{
    size_t k = va_arg(args, size_t);
    mpfr_prec_t p = mpfr_get_prec(x);

    mpfr_t val, der;
    mpfr_inits2(p, val, der, (mpfr_ptr)NULL);

    mpfr_set_ui(val, 1, MPFR_RNDN);
    mpfr_set_ui(der, 0, MPFR_RNDN);

    for (size_t i = 0; i < k; i++)
    {
        mpfr_fma(der, der, x, val, MPFR_RNDN);
        mpfr_mul(val, val, x, MPFR_RNDN);
        mpfr_sub_ui(val, val, 1, MPFR_RNDN);
    }

    mpfr_set(rop, der, MPFR_RNDN);
    mpfr_clears(val, der, (mpfr_ptr)NULL);
}

/* ************************************************************************* */

void kbonacci_gamma(mpfr_ptr rop, size_t k)
{
    static mpfr_t *cache = NULL;
    static int *valid = NULL;
    static size_t cap = 0;

    mpfr_prec_t prec = mpfr_get_prec(rop);

    if (k >= cap)
    {
        size_t new_cap = (cap == 0) ? 32 : cap;
        while (new_cap <= k)
            new_cap <<= 1;

        mpfr_t *new_cache = realloc(cache, new_cap * sizeof(mpfr_t));
        int *new_valid = realloc(valid, new_cap * sizeof(int));
        if (new_cache == NULL || new_valid == NULL)
            abort();

        for (size_t i = cap; i < new_cap; i++)
            new_valid[i] = 0;

        cache = new_cache;
        valid = new_valid;
        cap = new_cap;
    }

    if (!valid[k] || mpfr_get_prec(cache[k]) < prec)
    {
        if (!valid[k])
        {
            mpfr_init2(cache[k], prec);
            valid[k] = 1;
        }
        else
            mpfr_set_prec(cache[k], prec);

        if (k < 2)
            mpfr_set_ui(cache[k], 1, MPFR_RNDN);
        else
        {
            mpfr_t init;
            mpfr_init2(init, prec);
            mpfr_set_ui(init, 1, MPFR_RNDN);
            mpfr_div_2ui(init, init, k, MPFR_RNDN);
            mpfr_ui_sub(init, 2, init, MPFR_RNDN);

            newton(cache[k], Phi_k, dPhi_k, init, k);

            mpfr_clear(init);
        }
    }

    mpfr_set(rop, cache[k], MPFR_RNDN);
}

void kbonacci_g(mpfr_ptr rop, size_t k)
{
    static mpfr_t *cache = NULL;
    static int *valid = NULL;
    static size_t cap = 0;

    mpfr_prec_t prec = mpfr_get_prec(rop);

    if (k >= cap)
    {
        size_t new_cap = (cap == 0) ? 32 : cap;
        while (new_cap <= k)
            new_cap <<= 2;

        mpfr_t *new_cache = realloc(cache, new_cap * sizeof(mpfr_t));
        int *new_valid = realloc(valid, new_cap * sizeof(int));
        if (new_cache == NULL || new_valid == NULL)
            abort();

        for (size_t i = cap; i < new_cap; i++)
            new_valid[i] = 0;

        cache = new_cache;
        valid = new_valid;
        cap = new_cap;
    }

    if (!valid[k] || mpfr_get_prec(cache[k]) < prec)
    {
        if (!valid[k])
        {
            mpfr_init2(cache[k], prec);
            valid[k] = 1;
        }
        else
            mpfr_set_prec(cache[k], prec);

        if (k < 2)
            mpfr_set_ui(cache[k], 1, MPFR_RNDN);
        else
        {
            mpfr_t gamma, temp;
            mpfr_inits2(prec, gamma, temp, (mpfr_ptr)NULL);

            kbonacci_gamma(gamma, k);

            mpfr_sub_ui(cache[k], gamma, 2, MPFR_RNDN);
            mpfr_mul_ui(cache[k], cache[k], k + 1, MPFR_RNDN);
            mpfr_add_ui(cache[k], cache[k], 2, MPFR_RNDN);
            mpfr_sub_ui(temp, gamma, 1, MPFR_RNDN);
            mpfr_div(cache[k], temp, cache[k], MPFR_RNDN);

            mpfr_clears(gamma, temp, (mpfr_ptr)NULL);
        }
    }

    mpfr_set(rop, cache[k], MPFR_RNDN);
}

/* ************************************************************************* */

void kbonacci_F(mpz_ptr rop, size_t k, size_t n)
{
    static mpz_t **cache = NULL;
    static size_t *len = NULL;
    static size_t *cap = NULL;
    static size_t k_cap = 0;

    if (k < 2)
    {
        mpz_set_ui(rop, (n == 0) ? 0 : 1);
        return;
    }

    if (k >= k_cap)
    {
        size_t new_k_cap = (k_cap == 0) ? 32 : k_cap;
        while (new_k_cap <= k)
            new_k_cap *= 2;

        mpz_t **new_cache = realloc(cache, new_k_cap * sizeof(mpz_t *));
        size_t *new_len = realloc(len, new_k_cap * sizeof(size_t));
        size_t *new_cap = realloc(cap, new_k_cap * sizeof(size_t));
        if (new_cache == NULL || new_len == NULL || new_cap == NULL)
            abort();

        for (size_t i = k_cap; i < new_k_cap; i++)
        {
            new_cache[i] = NULL;
            new_len[i] = 0;
            new_cap[i] = 0;
        }

        cache = new_cache;
        len = new_len;
        cap = new_cap;
        k_cap = new_k_cap;
    }

    if (n >= len[k])
    {
        size_t req_len = n + 1;
        if (req_len > cap[k])
        {
            size_t new_cap = (cap[k] == 0) ? 128 : cap[k];
            while (new_cap < req_len)
                new_cap *= 2;

            mpz_t *new_row = realloc(cache[k], new_cap * sizeof(mpz_t));
            if (new_row == NULL)
                abort();

            cache[k] = new_row;
            cap[k] = new_cap;
        }

        for (size_t idx = len[k]; idx <= n; idx++)
        {
            mpz_init(cache[k][idx]);

            if (idx == 0)
                mpz_set_ui(cache[k][0], 0);
            else if (idx == 1)
                mpz_set_ui(cache[k][1], 1);
            else if (idx <= k + 1)
                mpz_ui_pow_ui(cache[k][idx], 2, idx - 2);
            else
            {
                mpz_set_ui(cache[k][idx], 0);
                for (size_t j = 1; j <= k; j++)
                    mpz_add(cache[k][idx], cache[k][idx], cache[k][idx - j]);
            }
        }

        len[k] = req_len;
    }

    mpz_set(rop, cache[k][n]);
}

/* ************************************************************************* */