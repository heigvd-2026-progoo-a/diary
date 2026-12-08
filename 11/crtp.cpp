#include <array>
#include <cmath>

template<typename T, int N, typename C>
struct PointCRTP {
    std::array<T, N> coordinates{};

    T norm() const {
        T sum = 0;
        for (auto v : coordinates)
            sum += v * v;
        return std::sqrt(sum);
    }

    C operator+(const C& other) const {
        C result{};
        for (int i = 0; i < N; ++i)
            result.coordinates[i] = coordinates[i] + other.coordinates[i];
        return result;
    }
};

struct Point2D : PointCRTP<double, 2, Point2D> {
    double& x() { return coordinates[0]; }
    double& y() { return coordinates[1]; }
};

int main() {
    Point2D a{{{1.0, 2.0}}};
    Point2D b{{{3.0, 4.0}}};
    Point2D c = a + b;   // c est bien un Point2D, pas un PointCRTP
    double n = c.norm();
}