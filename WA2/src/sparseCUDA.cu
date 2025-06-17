<<<<<<< HEAD
// sparse_csr_cuda_optimized.cu
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <cuda_runtime.h>

#define EPSILON 1e-6

typedef struct {
    float *values;
    int *col_index;
    int *row_ptr;
    int rows, cols, nnz;
} CSRMatrix;

__global__ void csr_kernel(
    int rows, int p,
    const float *values,
    const int *col_index,
    const int *row_ptr,
    const float *B,
    float *C)
{
    int row = blockIdx.y * blockDim.y + threadIdx.y;
    int col = blockIdx.x * blockDim.x + threadIdx.x;

    if (row >= rows || col >= p) return;

    float acc = 0.0f;
    for (int idx = row_ptr[row]; idx < row_ptr[row + 1]; idx++) {
        int k = col_index[idx];
        acc += values[idx] * B[k * p + col];
    }

    C[row * p + col] = acc;
}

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

CSRMatrix* convert_to_csr(float **dense, int rows, int cols) {
    CSRMatrix *csr = (CSRMatrix*)malloc(sizeof(CSRMatrix));
    csr->rows = rows;
    csr->cols = cols;

    int nnz = 0;
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            if (fabs(dense[i][j]) > EPSILON)
                nnz++;

    csr->values = (float*)malloc(nnz * sizeof(float));
    csr->col_index = (int*)malloc(nnz * sizeof(int));
    csr->row_ptr = (int*)malloc((rows + 1) * sizeof(int));
    csr->nnz = nnz;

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

void free_csr(CSRMatrix *csr) {
    free(csr->values);
    free(csr->col_index);
    free(csr->row_ptr);
    free(csr);
}

int compare_matrices(float *A, float **B, int rows, int cols) {
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            if (fabs(A[i * cols + j] - B[i][j]) > EPSILON)
                return 0;
    return 1;
}

void standard_multiply(float **A, float **B, float **C, int m, int n, int p) {
    for (int i = 0; i < m; i++)
        for (int j = 0; j < p; j++)
            for (int k = 0; k < n; k++)
                C[i][j] += A[i][k] * B[k][j];
}

int main() {
    srand(time(NULL));
    int m = 32, n = 32, p = 32, percentZeros = 70;

    float **A_dense = create_matrix(m, n, percentZeros);
    float **B_dense = create_matrix(n, p, percentZeros);
    CSRMatrix *A = convert_to_csr(A_dense, m, n);

    float *B_flat = (float*)malloc(n * p * sizeof(float));
    for (int i = 0; i < n; i++)
        for (int j = 0; j < p; j++)
            B_flat[i * p + j] = B_dense[i][j];

    float *C_gpu = (float*)calloc(m * p, sizeof(float));
    float **C_std = (float**)malloc(m * sizeof(float*));
    for (int i = 0; i < m; i++) C_std[i] = (float*)calloc(p, sizeof(float));

    float *d_values, *d_B, *d_C;
    int *d_col_index, *d_row_ptr;

    cudaMalloc(&d_values, A->nnz * sizeof(float));
    cudaMalloc(&d_col_index, A->nnz * sizeof(int));
    cudaMalloc(&d_row_ptr, (m + 1) * sizeof(int));
    cudaMalloc(&d_B, n * p * sizeof(float));
    cudaMalloc(&d_C, m * p * sizeof(float));

    cudaMemcpy(d_values, A->values, A->nnz * sizeof(float), cudaMemcpyHostToDevice);
    cudaMemcpy(d_col_index, A->col_index, A->nnz * sizeof(int), cudaMemcpyHostToDevice);
    cudaMemcpy(d_row_ptr, A->row_ptr, (m + 1) * sizeof(int), cudaMemcpyHostToDevice);
    cudaMemcpy(d_B, B_flat, n * p * sizeof(float), cudaMemcpyHostToDevice);
    cudaMemset(d_C, 0, m * p * sizeof(float));

    dim3 blockDim(16, 16);
    dim3 gridDim((p + 15) / 16, (m + 15) / 16);
    csr_kernel<<<gridDim, blockDim>>>(m, p, d_values, d_col_index, d_row_ptr, d_B, d_C);
    cudaDeviceSynchronize();

    cudaMemcpy(C_gpu, d_C, m * p * sizeof(float), cudaMemcpyDeviceToHost);

    standard_multiply(A_dense, B_dense, C_std, m, n, p);
    if (compare_matrices(C_gpu, C_std, m, p))
        printf("[OK] CUDA result matches the reference.\n");
    else
        printf("[FAIL] CUDA result does NOT match the reference.\n");

    cudaFree(d_values); cudaFree(d_col_index); cudaFree(d_row_ptr);
    cudaFree(d_B); cudaFree(d_C);
    free_matrix(A_dense, m);
    free_matrix(B_dense, n);
    free_matrix(C_std, m);
    free(B_flat); free(C_gpu);
    free_csr(A);
    return 0;
}
=======
// sparse_csr_cuda_optimized.cu
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <cuda_runtime.h>

#define EPSILON 1e-6

typedef struct {
    float *values;
    int *col_index;
    int *row_ptr;
    int rows, cols, nnz;
} CSRMatrix;

__global__ void csr_spmm_kernel(
    int rows, int p,
    const float *values,
    const int *col_index,
    const int *row_ptr,
    const float *B,
    float *C)
{
    int row = blockIdx.y * blockDim.y + threadIdx.y;
    int col = blockIdx.x * blockDim.x + threadIdx.x;

    if (row >= rows || col >= p) return;

    float acc = 0.0f;
    for (int idx = row_ptr[row]; idx < row_ptr[row + 1]; idx++) {
        int k = col_index[idx];
        acc += values[idx] * B[k * p + col];
    }

    C[row * p + col] = acc;
}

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

CSRMatrix* convert_to_csr(float **dense, int rows, int cols) {
    CSRMatrix *csr = (CSRMatrix*)malloc(sizeof(CSRMatrix));
    csr->rows = rows;
    csr->cols = cols;

    int nnz = 0;
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            if (fabs(dense[i][j]) > EPSILON)
                nnz++;

    csr->values = (float*)malloc(nnz * sizeof(float));
    csr->col_index = (int*)malloc(nnz * sizeof(int));
    csr->row_ptr = (int*)malloc((rows + 1) * sizeof(int));
    csr->nnz = nnz;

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

void free_csr(CSRMatrix *csr) {
    free(csr->values);
    free(csr->col_index);
    free(csr->row_ptr);
    free(csr);
}

int compare_matrices(float *A, float **B, int rows, int cols) {
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            if (fabs(A[i * cols + j] - B[i][j]) > EPSILON)
                return 0;
    return 1;
}

void standard_multiply(float **A, float **B, float **C, int m, int n, int p) {
    for (int i = 0; i < m; i++)
        for (int j = 0; j < p; j++)
            for (int k = 0; k < n; k++)
                C[i][j] += A[i][k] * B[k][j];
}

int main() {
    srand(time(NULL));
    int m = 8192, n = 8192, p = 8192, percentZeros = 70;

    float **A_dense = create_matrix(m, n, percentZeros);
    float **B_dense = create_matrix(n, p, percentZeros);
    CSRMatrix *A = convert_to_csr(A_dense, m, n);

    float *B_flat = (float*)malloc(n * p * sizeof(float));
    for (int i = 0; i < n; i++)
        for (int j = 0; j < p; j++)
            B_flat[i * p + j] = B_dense[i][j];

    float *C_gpu = (float*)calloc(m * p, sizeof(float));
    float **C_std = (float**)malloc(m * sizeof(float*));
    for (int i = 0; i < m; i++) C_std[i] = (float*)calloc(p, sizeof(float));

    float *d_values, *d_B, *d_C;
    int *d_col_index, *d_row_ptr;

    cudaMalloc(&d_values, A->nnz * sizeof(float));
    cudaMalloc(&d_col_index, A->nnz * sizeof(int));
    cudaMalloc(&d_row_ptr, (m + 1) * sizeof(int));
    cudaMalloc(&d_B, n * p * sizeof(float));
    cudaMalloc(&d_C, m * p * sizeof(float));

    cudaMemcpy(d_values, A->values, A->nnz * sizeof(float), cudaMemcpyHostToDevice);
    cudaMemcpy(d_col_index, A->col_index, A->nnz * sizeof(int), cudaMemcpyHostToDevice);
    cudaMemcpy(d_row_ptr, A->row_ptr, (m + 1) * sizeof(int), cudaMemcpyHostToDevice);
    cudaMemcpy(d_B, B_flat, n * p * sizeof(float), cudaMemcpyHostToDevice);
    cudaMemset(d_C, 0, m * p * sizeof(float));

    dim3 blockDim(16, 16);
    dim3 gridDim((p + 15) / 16, (m + 15) / 16);
    csr_spmm_kernel<<<gridDim, blockDim>>>(m, p, d_values, d_col_index, d_row_ptr, d_B, d_C);
    cudaDeviceSynchronize();

    cudaMemcpy(C_gpu, d_C, m * p * sizeof(float), cudaMemcpyDeviceToHost);

    standard_multiply(A_dense, B_dense, C_std, m, n, p);
    if (compare_matrices(C_gpu, C_std, m, p))
        printf("[OK] CUDA result matches the reference.\n");
    else
        printf("[FAIL] CUDA result does NOT match the reference.\n");

    cudaFree(d_values); cudaFree(d_col_index); cudaFree(d_row_ptr);
    cudaFree(d_B); cudaFree(d_C);
    free_matrix(A_dense, m);
    free_matrix(B_dense, n);
    free_matrix(C_std, m);
    free(B_flat); free(C_gpu);
    free_csr(A);
    return 0;
}
>>>>>>> 9d0fb27c93cb398ee196da3e1bf68b743261617c
