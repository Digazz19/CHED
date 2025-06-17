#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <omp.h>

#define EPSILON 1e-6

typedef struct {
    float *values;
    int *row_index;
    int *col_ptr;
    int rows, cols, nnz;
} CSCMatrix;

float** create_matrix(int rows, int cols, int percentZeros) {
    float **matrix = (float**)malloc(rows * sizeof(float*));
    for (int i = 0; i < rows; i++) {
        matrix[i] = (float*)malloc(cols * sizeof(float));
        for (int j = 0; j < cols; j++) {
            if ((rand() % 100) < percentZeros)
                matrix[i][j] = 0.0f;
            else
                matrix[i][j] = (float)((rand() % 10) + 1);
        }
    }
    return matrix;
}

void free_matrix(float **matrix, int rows) {
    for (int i = 0; i < rows; i++) free(matrix[i]);
    free(matrix);
}

CSCMatrix* convert_to_csc(float **dense, int rows, int cols) {
    CSCMatrix *csc = (CSCMatrix*)malloc(sizeof(CSCMatrix));
    csc->rows = rows;
    csc->cols = cols;

    int nnz = 0;
    for (int j = 0; j < cols; j++)
        for (int i = 0; i < rows; i++)
            if (fabs(dense[i][j]) > EPSILON)
                nnz++;

    csc->values = (float*)malloc(nnz * sizeof(float));
    csc->row_index = (int*)malloc(nnz * sizeof(int));
    csc->col_ptr = (int*)malloc((cols + 1) * sizeof(int));
    csc->nnz = nnz;

    int idx = 0;
    for (int j = 0; j < cols; j++) {
        csc->col_ptr[j] = idx;
        for (int i = 0; i < rows; i++) {
            if (fabs(dense[i][j]) > EPSILON) {
                csc->values[idx] = dense[i][j];
                csc->row_index[idx] = i;
                idx++;
            }
        }
    }
    csc->col_ptr[cols] = idx;
    return csc;
}

void free_csc(CSCMatrix *csc) {
    free(csc->values);
    free(csc->row_index);
    free(csc->col_ptr);
    free(csc);
}

// Standard matrix multiplication (control method).
void standard_multiply(float **A, float **B, float **C, int m, int n, int p) {
    for (int i = 0; i < m; i++){
        for (int j = 0; j < p; j++){
            for (int k = 0; k < n; k++){
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}

void sparse_csc_multiply(float **A, CSCMatrix *B_csc, float **C, int m, int p) {
    #pragma omp parallel for schedule(static)
    for (int j = 0; j < p; j++) {
        for (int idx = B_csc->col_ptr[j]; idx < B_csc->col_ptr[j+1]; idx++) {
            int k = B_csc->row_index[idx];
            float b_val = B_csc->values[idx];
            
            #pragma omp simd
            for (int i = 0; i < m; i++) {
                if (fabs(A[i][k]) > EPSILON) {
                    C[i][j] += A[i][k] * b_val;
                }
            }
        }
    }
}

int compare_matrices(float **mat1, float **mat2, int rows, int cols) {
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            if (fabs(mat1[i][j] - mat2[i][j]) > EPSILON)
                return 0;
    return 1;
}

int main() {
    srand((unsigned int) time(NULL));

    int m = 512, n = 512, p = 512;
    int percentZeros = 70;

    float **A = create_matrix(m, n, percentZeros);
    float **B = create_matrix(n, p, percentZeros);

    float **C_sparse = (float**)malloc(m * sizeof(float*));
    float **C_std = (float**)malloc(m * sizeof(float*));
    for (int i = 0; i < m; i++) {
        C_sparse[i] = (float*)calloc(p, sizeof(float));
        C_std[i] = (float*)calloc(p, sizeof(float));
    }

    CSCMatrix *B_csc = convert_to_csc(B, n, p);

    sparse_csc_multiply(A, B_csc, C_sparse, m, p);
    standard_multiply(A, B, C_std, m, n, p);

    if (compare_matrices(C_sparse, C_std, m, p))
        printf("The CSC sparse multiplication result matches the control matrix.\n");
    else
        printf("The CSC sparse multiplication result does NOT match the control matrix.\n");

    free_matrix(A, m);
    free_matrix(B, n);
    free_matrix(C_sparse, m);
    free_matrix(C_std, m);
    free_csc(B_csc);

    return 0;
}
