#include <array>
#include <cstddef>
#include <iostream>
#include <iterator>
#include <stdexcept>

template <typename T>
class LostNumbers {
    static constexpr std::array<T, 6> numbers{4, 8, 15, 16, 23, 42};

    static constexpr const T& lost(unsigned n) { return numbers[n % 6]; }

  public:
    class iterator {
        unsigned n = 0;

      public:
        using iterator_concept  = std::forward_iterator_tag;
        using iterator_category = std::forward_iterator_tag;
        using value_type        = T;
        using difference_type   = std::ptrdiff_t;

        iterator() = default;
        constexpr explicit iterator(unsigned n) : n{n} {}

        constexpr const T& operator*()  const { return lost(n); }
        constexpr const T* operator->() const { return &lost(n); }

        constexpr iterator& operator++()    { ++n; return *this; }
        constexpr iterator  operator++(int) { auto tmp = *this; ++*this; return tmp; }

        bool operator==(const iterator&) const = default;
    };

    constexpr iterator begin() const { return iterator{0}; }
    constexpr iterator end()   const { return iterator{6}; }

    constexpr std::size_t size() const { return numbers.size(); }

    constexpr T operator[](unsigned n) const { return lost(n); }
    constexpr T at(unsigned n) const {
        if (n >= size()) throw std::out_of_range("LostNumbers::at");
        return (*this)[n];
    }
};

static_assert(std::forward_iterator<LostNumbers<int>::iterator>);

static_assert(LostNumbers<int>{}[0] == 4  && LostNumbers<int>{}[1] == 8  && LostNumbers<int>{}[2] == 15);
static_assert(LostNumbers<int>{}[3] == 16 && LostNumbers<int>{}[4] == 23 && LostNumbers<int>{}[5] == 42);
static_assert(LostNumbers<int>{}[6] == 4  && LostNumbers<int>{}[11] == 42);

int main() {
    LostNumbers<int> ln;

    // Indexation
    static_assert(ln[2] == 15);

    // Itérateur à la main
    {
        auto it = ln.begin();
        std::cout << *it++ << " ";
        std::cout << *it++ << " ";
        std::cout << *it++ << " ";
        std::cout << *it++ << " " << std::endl;
    }

    // Utilisation de ln.end
    {
        auto it = ln.begin();
        while (it != ln.end()) std::cout << *it++ << " ";
        std::cout << std::endl;
    }

    // Boucle for standard
    for (auto it = ln.begin(); it != ln.end(); it++) {
        std::cout << *it << " ";
    }
    std::cout << std::endl;

    // Syntaxe simplifiée
    for (auto v : ln) {
        std::cout << v << " ";
    }
    std::cout << std::endl;

    // Accès vérifié
    try {
        std::cout << ln.at(5) << " ";
        std::cout << ln.at(6) << " ";
    } catch (const std::out_of_range& e) {
        std::cout << "hors limites : " << e.what() << std::endl;
    }
}
