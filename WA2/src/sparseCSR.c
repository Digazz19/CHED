<<<<<<< HEAD
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <omp.h>

typedef struct {
    float *values;    
    int   *col_index;  
    int   *row_ptr;    
    int    rows;
    int    cols;
} CSRMatrix;

#define EPSILON 1e-6

// Function to create a float matrix with a specified percentage of zeros (value between 0-99).
// Non-zero entries are generated randomly (values between 1.0 and 10.0).
float** create_matrix(int rows, int cols, int percentZeros) {
    float **matrix = (float**)malloc(rows * sizeof(float*));
    if (!matrix) {
        fprintf(stderr, "Memory allocation failed for matrix rows.\n");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < rows; i++) {
        matrix[i] = (float*)malloc(cols * sizeof(float));
        
        if (!matrix[i]) {
            fprintf(stderr, "Memory allocation failed for matrix[%d].\n", i);
            exit(EXIT_FAILURE);
        }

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
    for (int i = 0; i < rows; i++) 
        free(matrix[i]);
    free(matrix);
}

// Conversão de float** para CSRMatrix
CSRMatrix* convert_to_opt(float **dense, int rows, int cols) {
    CSRMatrix *csr = (CSRMatrix*)malloc(sizeof(CSRMatrix));
    csr->rows = rows;
    csr->cols = cols;

    int nnz = 0;
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            if (fabs(dense[i][j]) > EPSILON)
                nnz++;

    csr->values    = (float*)malloc(nnz * sizeof(float));
    csr->col_index = (int*)malloc(nnz * sizeof(int));
    csr->row_ptr   = (int*)malloc((rows + 1) * sizeof(int));

    int idx = 0;
    for (int i = 0; i < rows; i++) {
        csr->row_ptr[i] = idx;
        for (int j = 0; j < cols; j++) {
            if (fabs(dense[i][j]) > EPSILON) {
                csr->values[idx] = dense[i][j];
                csr->col_index[idx] = j;
                idx++;
            }
        }
    }
    csr->row_ptr[rows] = idx;
    return csr;
}

// Libertar CSR
void free_opt(CSRMatrix *csr) {
    free(csr->values);
    free(csr->col_index);
    free(csr->row_ptr);
    free(csr);
}

// Naive sparse matrix multiplication.
// Multiplies matrix A (of size m x n) by matrix B (of size n x p)
// to produce matrix C (of size m x p).
// This version checks for zero entries to avoid unnecessary multiplications.
// This is your base code. Now, improve it in any way you wish!
void sparse_multiply(float **A, float **B, float **C, int m, int n, int p) {
    for (int i = 0; i < m; i++) {
        for (int k = 0; k < n; k++) {
            if (fabs(A[i][k]) > EPSILON) {
                for (int j = 0; j < p; j++) {
                    if (fabs(B[k][j]) > EPSILON) {
                        C[i][j] += A[i][k] * B[k][j];
                    }
                }
            }
        }
    }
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

// Optimized Multiplication for sparse matrices
void sparse_csr_multiply(CSRMatrix *A, float **B, float **C, int p) {
    #pragma omp parallel for schedule(static)
    for (int i = 0; i < A->rows; i++) {
        for (int idx = A->row_ptr[i]; idx < A->row_ptr[i + 1]; idx++) {
            int k = A->col_index[idx];
            float a_val = A->values[idx];
            
            #pragma omp simd
            for (int j = 0; j < p; j++) {
                C[i][j] += a_val * B[k][j];
            }
        }
    }
}

// Function to compare two float matrices using a tolerance.
// Returns 1 if the matrices are identical within the tolerance, otherwise 0.
int compare_matrices(float **mat1, float **mat2, int rows, int cols) {
    for (int i = 0; i < rows; i++){
        for (int j = 0; j < cols; j++){
            if (fabs(mat1[i][j] - mat2[i][j]) > EPSILON)
                return 0;
        }
    }
    return 1;
}

int main() {
    // Seed the random number generator.
    srand((unsigned int) time(NULL));

    // Define matrix dimensions.
    int m = 8192; // Rows in matrix A.
    int n = 8192; // Columns in matrix A and rows in matrix B.
    int p = 8192; // Columns in matrix B.
    
    // Define the percentage of zeros to be inserted (e.g., 70% zeros).
    int percentZeros = 70;

    // Create matrices A and B with the specified sparsity.
    float **A_dense = create_matrix(m, n, percentZeros);
    float **B = create_matrix(n, p, percentZeros);

    CSRMatrix *A = convert_to_opt(A_dense, m, n);

    // Allocate result matrices for sparse and standard multiplication.
    float **C_sparse = (float**)malloc(m * sizeof(float*));
    float **C_std    = (float**)malloc(m * sizeof(float*));
    if (!C_sparse || !C_std) {
        fprintf(stderr, "Memory allocation failed for result matrices.\n");
        exit(EXIT_FAILURE);
    }
    for (int i = 0; i < m; i++) {
        C_sparse[i] = (float*)malloc(p * sizeof(float));
        C_std[i]    = (float*)malloc(p * sizeof(float));
        if (!C_sparse[i] || !C_std[i]) {
            fprintf(stderr, "Memory allocation failed for result matrix row %d.\n", i);
            exit(EXIT_FAILURE);
        }

        // Initialize matrix C to zero.
        for (int j = 0; j < p; j++) {
            C_sparse[i][j] = 0.0f;
            C_std[i][j] = 0.0f;
        }
    }
    
    // Perform the standard multiplication to create the control matrix.
    standard_multiply(A_dense, B, C_std, m, n, p);

    // Multiplicação otimizada
    sparse_csr_multiply(A, B, C_sparse, p);

    if (compare_matrices(C_sparse, C_std, m, p))
        printf("The CSR sparse multiplication result matches the control matrix.\n");
    else
        printf("The CSR sparse multiplication result does NOT match the control matrix.\n");


    // Free all allocated memory.
    free_matrix(A_dense, m);
    free_matrix(B, n);
    free_matrix(C_sparse, m);
    free_matrix(C_std, m);
    free_opt(A);

    return 0;
}
=======
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <omp.h>

typedef struct {
    float *values;    
    int   *col_index;  
    int   *row_ptr;    
    int    rows;
    int    cols;
} CSRMatrix;

#define EPSILON 1e-6

// Function to create a float matrix with a specified percentage of zeros (value between 0-99).
// Non-zero entries are generated randomly (values between 1.0 and 10.0).
float** create_matrix(int rows, int cols, int percentZeros) {
    float **matrix = (float**)malloc(rows * sizeof(float*));
    if (!matrix) {
        fprintf(stderr, "Memory allocation failed for matrix rows.\n");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < rows; i++) {
        matrix[i] = (float*)malloc(cols * sizeof(float));
        
        if (!matrix[i]) {
            fprintf(stderr, "Memory allocation failed for matrix[%d].\n", i);
            exit(EXIT_FAILURE);
        }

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
    for (int i = 0; i < rows; i++) 
        free(matrix[i]);
    free(matrix);
}

// Conversão de float** para CSRMatrix
CSRMatrix* convert_to_opt(float **dense, int rows, int cols) {
    CSRMatrix *csr = (CSRMatrix*)malloc(sizeof(CSRMatrix));
    csr->rows = rows;
    csr->cols = cols;

    int nnz = 0;
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            if (fabs(dense[i][j]) > EPSILON)
                nnz++;

    csr->values    = (float*)malloc(nnz * sizeof(float));
    csr->col_index = (int*)malloc(nnz * sizeof(int));
    csr->row_ptr   = (int*)malloc((rows + 1) * sizeof(int));

    int idx = 0;
    for (int i = 0; i < rows; i++) {
        csr->row_ptr[i] = idx;
        for (int j = 0; j < cols; j++) {
            if (fabs(dense[i][j]) > EPSILON) {
                csr->values[idx] = dense[i][j];
                csr->col_index[idx] = j;
                idx++;
            }
        }
    }
    csr->row_ptr[rows] = idx;
    return csr;
}

// Libertar CSR
void free_opt(CSRMatrix *csr) {
    free(csr->values);
    free(csr->col_index);
    free(csr->row_ptr);
    free(csr);
}

// Naive sparse matrix multiplication.
// Multiplies matrix A (of size m x n) by matrix B (of size n x p)
// to produce matrix C (of size m x p).
// This version checks for zero entries to avoid unnecessary multiplications.
// This is your base code. Now, improve it in any way you wish!
void sparse_multiply(float **A, float **B, float **C, int m, int n, int p) {
    for (int i = 0; i < m; i++) {
        for (int k = 0; k < n; k++) {
            if (fabs(A[i][k]) > EPSILON) {
                for (int j = 0; j < p; j++) {
                    if (fabs(B[k][j]) > EPSILON) {
                        C[i][j] += A[i][k] * B[k][j];
                    }
                }
            }
        }
    }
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

// Optimized Multiplication for sparse matrices
void sparse_csr_multiply(CSRMatrix *A, float **B, float **C, int p) {
    #pragma omp parallel for schedule(static)
    for (int i = 0; i < A->rows; i++) {
        for (int idx = A->row_ptr[i]; idx < A->row_ptr[i + 1]; idx++) {
            int k = A->col_index[idx];
            float a_val = A->values[idx];
            
            #pragma omp simd
            for (int j = 0; j < p; j++) {
                C[i][j] += a_val * B[k][j];
            }
        }
    }
}

// Function to compare two float matrices using a tolerance.
// Returns 1 if the matrices are identical within the tolerance, otherwise 0.
int compare_matrices(float **mat1, float **mat2, int rows, int cols) {
    for (int i = 0; i < rows; i++){
        for (int j = 0; j < cols; j++){
            if (fabs(mat1[i][j] - mat2[i][j]) > EPSILON)
                return 0;
        }
    }
    return 1;
}

int main() {
    // Seed the random number generator.
    srand((unsigned int) time(NULL));

    // Define matrix dimensions.
    int m = 512; // Rows in matrix A.
    int n = 512; // Columns in matrix A and rows in matrix B.
    int p = 512; // Columns in matrix B.
    
    // Define the percentage of zeros to be inserted (e.g., 70% zeros).
    int percentZeros = 70;

    // Create matrices A and B with the specified sparsity.
    float **A_dense = create_matrix(m, n, percentZeros);
    float **B = create_matrix(n, p, percentZeros);

    CSRMatrix *A = convert_to_opt(A_dense, m, n);

    // Allocate result matrices for sparse and standard multiplication.
    float **C_sparse = (float**)malloc(m * sizeof(float*));
    float **C_std    = (float**)malloc(m * sizeof(float*));
    if (!C_sparse || !C_std) {
        fprintf(stderr, "Memory allocation failed for result matrices.\n");
        exit(EXIT_FAILURE);
    }
    for (int i = 0; i < m; i++) {
        C_sparse[i] = (float*)malloc(p * sizeof(float));
        C_std[i]    = (float*)malloc(p * sizeof(float));
        if (!C_sparse[i] || !C_std[i]) {
            fprintf(stderr, "Memory allocation failed for result matrix row %d.\n", i);
            exit(EXIT_FAILURE);
        }

        // Initialize matrix C to zero.
        for (int j = 0; j < p; j++) {
            C_sparse[i][j] = 0.0f;
            C_std[i][j] = 0.0f;
        }
    }
    
    // Perform the standard multiplication to create the control matrix.
    standard_multiply(A_dense, B, C_std, m, n, p);

    // Multiplicação otimizada
    sparse_csr_multiply(A, B, C_sparse, p);

    if (compare_matrices(C_sparse, C_std, m, p))
        printf("The CSR sparse multiplication result matches the control matrix.\n");
    else
        printf("The CSR sparse multiplication result does NOT match the control matrix.\n");


    // Free all allocated memory.
    free_matrix(A_dense, m);
    free_matrix(B, n);
    free_matrix(C_sparse, m);
    free_matrix(C_std, m);
    free_opt(A);

    return 0;
}
>>>>>>> 9d0fb27c93cb398ee196da3e1bf68b743261617c
