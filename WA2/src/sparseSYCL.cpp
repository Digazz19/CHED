#include <CL/sycl.hpp>
#include <iostream>
#include <vector>
#include <cmath>
#include <chrono>

#define EPSILON 1e-6

struct CSRMatrix {
    std::vector<float> values;
    std::vector<int> col_index;
    std::vector<int> row_ptr;
    int rows, cols, nnz;
};

float** create_matrix(int rows, int cols, int percentZeros) {
    float **matrix = new float*[rows];
    for (int i = 0; i < rows; i++) {
        matrix[i] = new float[cols];
        for (int j = 0; j < cols; j++) {
            if ((rand() % 100) < percentZeros)
                matrix[i][j] = 0.0f;
            else
                matrix[i][j] = static_cast<float>((rand() % 10) + 1);
        }
    }
    return matrix;
}

void free_matrix(float **matrix, int rows) {
    for (int i = 0; i < rows; i++) delete[] matrix[i];
    delete[] matrix;
}

CSRMatrix convert_to_csr(float **dense, int rows, int cols) {
    CSRMatrix csr;
    csr.rows = rows;
    csr.cols = cols;
    csr.row_ptr.push_back(0);

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            if (fabs(dense[i][j]) > EPSILON) {
                csr.values.push_back(dense[i][j]);
                csr.col_index.push_back(j);
            }
        }
        csr.row_ptr.push_back(static_cast<int>(csr.values.size()));
    }
    csr.nnz = static_cast<int>(csr.values.size());
    return csr;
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

void csr_sycl(
    sycl::queue& q,
    int row_start, int row_end, int p,
    float* values,
    int* col_index,
    int* row_ptr,
    float* B,
    float* C)
{
    int rows = row_end - row_start;
    q.submit([&](sycl::handler& h) {
        h.parallel_for(sycl::range<2>(rows, p), [=](sycl::id<2> idx) {
            int row = row_start + idx[0];
            int col = idx[1];
            if (row < row_end) {
                float acc = 0.0f;
                for (int i = row_ptr[row]; i < row_ptr[row + 1]; ++i) {
                    int k = col_index[i];
                    acc += values[i] * B[k * p + col];
                }
                C[row * p + col] = acc;
            }
        });
    });
}

int main() {
    srand(time(NULL));
    int m = 8192, n = 8192, p = 8192, percentZeros = 70;

    float **A_dense = create_matrix(m, n, percentZeros);
    float **B_dense = create_matrix(n, p, percentZeros);
    CSRMatrix A = convert_to_csr(A_dense, m, n);

    std::vector<float> B_flat(n * p);
    for (int i = 0; i < n; i++)
        for (int j = 0; j < p; j++)
            B_flat[i * p + j] = B_dense[i][j];

    std::vector<float> C_gpu(m * p, 0.0f);
    float **C_std = new float*[m];
    for (int i = 0; i < m; i++) C_std[i] = new float[p]{};

    sycl::default_selector selector;
    sycl::queue cpu_q(sycl::cpu_selector_v);
    sycl::queue gpu_q(sycl::gpu_selector_v);

    float* d_values = sycl::malloc_shared<float>(A.nnz, selector);
    int* d_col_index = sycl::malloc_shared<int>(A.nnz, selector);
    int* d_row_ptr = sycl::malloc_shared<int>(m + 1, selector);
    float* d_B = sycl::malloc_shared<float>(n * p, selector);
    float* d_C = sycl::malloc_shared<float>(m * p, selector);

    std::memcpy(d_values, A.values.data(), A.nnz * sizeof(float));
    std::memcpy(d_col_index, A.col_index.data(), A.nnz * sizeof(int));
    std::memcpy(d_row_ptr, A.row_ptr.data(), (m + 1) * sizeof(int));
    std::memcpy(d_B, B_flat.data(), n * p * sizeof(float));
    std::memset(d_C, 0, m * p * sizeof(float));

    int split_row = (m*25) / 100;

    auto start = std::chrono::high_resolution_clock::now();

    csr_sycl(cpu_q, 0, split_row, p, d_values, d_col_index, d_row_ptr, d_B, d_C);
    csr_sycl(gpu_q, split_row, m, p, d_values, d_col_index, d_row_ptr, d_B, d_C);

    cpu_q.wait();
    gpu_q.wait();

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diff = end - start;
    std::cout << "CPU+GPU SYCL execution time: " << diff.count() << " s\n";

    std::memcpy(C_gpu.data(), d_C, m * p * sizeof(float));

    standard_multiply(A_dense, B_dense, C_std, m, n, p);
    if (compare_matrices(C_gpu.data(), C_std, m, p))
        std::cout << "[OK] SYCL hybrid result matches the reference." << std::endl;
    else
        std::cout << "[FAIL] SYCL hybrid result does NOT match the reference." << std::endl;

    free_matrix(A_dense, m);
    free_matrix(B_dense, n);
    for (int i = 0; i < m; i++) delete[] C_std[i];
    delete[] C_std;

    sycl::context ctx = cpu_q.get_context();  // ou usa gpu_q.get_context()
    sycl::free(d_values, ctx);
    sycl::free(d_col_index, ctx);
    sycl::free(d_row_ptr, ctx);
    sycl::free(d_B, ctx);
    sycl::free(d_C, ctx);

    return 0;
}
