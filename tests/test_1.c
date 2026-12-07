#include <locale.h>

#include <stdio.h>
#include <stdlib.h>

#include <gmp.h>
#include <mpfr.h>

#include "dujella_petho.h"
#include "matveev.h"
#include "newton.h"

/* ************************************************************************* */

#define m_min 0
#define k_min 2
#define n_min (k + 2)

#define prec 4096
#define k_max 169

/* ************************************************************************* */

static void phi_k(mpfr_ptr rop, mpfr_srcptr x, va_list args)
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

static void dphi_k(mpfr_ptr rop, mpfr_srcptr x, va_list args)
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

static void bound_fun(mpfr_ptr rop, mpfr_srcptr m, va_list args)
{
    mpfr_srcptr log2 = va_arg(args, mpfr_srcptr);
    mpfr_srcptr C = va_arg(args, mpfr_srcptr);
    mpfr_prec_t p = mpfr_get_prec(m);

    mpfr_t lhs, rhs;
    mpfr_inits2(p, lhs, rhs, (mpfr_ptr)NULL);

    mpfr_mul(lhs, m, log2, MPFR_RNDN);

    mpfr_mul_2ui(rhs, m, 1, MPFR_RNDN);
    mpfr_add_ui(rhs, rhs, 1, MPFR_RNDN);
    mpfr_log(rhs, rhs, MPFR_RNDN);
    mpfr_add_ui(rhs, rhs, 1, MPFR_RNDN);
    mpfr_mul(rhs, rhs, C, MPFR_RNDN);

    mpfr_sub(rop, lhs, rhs, MPFR_RNDN);

    mpfr_clears(lhs, rhs, (mpfr_ptr)NULL);
}

static void dbound_fun(mpfr_ptr rop, mpfr_srcptr m, va_list args)
{
    mpfr_srcptr log2 = va_arg(args, mpfr_srcptr);
    mpfr_srcptr C = va_arg(args, mpfr_srcptr);
    mpfr_prec_t p = mpfr_get_prec(m);

    mpfr_t num, den;
    mpfr_inits2(p, num, den, (mpfr_ptr)NULL);

    mpfr_mul_2ui(num, C, 1, MPFR_RNDN);
    mpfr_mul_2ui(den, m, 1, MPFR_RNDN);
    mpfr_add_ui(den, den, 1, MPFR_RNDN);
    mpfr_div(num, num, den, MPFR_RNDN);

    mpfr_sub(rop, log2, num, MPFR_RNDN);

    mpfr_clears(num, den, (mpfr_ptr)NULL);
}

/* ************************************************************************* */

static void progbar(size_t i, size_t i_min, size_t i_max)
{
    int progression = 100 * (i - i_min + 1) / (i_max - i_min + 1);
    int completed = progression / 2;
    int remaining = (100 - progression + 1) / 2;

    putchar('[');
    for (int j = 0; j < completed; j++)
        putchar('#');
    for (int j = 0; j < remaining; j++)
        putchar(' ');
    putchar(']');

    printf(" %i%%   \r", progression);
    fflush(stdout);
}

/* ************************************************************************* */

int main(void)
{
#ifdef _WIN32
    setlocale(LC_ALL, ".UTF8");
#else
    setlocale(LC_ALL, "");
#endif

    mpfr_set_default_prec(prec);

    puts("Calculando alpha e g...");

    mpfr_t *alpha = calloc(k_max + 1, sizeof(mpfr_t));
    mpfr_t *g = calloc(k_max + 1, sizeof(mpfr_t));
    {
        mpfr_t two, temp;
        mpfr_inits2(prec, two, temp, (mpfr_ptr)NULL);
        mpfr_set_ui(two, 2, MPFR_RNDN);

        for (size_t k = k_min; k <= k_max; k++)
        {
            mpfr_init2(alpha[k], prec);
            newton(alpha[k], phi_k, dphi_k, two, k);

            mpfr_init2(g[k], prec);
            mpfr_sub_ui(g[k], alpha[k], 2, MPFR_RNDN);
            mpfr_mul_ui(g[k], g[k], k + 1, MPFR_RNDN);
            mpfr_add_ui(g[k], g[k], 2, MPFR_RNDN);
            mpfr_sub_ui(temp, alpha[k], 1, MPFR_RNDN);
            mpfr_div(g[k], temp, g[k], MPFR_RNDN);
            mpfr_div(g[k], g[k], alpha[k], MPFR_RNDN);

            progbar(k, k_min, k_max);
        }
        puts("\nPRONTO!\n");

        mpfr_clears(two, temp, (mpfr_ptr)NULL);
    }

    puts("Calculando M0 e N0...");

    mat_t *mat = calloc(k_max + 1, sizeof(mat_t));
    mpz_t *M0 = calloc(k_max + 1, sizeof(mpz_t));
    mpz_t *N0 = calloc(k_max + 1, sizeof(mpz_t));
    {
        mpfr_t log_2, m_init, m_root;
        mpfr_inits2(256, log_2, m_init, m_root, (mpfr_ptr)NULL);
        mpfr_log_ui(log_2, 2, MPFR_RNDN);

        for (size_t k = k_min; k <= k_max; k++)
        {
            mat_init(mat[k], 256, 3);
            mat[k]->D = k;

            mpfr_set_ui(mat[k]->alpha[0], 2, MPFR_RNDU);
            mpfr_set(mat[k]->alpha[1], g[k], MPFR_RNDU);
            mpfr_set(mat[k]->alpha[2], alpha[k], MPFR_RNDU);

            mpfr_log_ui(mat[k]->A[0], 2, MPFR_RNDU);
            mpfr_log_ui(mat[k]->A[1], k, MPFR_RNDU);
            mpfr_mul_ui(mat[k]->A[1], mat[k]->A[1], 3, MPFR_RNDU);

            mpfr_log(mat[k]->A[2], alpha[k], MPFR_RNDU);
            mpfr_div_ui(mat[k]->A[2], mat[k]->A[2], k, MPFR_RNDU);

            matveev(mat[k]);

            mpfr_div(m_init, mat[k]->C, log_2, MPFR_RNDU);
            mpfr_mul_2ui(m_init, m_init, 2, MPFR_RNDU);
            mpfr_log(m_root, m_init, MPFR_RNDU);
            mpfr_mul(m_init, m_init, m_root, MPFR_RNDU);

            newton(m_root, bound_fun, dbound_fun, m_init, log_2, mat[k]->C);

            mpz_init(M0[k]);
            mpfr_get_z(M0[k], m_root, MPFR_RNDD);

            mpz_init(N0[k]);
            mpz_mul_ui(N0[k], M0[k], 2);
            mpz_add_ui(N0[k], N0[k], 2);

            progbar(k, k_min, k_max);
        }
        puts("\nPRONTO!\n");

        mpfr_clears(log_2, m_init, m_root, (mpfr_ptr)NULL);
    }

    puts("Calculando eps e q para N0...");

    dp_t *dp = calloc(k_max + 1, sizeof(dp_t));
    mpz_t *M1 = calloc(k_max + 1, sizeof(mpz_t));
    mpz_t *N1 = calloc(k_max + 1, sizeof(mpz_t));
    {
        mpfr_t log_2;
        mpfr_init2(log_2, prec);
        mpfr_log_ui(log_2, 2, MPFR_RNDN);

        for (size_t k = k_min; k <= k_max; k++)
        {
            dp_init(dp[k], prec);

            mpfr_ui_div(dp[k]->A, 1, log_2, MPFR_RNDN);
            mpfr_set_ui(dp[k]->B, 2, MPFR_RNDN);
            mpz_set(dp[k]->N, N0[k]);

            mpfr_log(dp[k]->sigma, alpha[k], MPFR_RNDN);
            mpfr_div(dp[k]->sigma, dp[k]->sigma, log_2, MPFR_RNDN);

            mpfr_log(dp[k]->mu, g[k], MPFR_RNDN);
            mpfr_div(dp[k]->mu, dp[k]->mu, log_2, MPFR_RNDN);

            dujella_petho(dp[k]);

            mpz_init_set(M1[k], dp[k]->M);
            mpz_init(N1[k]);
            mpz_mul_ui(N1[k], M1[k], 2);
            mpz_add_ui(N1[k], N1[k], 2);

            progbar(k, k_min, k_max);
        }
        puts("\nPRONTO!\n");

        mpfr_clear(log_2);
    }

    puts("Escrevendo dados em test_1.csv...");
    {
        FILE *fp = fopen("test_1.csv", "w");
        if (fp == NULL)
            exit(EXIT_FAILURE);

        mpfr_t M0_fr, N0_fr, q_fr, M1_fr, N1_fr;
        mpfr_inits2(prec, M0_fr, N0_fr, q_fr, M1_fr, N1_fr, (mpfr_ptr)NULL);

        fprintf(fp, "k,alpha_k,g_k,C_k,M0_k,N0_k,eps_k,q_k,M1_k,N1_k\n");

        for (size_t k = k_min; k <= k_max; k++)
        {
            mpfr_set_z(M0_fr, M0[k], MPFR_RNDN);
            mpfr_set_z(N0_fr, N0[k], MPFR_RNDN);
            mpfr_set_z(q_fr, dp[k]->q, MPFR_RNDN);
            mpfr_set_z(M1_fr, M1[k], MPFR_RNDN);
            mpfr_set_z(N1_fr, N1[k], MPFR_RNDN);

            fprintf(fp, "%zu,", k);
            mpfr_fprintf(fp, "%.50Rg,%.50Rg,%.49Re,%.49Re,%.49Re,%.49Re,%.49Re,%.49Re,%.49Re\n",
                         alpha[k],
                         g[k],
                         mat[k]->C,
                         M0_fr,
                         N0_fr,
                         dp[k]->eps,
                         q_fr,
                         M1_fr,
                         N1_fr);

            progbar(k, k_min, k_max);
        }
        puts("\nPRONTO!\n");

        mpfr_clears(M0_fr, N0_fr, q_fr, M1_fr, N1_fr, (mpfr_ptr)NULL);
        fclose(fp);
    }

    puts("Testando F(k)_n = 2**m para m <= M1, n <= N1...");
    for (size_t k = k_min; k <= k_max; k++)
    {
        mpz_t *F = calloc(k, sizeof(mpz_t));
        for (size_t i = 0; i < k; i++)
        {
            mpz_init_set_ui(F[i], 1);
            mpz_mul_2exp(F[i], F[i], i);
        }

        mpz_t temp;
        mpz_init(temp);

        size_t m_max = (size_t)mpz_get_ui(M1[k]);
        size_t n_max = (size_t)mpz_get_ui(N1[k]);

        for (size_t n = n_min; n <= n_max; n++)
        {
            mpz_set_ui(temp, 0);
            for (size_t i = 0; i < k; i++)
                mpz_add(temp, temp, F[i]);
            for (size_t i = 0; i < k; i++)
                mpz_set(F[i], (i < k - 1) ? F[i + 1] : temp);

            for (size_t m = m_min; m <= m_max; m++)
            {
                mpz_ui_pow_ui(temp, 2, m);
                if (mpz_cmp(F[k - 1], temp) == 0)
                {
                    printf(
                        "\nSolução encontrada: "
                        "(k, m, n) = (%zu, %zu, %zu)\n",
                        k, m, n);
                }
            }
        }

        mpz_clear(temp);
        for (size_t i = 0; i < k; i++)
            mpz_clear(F[i]);
        free(F);

        progbar(k, k_min, k_max);
    }
    puts("\nPRONTO!\n");

    for (size_t k = k_min; k <= k_max; k++)
    {
        mpfr_clears(alpha[k], g[k], (mpfr_ptr)NULL);
        mpz_clears(M0[k], M1[k], N0[k], N1[k], (mpz_ptr)NULL);
        mat_clear(mat[k]);
        dp_clear(dp[k]);
    }
    free(alpha);
    free(g);
    free(mat);
    free(M0);
    free(N0);
    free(dp);
    free(M1);
    free(N1);

    return 0;
}