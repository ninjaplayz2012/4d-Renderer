#pragma once
#include <array>
#include <cstddef>
#include <ostream>
#include <type_traits>

#ifdef __CUDACC__
	#define HD __host__ __device__
#else
	#define HD
#endif

#ifdef __CUDA_ARCH__
	#define UNROLL _Pragma("unroll")
#else
	#define UNROLL
#endif

template <typename T, size_t C, size_t R>
class Matrix {
	public:
		HD Matrix() = default;
		
		HD Matrix(const T (&Columns)[C][R]) {
			UNROLL for (size_t c = 0; c < C; c++)
				UNROLL for (size_t r = 0; r < R; r++)
					Data[c][r] = Columns[c][r];
		}
		
		HD static Matrix FromRows(const T (&Rows)[R][C]) {
			Matrix Result;
			UNROLL for (size_t r = 0; r < R; r++)
				UNROLL for (size_t c = 0; c < C; c++)
					Result.Data[c][r] = Rows[r][c];
			return Result;
		}
		
		Matrix(const std::array<std::array<T, R>, C>& Columns) {
			for (size_t c = 0; c < C; c++)
				for (size_t r = 0; r < R; r++)
					Data[c][r] = Columns[c][r];
		}
		
		HD static Matrix Identity() {
			static_assert(C == R, "Identity requires a square matrix");
			Matrix Result;
			UNROLL for (size_t i = 0; i < C; i++) Result.Data[i][i] = T(1);
			return Result;
		}
		
		HD T& operator()(size_t Row, size_t Column) { return Data[Column][Row]; }
		HD const T& operator()(size_t Row, size_t Column) const { return Data[Column][Row]; }
		HD T (&operator[](size_t Column))[R] { return Data[Column]; }
		HD const T (&operator[](size_t Column) const)[R] { return Data[Column]; }
		
		HD T* Raw() { return &Data[0][0]; }
		HD const T* Raw() const { return &Data[0][0]; }
		
		HD Matrix operator+(const Matrix& Other) const {
			Matrix Result;
			UNROLL for (size_t c = 0; c < C; c++)
				UNROLL for (size_t r = 0; r < R; r++)
					Result.Data[c][r] = Data[c][r] + Other.Data[c][r];
			return Result;
		}
		
		HD Matrix operator-(const Matrix& Other) const {
			Matrix Result;
			UNROLL for (size_t c = 0; c < C; c++)
				UNROLL for (size_t r = 0; r < R; r++)
					Result.Data[c][r] = Data[c][r] - Other.Data[c][r];
			return Result;
		}
		
		template <size_t K>
		HD Matrix<T, K, R> operator*(const Matrix<T, K, C>& Other) const {
			Matrix<T, K, R> Result;
			UNROLL for (size_t j = 0; j < K; j++)
				UNROLL for (size_t k = 0; k < C; k++) {
					const T Value = Other[j][k];
					UNROLL for (size_t i = 0; i < R; i++)
						Result[j][i] += Data[k][i] * Value;
				}
			return Result;
		}
		
		HD Matrix operator*(const T Value) const {
			Matrix Result;
			UNROLL for (size_t c = 0; c < C; c++)
				UNROLL for (size_t r = 0; r < R; r++)
					Result.Data[c][r] = Data[c][r] * Value;
			return Result;
		}
		
		HD Matrix<T, R, C> Transposed() const {
			Matrix<T, R, C> Result;
			UNROLL for (size_t c = 0; c < C; c++)
				UNROLL for (size_t r = 0; r < R; r++)
					Result[r][c] = Data[c][r];
			return Result;
		}
		
		template <typename U, size_t Cols, size_t Rows>
		friend std::ostream& operator<<(std::ostream& os, const Matrix<U, Cols, Rows>& matrix);
		
	private:
		T Data[C][R] = {};
};

template <typename T, size_t N> using Vector = Matrix<T, 1, N>;
template <typename T, size_t C, size_t R>
std::ostream& operator<<(std::ostream& os, const Matrix<T, C, R>& matrix) {
	os << "{\n";
	for (size_t r = 0; r < R; r++) {
		os << "  {";
		for (size_t c = 0; c < C; c++) os << matrix.Data[c][r] << (c + 1 != C ? ", " : "");
		os << "}\n";
	}
	return os << "}";
}
