#include <istream>
#include <ostream>
#include <stdexcept>

#include "Matrix.h"

Matrix::Matrix(std::size_t rows, std::size_t cols, float value)
    : data_(rows * cols, value), size({rows, cols}) {}

Matrix::Matrix(std::initializer_list<std::initializer_list<float>> values) {
    std::size_t rows = values.size();
    std::size_t cols = 0;
    if (rows > 0)
        cols = values.begin()->size();
    size = {rows, cols};
    for (auto& row : values) {
        if (row.size() != cols)
            throw std::invalid_argument("Not enough values.");
        for (float num : row)
            data_.push_back(num);
    }
}

std::size_t Matrix::rows() const noexcept {
    return size.first;
}

std::size_t Matrix::cols() const noexcept {
    return size.second;
}

bool Matrix::empty() const noexcept {
    return data_.empty();
}

float& Matrix::operator[](Index index) {
    if (index.first >= size.first || index.second >= size.second)
        throw std::out_of_range("Matrix index is out of range.");
    return data_[index.first * size.second + index.second];
}

const float& Matrix::operator[](Index index) const {
    if (index.first >= size.first || index.second >= size.second)
        throw std::out_of_range("Matrix index is out of range.");
    return data_[index.first * size.second + index.second];
}

Matrix& Matrix::operator+=(const Matrix& rhs) {
    if (size != rhs.size)
        throw std::invalid_argument("Matrix sizes are incompatible.");
    for (std::size_t i = 0; i < data_.size(); i++)
        data_[i] += rhs.data_[i];

    return *this;
}

Matrix& Matrix::operator-=(const Matrix& rhs) {
    if (size != rhs.size)
        throw std::invalid_argument("Matrix sizes are incompatible.");
    for (std::size_t i = 0; i < data_.size(); i++)
        data_[i] -= rhs.data_[i];

    return *this;
}

Matrix& Matrix::operator*=(const Matrix& rhs) {
    if (size.second != rhs.size.first)
        throw std::invalid_argument("Matrix sizes are incompatible.");

    Matrix result(size.first, rhs.size.second, 0.0f);
    for (std::size_t i = 0; i < size.first; i++)
        for (std::size_t j = 0; j < rhs.size.second; j++) {
            float value = 0;
            for (std::size_t k = 0; k < size.second; k++)
                value += (*this)[{i, k}] * rhs[{k, j}];
            result[{i, j}] = value;
        }

    *this = std::move(result);
    return *this;
}

Matrix& Matrix::operator/=(const Matrix& rhs) {
    return *this *= ~rhs;
}

Matrix& Matrix::operator+=(float value) {
    for (std::size_t i = 0; i < data_.size(); i++)
        data_[i] += value;
    return *this;
}

Matrix& Matrix::operator-=(float value) {
    for (std::size_t i = 0; i < data_.size(); i++)
        data_[i] -= value;
    return *this;
}

Matrix& Matrix::operator*=(float value) {
    for (std::size_t i = 0; i < data_.size(); i++)
        data_[i] *= value;
    return *this;
}

Matrix& Matrix::operator/=(float value) {
    if (std::abs(value) < epsilon())
        throw std::invalid_argument("Can`t divide to zero.");
    for (std::size_t i = 0; i < data_.size(); i++)
        data_[i] /= value;
    return *this;
}

Matrix Matrix::operator!() const {
    Matrix result(size.second, size.first, 0.0f);
    for (std::size_t i = 0; i < size.first; i++)
        for (std::size_t j = 0; j < size.second; j++)
            result[{j, i}] = (*this)[{i, j}];
    return result;
}

Matrix Matrix::operator~() const {
    if (size.first != size.second)
        throw std::invalid_argument("Matrix size is incompatible.");

    Matrix matr = *this;
    std::size_t row_size = size.first;
    Matrix result = identity(row_size);
    for (std::size_t i = 0; i < row_size; i++) {
        std::size_t row_max = i;
        float max = std::abs(matr[{i, i}]);
        for (std::size_t j = i + 1; j < row_size; j++)
            if (std::abs(matr[{i, j}]) > max) {
                max = std::abs(matr[{i, j}]);
                row_max = j;
            }
        if (max < epsilon())
            throw std::runtime_error("Matrix is singular and cannot be inverted.");
        if (row_max != i)
            for (std::size_t j = 0; j < row_size; j++) {
                std::swap(matr[{i, j}], matr[{row_max, j}]);
                std::swap(result[{i, j}], result[{row_max, j}]);
            }

        float num = matr[{i, i}];
        for (std::size_t j = 0; j < row_size; j++) {
            matr[{i, j}] /= num;
            result[{i, j}] /= num;
        }

        for (std::size_t j = 0; j < row_size; j++)
            if (j != i) {
                float element = matr[{j, i}];
                for (std::size_t k = 0; k < row_size; k++) {
                    matr[{j, k}] -= element * matr[{i, k}];
                    result[{j, k}] -= element * result[{i, k}];
                }
            }
    }

    return result;
}

Matrix Matrix::operator^(int power) const {
    if (power < 0)
        throw std::invalid_argument("Invalid power.");
    if (size.first != size.second)
        throw std::invalid_argument("Matrix is not square.");

    Matrix result = identity(size.first);
    Matrix base = *this;
    if (power == 0)
        return result;

    while (power > 0) {
        if (power % 2)
            result *= base;
        base *= base;
        power /= 2;
    }
    return result;
}

Matrix Matrix::identity(std::size_t size) {
    Matrix result(size, size, 0.0f);
    for (std::size_t i = 0; i < size; i++)
        result[{i, i}] = 1.0f;
    return result;
}

Matrix operator+(const Matrix& lhs, const Matrix& rhs) {
    Matrix tmp = lhs;
    return tmp += rhs;
}

Matrix operator-(const Matrix& lhs, const Matrix& rhs) {
    Matrix tmp = lhs;
    return tmp -= rhs;
}

Matrix operator*(const Matrix& lhs, const Matrix& rhs) {
    Matrix tmp = lhs;
    return tmp *= rhs;
}

Matrix operator/(const Matrix& lhs, const Matrix& rhs) {
    Matrix tmp = lhs;
    return tmp /= rhs;
}

Matrix operator+(const Matrix& matrix, float value) {
    Matrix tmp = matrix;
    return tmp += value;
}

Matrix operator+(float value, const Matrix& matrix) {
    Matrix tmp = matrix;
    return tmp += value;
}

Matrix operator-(const Matrix& matrix, float value) {
    Matrix tmp = matrix;
    return tmp -= value;
}

Matrix operator-(float value, const Matrix& matrix) {
    Matrix tmp(matrix.rows(), matrix.cols(), value);
    return tmp -= matrix;
}

Matrix operator*(const Matrix& matrix, float value) {
    Matrix tmp = matrix;
    return tmp *= value;
}

Matrix operator*(float value, const Matrix& matrix) {
    Matrix tmp = matrix;
    return tmp *= value;
}

Matrix operator/(const Matrix& matrix, float value) {
    Matrix tmp = matrix;
    return tmp /= value;
}

bool operator==(const Matrix& lhs, const Matrix& rhs) noexcept {
    if (lhs.size != rhs.size)
        return false;
    for (std::size_t i = 0; i < lhs.data_.size(); i++)
        if (std::abs(lhs.data_[i] - rhs.data_[i]) > Matrix::epsilon())
            return false;
    return true;
}

bool operator!=(const Matrix& lhs, const Matrix& rhs) noexcept {
    return !(lhs == rhs);
}

std::ostream& operator<<(std::ostream& os, const Matrix& matrix) {
    os << matrix.size.first << " " << matrix.size.second << "\n";

    for (std::size_t i = 0; i < matrix.size.first; i++) {
        for (std::size_t j = 0; j < matrix.size.second - 1; j++)
            os << matrix[{i, j}] << " ";
        os << matrix[{i, matrix.size.second - 1}];
        if (i + 1 < matrix.size.first)
            os << "\n";
    }
    return os;
}

std::istream& operator>>(std::istream& is, Matrix& matrix) {
    std::size_t rows, cols;
    is >> rows >> cols;

    Matrix tmp(rows, cols, 0.0f);
    for (std::size_t i = 0; i < rows; i++)
        for (std::size_t j = 0; j < cols; j++)
            if (!(is >> tmp[{i, j}]))
                return is;

    matrix = std::move(tmp);
    return is;
}

float Matrix::trace() const {
    if (size.first != size.second)
        throw std::invalid_argument("Matrix must be square.");

    float result = 0.0f;
    for (std::size_t i = 0; i < size.first; i++)
        result += (*this)[{i, i}];
    return result;
}

float Matrix::det() const {
    if (size.first != size.second)
        throw std::invalid_argument("Matrix must be square.");

    Matrix matr = *this;
    std::size_t row_size = size.first;
    float result = 1.0f;
    for (std::size_t i = 0; i < row_size; i++) {
        std::size_t row_max = i;
        float max = std::abs(matr[{i, i}]);
        for (std::size_t j = i + 1; j < row_size; j++)
            if (std::abs(matr[{i, j}]) > max) {
                max = std::abs(matr[{i, j}]);
                row_max = j;
            }
        if (max < epsilon())
            return 0.0f;
        if (row_max != i) {
            for (std::size_t j = 0; j < row_size; j++)
                std::swap(matr[{i, j}], matr[{row_max, j}]);
            result *= -1.0f;
        }

        result *= matr[{i, i}];
        for (std::size_t j = i + 1; j < row_size; j++) {
            float tmp = matr[{j, i}] / matr[{i, i}];
            for (std::size_t k = i; k < row_size; k++)
                matr[{j, k}] -= tmp * matr[{i, k}];
        }
    }

    return result;
}
