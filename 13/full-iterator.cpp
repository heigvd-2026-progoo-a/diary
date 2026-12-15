// Liste simplement chaînée compatible avec les itérateurs, les ranges et les vues.
// Compilation : g++ -std=c++20 -Wall -Wextra list_ranges.cpp   (ou -std=c++23)

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <ranges>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

template<typename T>
class List {
    struct Node {
        T     value;
        Node* next;
    };

    Node*       head_ = nullptr;
    Node*       tail_ = nullptr;   // permet push_back en O(1)
    std::size_t size_ = 0;         // fait de List un sized_range

    // Itérateur unique, paramétré par sa constance, pour éviter de l'écrire deux fois.
    template<bool Const>
    class basic_iterator {
        using node_ptr = std::conditional_t<Const, const Node*, Node*>;
        node_ptr n_ = nullptr;

        friend class List;
        friend class basic_iterator<!Const>;   // accès à n_ pour la conversion

    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type        = T;   // jamais const, même pour const_iterator
        using difference_type   = std::ptrdiff_t;
        using pointer           = std::conditional_t<Const, const T*, T*>;
        using reference         = std::conditional_t<Const, const T&, T&>;

        basic_iterator() = default;
        explicit basic_iterator(node_ptr n) : n_(n) {}

        // Conversion implicite iterator -> const_iterator (pas l'inverse).
        template<bool C = Const>
            requires C
        basic_iterator(const basic_iterator<false>& other) : n_(other.n_) {}

        reference operator*()  const { return n_->value; }
        pointer   operator->() const { return &n_->value; }

        basic_iterator& operator++() { n_ = n_->next; return *this; }
        basic_iterator  operator++(int) { basic_iterator tmp = *this; ++*this; return tmp; }

        // En C++20, != est déduit automatiquement de ==.
        friend bool operator==(const basic_iterator&, const basic_iterator&) = default;
    };

public:
    using value_type      = T;
    using size_type       = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference       = T&;
    using const_reference = const T&;
    using iterator        = basic_iterator<false>;
    using const_iterator  = basic_iterator<true>;

    // Construction et destruction (règle des cinq)
    List() = default;

    List(std::initializer_list<T> init) {
        for (const T& v : init) push_back(v);
    }

    List(const List& other) {
        for (const T& v : other) push_back(v);
    }

    List(List&& other) noexcept
        : head_(std::exchange(other.head_, nullptr)),
          tail_(std::exchange(other.tail_, nullptr)),
          size_(std::exchange(other.size_, 0)) {}

    // Copy-and-swap : sert à la fois d'affectation par copie et par déplacement.
    List& operator=(List other) noexcept {
        swap(other);
        return *this;
    }

    ~List() { clear(); }

    void swap(List& other) noexcept {
        std::swap(head_, other.head_);
        std::swap(tail_, other.tail_);
        std::swap(size_, other.size_);
    }

    // Modificateurs
    void push_front(T v) {
        head_ = new Node{std::move(v), head_};
        if (!tail_) tail_ = head_;
        ++size_;
    }

    void push_back(T v) {
        Node* n = new Node{std::move(v), nullptr};
        if (tail_) tail_->next = n; else head_ = n;
        tail_ = n;
        ++size_;
    }

    void clear() noexcept {
        while (head_) {
            Node* next = head_->next;
            delete head_;
            head_ = next;
        }
        tail_ = nullptr;
        size_ = 0;
    }

    // Capacité
    size_type size()  const noexcept { return size_; }
    bool      empty() const noexcept { return size_ == 0; }

    // Itérateurs
    iterator       begin()        { return iterator(head_); }
    iterator       end()          { return iterator(nullptr); }
    const_iterator begin()  const { return const_iterator(head_); }
    const_iterator end()    const { return const_iterator(nullptr); }
    const_iterator cbegin() const { return begin(); }
    const_iterator cend()   const { return end(); }
};

// Vérifications à la compilation
static_assert(std::forward_iterator<List<int>::iterator>);
static_assert(std::forward_iterator<List<int>::const_iterator>);
static_assert(std::ranges::forward_range<List<int>>);
static_assert(std::ranges::forward_range<const List<int>>);
static_assert(std::ranges::sized_range<List<int>>);
static_assert(std::ranges::common_range<List<int>>);   // begin et end de même type
static_assert(std::is_convertible_v<List<int>::iterator, List<int>::const_iterator>);
static_assert(!std::is_convertible_v<List<int>::const_iterator, List<int>::iterator>);

// Une fonction qui ne reçoit qu'une référence constante
int somme_des_pairs(const List<int>& l) {
    int total = 0;
    for (int x : l | std::views::filter([](int v) { return v % 2 == 0; }))
        total += x;
    return total;
}

// Fabrique un temporaire, pour montrer owning_view
List<std::string> fabriquer_noms() {
    return {"Alice", "Bob", "Chloé", "David", "Emma"};
}

template<std::ranges::input_range R>
void afficher(const char* titre, R&& r) {
    std::cout << titre << " :";
    for (auto&& x : r) std::cout << ' ' << x;
    std::cout << '\n';
}

int main() {
    List<int> l;
    for (int i = 1; i <= 10; ++i) l.push_back(i);   // 1 2 3 ... 10
    l.push_front(0);                                // 0 1 2 ... 10

    // 1. Boucle range-for classique
    afficher("Liste", l);

    // 2. Pipeline de vues paresseuses
    auto carres_pairs = l | std::views::filter([](int x) { return x % 2 == 0; })
                          | std::views::transform([](int x) { return x * x; })
                          | std::views::take(3);
    afficher("Trois premiers carrés pairs", carres_pairs);

    // 3. Algorithmes de std::ranges
    auto it = std::ranges::find(l, 4);
    if (it != l.end()) std::cout << "Trouvé : " << *it << '\n';

    std::cout << "Max : " << std::ranges::max(l)
              << ", taille : " << std::ranges::size(l)          // O(1) grâce à size()
              << ", nb > 5 : " << std::ranges::count_if(l, [](int x) { return x > 5; })
              << '\n';

    // 4. Modification à travers une vue (itérateur non const)
    for (int& x : l | std::views::drop(8)) x *= 100;
    afficher("Après drop(8) et x100", l);

    // 5. Accès par référence constante
    const List<int>& cl = l;
    std::cout << "Somme des pairs (const) : " << somme_des_pairs(cl) << '\n';
    List<int>::const_iterator cit = l.begin();          // conversion iterator -> const_iterator
    std::cout << "Premier élément via const_iterator : " << *cit << '\n';

    // 6. Projection : chercher par membre
    struct Personne { std::string nom; int age; };
    List<Personne> gens{{"Alice", 34}, {"Bob", 27}, {"Chloé", 41}};
    auto doyen = std::ranges::max_element(gens, {}, &Personne::age);
    std::cout << "Doyen : " << doyen->nom << " (" << doyen->age << " ans)\n";

    // 7. Temporaire dans un pipeline : il est déplacé dans une owning_view
    auto longs = fabriquer_noms()
               | std::views::filter([](const std::string& s) { return s.size() > 3; });
    afficher("Noms de plus de 3 lettres", longs);

    // 8. Séquence infinie combinée avec la liste
    auto indices = std::views::iota(100)
                 | std::views::take(std::ranges::size(l));
    afficher("Indices générés", indices);

    // 9. Copier le résultat d'un pipeline dans un vector
    std::vector<int> v;
    std::ranges::copy(l | std::views::take(4), std::back_inserter(v));
    afficher("Copie dans un vector", v);

#if defined(__cpp_lib_ranges_to_container)
    // C++23 (GCC 14+, Clang 17+) : matérialisation directe
    auto v2 = l | std::views::take(4) | std::ranges::to<std::vector>();
    afficher("ranges::to", v2);
#endif

#if defined(__cpp_lib_ranges_enumerate)
    // C++23 : énumération avec indice
    std::cout << "Enumerate :";
    for (auto [i, x] : std::views::enumerate(l) | std::views::take(3))
        std::cout << ' ' << i << ':' << x;
    std::cout << '\n';
#endif

    // Ce qui ne compile PAS, car l'itérateur n'est que forward :
    //   l | std::views::reverse;   // exige bidirectional_range
    //   std::ranges::sort(l);      // exige random_access_range
}
