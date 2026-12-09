/*
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

/*
 * transpose_submit - This is the solution transpose function that you
 *     will be graded on for Part B of the assignment. Do not change
 *     the description string "Transpose submission", as the driver
 *     searches for that string to identify the transpose function to
 *     be graded.
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    // 32*32
    if (M == 32)
    {
        for (int i = 0; i < 32; i += 8)
        {
            for (int j = 0; j < 32; j += 8)
            {
                for (int k = i; k < i + 8; k++)
                {
                    int a0 = A[k][j];
                    int a1 = A[k][j + 1];
                    int a2 = A[k][j + 2];
                    int a3 = A[k][j + 3];
                    int a4 = A[k][j + 4];
                    int a5 = A[k][j + 5];
                    int a6 = A[k][j + 6];
                    int a7 = A[k][j + 7];
                    B[j][k] = a0;
                    B[j + 1][k] = a1;
                    B[j + 2][k] = a2;
                    B[j + 3][k] = a3;
                    B[j + 4][k] = a4;
                    B[j + 5][k] = a5;
                    B[j + 6][k] = a6;
                    B[j + 7][k] = a7;
                }
            }
        }
    }
    // 64*64
    else if (M == 64)
    {
        for (int i = 0; i < 64; i += 8)
        {
            for (int j = 0; j < 64; j += 8)
            {
                for (int k = i; k < i + 4; k++)
                {
                    int a0 = A[k][j];
                    int a1 = A[k][j + 1];
                    int a2 = A[k][j + 2];
                    int a3 = A[k][j + 3];
                    int a4 = A[k][j + 4];
                    int a5 = A[k][j + 5];
                    int a6 = A[k][j + 6];
                    int a7 = A[k][j + 7];
                    B[j][k] = a0;
                    B[j + 1][k] = a1;
                    B[j + 2][k] = a2;
                    B[j + 3][k] = a3;
                    B[j][k + 4] = a4;
                    B[j + 1][k + 4] = a5;
                    B[j + 2][k + 4] = a6;
                    B[j + 3][k + 4] = a7;
                }
                for (int k = j; k < j + 4; k++)
                {
                    int t0 = B[k][i + 4];
                    int t1 = B[k][i + 5];
                    int t2 = B[k][i + 6];
                    int t3 = B[k][i + 7];
                    int b0 = A[i + 4][k];
                    int b1 = A[i + 5][k];
                    int b2 = A[i + 6][k];
                    int b3 = A[i + 7][k];
                    int d0 = A[i + 4][k + 4];
                    int d1 = A[i + 5][k + 4];
                    int d2 = A[i + 6][k + 4];
                    int d3 = A[i + 7][k + 4];
                    B[k][i + 4] = b0;
                    B[k][i + 5] = b1;
                    B[k][i + 6] = b2;
                    B[k][i + 7] = b3;
                    B[k + 4][i] = t0;
                    B[k + 4][i + 1] = t1;
                    B[k + 4][i + 2] = t2;
                    B[k + 4][i + 3] = t3;
                    B[k + 4][i + 4] = d0;
                    B[k + 4][i + 5] = d1;
                    B[k + 4][i + 6] = d2;
                    B[k + 4][i + 7] = d3;
                }
            }
        }
    }
    // universal
    else
    {
        for (int i = 0; i < N; i += 16)
        {
            for (int j = 0; j < M; j += 16)
            {
                int im = i + 16 < N ? i + 16 : N;
                int jm = j + 16 < M ? j + 16 : M;
                for (int k = i; k < im; k++)
                {
                    for (int l = j; l < jm; l++)
                    {
                        B[l][k] = A[k][l];
                    }
                }
            }
        }
    }
}

/*
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started.
 */

/*
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;

    for (i = 0; i < N; i++)
    {
        for (j = 0; j < M; j++)
        {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }
}

/*
 * registerFunctions - This function registers your transpose
 *     functions with the driver.  At runtime, the driver will
 *     evaluate each of the registered functions and summarize their
 *     performance. This is a handy way to experiment with different
 *     transpose strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc);

    /* Register any additional transpose functions */
    registerTransFunction(trans, trans_desc);
}

/*
 * is_transpose - This helper function checks if B is the transpose of
 *     A. You can check the correctness of your transpose by calling
 *     it before returning from the transpose function.
 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++)
    {
        for (j = 0; j < M; ++j)
        {
            if (A[i][j] != B[j][i])
            {
                return 0;
            }
        }
    }
    return 1;
}
