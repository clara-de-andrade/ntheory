#include <locale.h>

#include <stdio.h>
#include <stdlib.h>

#include <gmp.h>
#include <mpfr.h>

#include "dujella_petho.h"
#include "matveev.h"
#include "newton.h"
#include "kbonacci.h"

/* ************************************************************************* */

#define m_min 0
#define k_min 2
#define n_min (k + 2)

/* ************************************************************************* */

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

static mat_t *mat;
static mpz_t *M0;
static mpz_t *N0;

static dp_t *dp;
static mpz_t *M1;
static mpz_t *N1;

static void step_init(size_t k_max)
{
    mat = calloc(k_max + 1, sizeof(mat_t));
    M0 = calloc(k_max + 1, sizeof(mpz_t));
    N0 = calloc(k_max + 1, sizeof(mpz_t));

    dp = calloc(k_max + 1, sizeof(dp_t));
    M1 = calloc(k_max + 1, sizeof(mpz_t));
    N1 = calloc(k_max + 1, sizeof(mpz_t));
}

static void step_clear(size_t k_max)
{

    for (size_t k = k_min; k <= k_max; k++)
    {
        mat_clear(mat[k]);
        mpz_clears(M0[k], N0[k], (mpz_ptr)NULL);

        dp_clear(dp[k]);
        mpz_clears(M1[k], N1[k], (mpz_ptr)NULL);
    }

    free(mat);
    free(M0);
    free(N0);
    free(dp);
    free(M1);
    free(N1);
}

static void step_matveev(size_t k_max, mpfr_prec_t prec)
{
    mpfr_t log_2, m_init, m_root;
    mpfr_inits2(256, log_2, m_init, m_root, (mpfr_ptr)NULL);
    mpfr_log_ui(log_2, 2, MPFR_RNDN);

    mpfr_t alpha, g;
    mpfr_inits2(prec, alpha, g, (mpfr_ptr)NULL);

    for (size_t k = k_min; k <= k_max; k++)
    {
        mat_init(mat[k], 256, 3);
        mat[k]->D = k;

        mpfr_set_ui(mat[k]->alpha[0], 2, MPFR_RNDU);
        kbonacci_g(g, k);
        mpfr_set(mat[k]->alpha[1], g, MPFR_RNDU);
        kbonacci_gamma(alpha, k);
        mpfr_set(mat[k]->alpha[2], alpha, MPFR_RNDU);

        mpfr_log_ui(mat[k]->A[0], 2, MPFR_RNDU);
        mpfr_log_ui(mat[k]->A[1], k, MPFR_RNDU);
        mpfr_mul_ui(mat[k]->A[1], mat[k]->A[1], 3, MPFR_RNDU);

        mpfr_log(mat[k]->A[2], alpha, MPFR_RNDU);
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

    mpfr_clears(log_2, m_init, m_root, alpha, g, (mpfr_ptr)NULL);
}

static void step_reduce(size_t k_max, mpfr_prec_t prec)
{
    mpfr_t log_2;
    mpfr_init2(log_2, prec);
    mpfr_log_ui(log_2, 2, MPFR_RNDN);

    mpfr_t alpha, g;
    mpfr_inits2(prec, alpha, g, (mpfr_ptr)NULL);

    for (size_t k = k_min; k <= k_max; k++)
    {
        dp_init(dp[k], prec);

        mpfr_ui_div(dp[k]->A, 1, log_2, MPFR_RNDN);
        mpfr_set_ui(dp[k]->B, 2, MPFR_RNDN);
        mpz_set(dp[k]->N, N0[k]);

        kbonacci_gamma(alpha, k);
        mpfr_log(dp[k]->sigma, alpha, MPFR_RNDN);
        mpfr_div(dp[k]->sigma, dp[k]->sigma, log_2, MPFR_RNDN);

        kbonacci_g(g, k);
        mpfr_log(dp[k]->mu, g, MPFR_RNDN);
        mpfr_div(dp[k]->mu, dp[k]->mu, log_2, MPFR_RNDN);

        dujella_petho(dp[k]);

        mpz_init_set(M1[k], dp[k]->M);
        mpz_init(N1[k]);
        mpz_mul_ui(N1[k], M1[k], 2);
        mpz_add_ui(N1[k], N1[k], 2);

        progbar(k, k_min, k_max);
    }

    mpfr_clears(log_2, alpha, g, (mpfr_ptr)NULL);
}

static void step_export(size_t k_max, mpfr_prec_t prec)
{
    FILE *fp = fopen("test_1.csv", "w");
    if (fp == NULL)
        exit(EXIT_FAILURE);

    mpfr_t alpha, g, M0_fr, N0_fr, q_fr, M1_fr, N1_fr;
    mpfr_inits2(prec, alpha, g, M0_fr, N0_fr, q_fr, M1_fr, N1_fr, (mpfr_ptr)NULL);

    fprintf(fp, "k,alpha_k,g_k,C_k,M0_k,N0_k,eps_k,q_k,M1_k,N1_k\n");

    for (size_t k = k_min; k <= k_max; k++)
    {
        kbonacci_gamma(alpha, k);
        kbonacci_g(g, k);
        mpfr_set_z(M0_fr, M0[k], MPFR_RNDN);
        mpfr_set_z(N0_fr, N0[k], MPFR_RNDN);
        mpfr_set_z(q_fr, dp[k]->q, MPFR_RNDN);
        mpfr_set_z(M1_fr, M1[k], MPFR_RNDN);
        mpfr_set_z(N1_fr, N1[k], MPFR_RNDN);

        fprintf(fp, "%zu,", k);
        mpfr_fprintf(fp, "%.60Rg,%.60Rg,%.59Re,%.59Re,%.59Re,%.59Re,%.59Re,%.59Re,%.59Re\n",
                     alpha,
                     g,
                     mat[k]->C,
                     M0_fr,
                     N0_fr,
                     dp[k]->eps,
                     q_fr,
                     M1_fr,
                     N1_fr);

        progbar(k, k_min, k_max);
    }

    mpfr_clears(alpha, g, M0_fr, N0_fr, q_fr, M1_fr, N1_fr, (mpfr_ptr)NULL);
    fclose(fp);
}

static void step_solutions(size_t k_max)
{
    mpz_t F, pow;
    mpz_inits(F, pow, (mpz_ptr)NULL);

    for (size_t k = k_min; k <= k_max; k++)
    {
        size_t m_max = (size_t)mpz_get_ui(M1[k]);
        size_t n_max = (size_t)mpz_get_ui(N1[k]);

        for (size_t n = n_min; n <= n_max; n++)
        {
            kbonacci_F(F, k, n);
            for (size_t m = m_min; m <= m_max; m++)
            {
                if (n <= m + 1 || n >= 2 * m + 2)
                    continue;
                mpz_ui_pow_ui(pow, 2, m);
                if (mpz_cmp(F, pow) == 0)
                {
                    printf(
                        "\nSolução encontrada: "
                        "(k, m, n) = (%zu, %zu, %zu)\n",
                        k, m, n);
                }
            }
        }

        progbar(k, k_min, k_max);
    }

    mpz_clears(pow, F, (mpz_ptr)NULL);
}

/* ************************************************************************* */

#define k_max 169
#define prec 4096

int main(void)
{
#ifdef _WIN32
    setlocale(LC_ALL, ".UTF8");
#else
    setlocale(LC_ALL, "");
#endif

    mpfr_set_default_prec(prec);

    step_init(k_max);

    puts("Calculando cotas m < M0 e n < N0 (Matveev)...");
    step_matveev(k_max, prec);
    puts("\nPRONTO!\n");

    puts("Reduzindo M1 < M0 e N1 < N0 (Dujella-Petho)...");
    step_reduce(k_max, prec);
    puts("\nPRONTO!\n");

    puts("Exportando dados para test_1.csv...");
    step_export(k_max, prec);
    puts("\nPRONTO!\n");

    puts("Buscando soluções de F(k)_n = 2**m...");
    step_solutions(k_max);
    puts("\nPRONTO!\n");

    step_clear(k_max);
}