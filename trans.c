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
    int i, j, k, m;
    int a0, a1, a2, a3, a4, a5, a6, a7;

    if (M == 32 && N == 32) {
        /* 8x8 分块：一次读出一整行 8 个元素再写 8 列，块内数据可以反复复用。 */
        for (i = 0; i < 32; i += 8) {
            for (j = 0; j < 32; j += 8) {
                for (k = 0; k < 8; k++) {
                    a0 = A[i + k][j + 0];
                    a1 = A[i + k][j + 1];
                    a2 = A[i + k][j + 2];
                    a3 = A[i + k][j + 3];
                    a4 = A[i + k][j + 4];
                    a5 = A[i + k][j + 5];
                    a6 = A[i + k][j + 6];
                    a7 = A[i + k][j + 7];
                    B[j + 0][i + k] = a0;
                    B[j + 1][i + k] = a1;
                    B[j + 2][i + k] = a2;
                    B[j + 3][i + k] = a3;
                    B[j + 4][i + k] = a4;
                    B[j + 5][i + k] = a5;
                    B[j + 6][i + k] = a6;
                    B[j + 7][i + k] = a7;
                }
            }
        }
    } else if (M == 64 && N == 64) {
        /* 64x64 的每行是 8 个块，B 的第 j 行与第 j+4 行落在同一组，
           所以 8x8 块要拆成 4x4 的四块：先把上半行右半段暂存到 B，
           再把下半行搬过去，最后按行写右下两块。 */
        for (i = 0; i < 64; i += 8) {
            for (j = 0; j < 64; j += 8) {
                for (k = 0; k < 4; k++) {
                    a0 = A[i + k][j + 0];
                    a1 = A[i + k][j + 1];
                    a2 = A[i + k][j + 2];
                    a3 = A[i + k][j + 3];
                    a4 = A[i + k][j + 4];
                    a5 = A[i + k][j + 5];
                    a6 = A[i + k][j + 6];
                    a7 = A[i + k][j + 7];
                    B[j + 0][i + k] = a0;
                    B[j + 1][i + k] = a1;
                    B[j + 2][i + k] = a2;
                    B[j + 3][i + k] = a3;
                    B[j + 0][i + k + 4] = a4;
                    B[j + 1][i + k + 4] = a5;
                    B[j + 2][i + k + 4] = a6;
                    B[j + 3][i + k + 4] = a7;
                }
                for (m = 0; m < 4; m++) {
                    /* 先把 B[j+m] 这一行补完，再去写与它同组的 B[j+4+m]：
                       顺序反了会把刚写好的行挤出缓存，多出一次缺失。 */
                    a0 = B[j + m][i + 4];
                    a1 = B[j + m][i + 5];
                    a2 = B[j + m][i + 6];
                    a3 = B[j + m][i + 7];

                    a4 = A[i + 4][j + m];
                    a5 = A[i + 5][j + m];
                    a6 = A[i + 6][j + m];
                    a7 = A[i + 7][j + m];
                    B[j + m][i + 4] = a4;
                    B[j + m][i + 5] = a5;
                    B[j + m][i + 6] = a6;
                    B[j + m][i + 7] = a7;

                    /* B[j+m] 写完后，再把它的右半段（暂存值）搬到 B[j+4+m]。 */
                    B[j + 4 + m][i + 0] = a0;
                    B[j + 4 + m][i + 1] = a1;
                    B[j + 4 + m][i + 2] = a2;
                    B[j + 4 + m][i + 3] = a3;

                    a4 = A[i + 4][j + 4 + m];
                    a5 = A[i + 5][j + 4 + m];
                    a6 = A[i + 6][j + 4 + m];
                    a7 = A[i + 7][j + 4 + m];
                    B[j + 4 + m][i + 4] = a4;
                    B[j + 4 + m][i + 5] = a5;
                    B[j + 4 + m][i + 6] = a6;
                    B[j + 4 + m][i + 7] = a7;
                }
            }
        }
    } else {
        /* 61x67 等非方阵：16x16 分块并处理边界。 */
        for (i = 0; i < N; i += 16) {
            for (j = 0; j < M; j += 16) {
                for (k = i; k < i + 16 && k < N; k++) {
                    for (m = j; m < j + 16 && m < M; m++)
                        B[m][k] = A[k][m];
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

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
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

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}
