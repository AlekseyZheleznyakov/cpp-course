#pragma once

#include <cstddef>
#include <initializer_list>
#include <iosfwd>
#include <utility>
#include <vector>

class Matrix {
  public:
    using Index = std::pair<std::size_t, std::size_t>;

    Matrix() = default;
    Matrix(std::size_t rows, std::size_t cols, float value = 0.0f);
    Matrix(std::initializer_list<std::initializer_list<float>> values);
    Matrix(const Matrix&) = default;
    Matrix(Matrix&&) noexcept = default;
    Matrix& operator=(const Matrix&) = default;
    Matrix& operator=(Matrix&&) noexcept = default;
    ~Matrix() = default;

    [[nodiscard]] std::size_t rows() const noexcept;
    [[nodiscard]] std::size_t cols() const noexcept;
    [[nodiscard]] bool empty() const noexcept;

    float& operator[](Index index);
    const float& operator[](Index index) const;

    Matrix& operator+=(const Matrix& rhs);
    Matrix& operator-=(const Matrix& rhs);
    Matrix& operator*=(const Matrix& rhs);
    Matrix& operator/=(const Matrix& rhs);
    Matrix& operator+=(float value);
    Matrix& operator-=(float value);
    Matrix& operator*=(float value);
    Matrix& operator/=(float value);

    [[nodiscard]] Matrix operator!() const;
    [[nodiscard]] Matrix operator~() const; // no
    [[nodiscard]] Matrix operator^(int power) const;

    [[nodiscard]] static Matrix identity(std::size_t size);
    [[nodiscard]] static constexpr float epsilon() noexcept { return 1e-5f; }

    friend Matrix operator+(const Matrix& lhs, const Matrix& rhs);
    friend Matrix operator-(const Matrix& lhs, const Matrix& rhs);
    friend Matrix operator*(const Matrix& lhs, const Matrix& rhs);
    friend Matrix operator/(const Matrix& lhs, const Matrix& rhs);
    friend Matrix operator+(const Matrix& matrix, float value);
    friend Matrix operator+(float value, const Matrix& matrix);
    friend Matrix operator-(const Matrix& matrix, float value);
    friend Matrix operator-(float value, const Matrix& matrix);
    friend Matrix operator*(const Matrix& matrix, float value);
    friend Matrix operator*(float value, const Matrix& matrix);
    friend Matrix operator/(const Matrix& matrix, float value);
    friend bool operator==(const Matrix& lhs, const Matrix& rhs) noexcept;
    friend bool operator!=(const Matrix& lhs, const Matrix& rhs) noexcept;
    friend std::ostream& operator<<(std::ostream& os, const Matrix& matrix);
    friend std::istream& operator>>(std::istream& is, Matrix& matrix);

    [[nodiscard]] float trace() const;
    [[nodiscard]] float det() const;

  private:
    std::vector<float> data_;
    Index size;
};
