# Semaine 12/16

- [x] Itérateurs
  - [x] Écrire son propre itérateur
  - [x] Catégories d'itérateurs

## Itérateurs

Un itérateur est un objet qui désigne un élément d'une séquence et permet de passer à l'élément suivant. C'est une généralisation du pointeur : on le déréférence avec `*it` pour lire l'élément et on l'avance avec `++it`. Tous les conteneurs de la bibliothèque standard en fournissent, ce qui permet aux algorithmes (`std::find`, `std::sort`, `std::accumulate`, etc.) de fonctionner sur n'importe quel conteneur sans connaître sa structure interne.

Un conteneur expose deux itérateurs : `begin()` désigne le premier élément et `end()` la position située juste après le dernier. La séquence parcourue est donc l'intervalle semi-ouvert `[begin, end)`, et `end()` ne doit jamais être déréférencé. Une séquence vide se reconnaît au fait que `begin() == end()`.

La boucle `for` sur un intervalle (*range-based for*) n'est qu'une écriture simplifiée de ce parcours. Le compilateur transforme

```cpp
for (auto v : conteneur) {
    std::cout << v;
}
```

en l'équivalent suivant :

```cpp
{
    auto&& plage = conteneur;
    for (auto it = plage.begin(), fin = plage.end(); it != fin; ++it) {
        auto v = *it;
        std::cout << v;
    }
}
```

Il suffit donc qu'une classe fournisse `begin()` et `end()`, et que l'objet renvoyé supporte `!=`, `++` et `*`, pour qu'elle soit utilisable dans une boucle `for` sur un intervalle.

### Écrire son propre itérateur

Le fichier [iterator.cpp](iterator.cpp) définit une classe `LostNumbers` qui représente la suite 4, 8, 15, 16, 23, 42 et la rend parcourable :

```cpp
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
```

L'itérateur est une classe imbriquée dans `LostNumbers`, ce qui lui donne accès aux membres privés de celle-ci, dont la fonction `lost`. Il ne stocke qu'une position `n` et calcule l'élément correspondant à la demande. Un itérateur n'a donc pas besoin de pointer vers une donnée réellement stockée en mémoire : il pourrait tout aussi bien parcourir une suite calculée ou des lignes lues dans un fichier.

Plusieurs éléments sont nécessaires pour que cet itérateur soit reconnu par la bibliothèque standard. Les opérateurs `*` et `->` donnent accès à l'élément courant. Les deux formes de `++` avancent d'une position : la forme préfixe `++it` modifie l'itérateur et le renvoie, tandis que la forme postfixe `it++`, distinguée par son paramètre fictif `int`, renvoie une copie de l'ancienne position. L'opérateur `==` est généré automatiquement par `= default` (C++20) en comparant les attributs, et le compilateur en déduit `!=`. Enfin, les alias `value_type`, `difference_type` et `iterator_category` décrivent l'itérateur aux algorithmes génériques, qui les consultent pour savoir quel type d'élément ils manipulent et quelles opérations sont permises.

Le `static_assert` final vérifie à la compilation, grâce au concept C++20 `std::forward_iterator`, que la classe remplit toutes les exigences d'un itérateur vers l'avant. S'il manquait un opérateur ou un alias, la compilation échouerait avec un message explicite plutôt qu'avec une erreur obscure au fond d'un algorithme.

La classe offre aussi deux accès indexés, qui suivent la convention de `std::vector`. L'opérateur `[]` ne vérifie rien (ici l'indice est simplement ramené dans les bornes par le modulo), alors que `at()` contrôle l'indice et lève un `std::out_of_range` s'il est invalide. On retrouve ainsi les exceptions vues la semaine précédente :

```cpp
LostNumbers<int> ln;

for (auto v : ln) {
    std::cout << v << " ";       // 4 8 15 16 23 42
}

try {
    std::cout << ln.at(5) << " ";  // 42
    std::cout << ln.at(6) << " ";  // lève std::out_of_range
} catch (const std::out_of_range& e) {
    std::cout << "hors limites : " << e.what() << std::endl;
}
```

Comme toutes les méthodes sont `constexpr`, les valeurs peuvent même être vérifiées à la compilation, par exemple avec `static_assert(LostNumbers<int>{}[2] == 15)`.

### Catégories d'itérateurs

Tous les itérateurs n'offrent pas les mêmes opérations. Celui d'une liste chaînée ne peut pas sauter directement au dixième élément, alors que celui d'un `std::vector` le peut. La bibliothèque standard classe donc les itérateurs en catégories, chacune ajoutant des opérations à la précédente :

| Catégorie | Opérations ajoutées | Exemples |
| --- | --- | --- |
| Entrée (*input*) | lecture `*it`, `++it`, un seul passage | `std::istream_iterator` |
| Sortie (*output*) | écriture `*it = v`, `++it`, un seul passage | `std::ostream_iterator`, `std::back_inserter` |
| Vers l'avant (*forward*) | plusieurs passages possibles sur la même séquence | `std::forward_list`, `std::unordered_map` |
| Bidirectionnel (*bidirectional*) | retour en arrière `--it` | `std::list`, `std::map`, `std::set` |
| Accès aléatoire (*random access*) | `it + n`, `it - n`, `it[n]`, `<`, distance `it2 - it1` | `std::deque` |
| Contigu (*contiguous*, C++20) | éléments adjacents en mémoire | `std::vector`, `std::array`, `std::string` |

Chaque algorithme exige une catégorie minimale. `std::find` se contente d'un itérateur d'entrée, puisqu'il parcourt la séquence une seule fois du début à la fin. `std::sort` exige en revanche un accès aléatoire pour accéder directement à n'importe quel élément, c'est pourquoi on ne peut pas l'appliquer à une `std::list`, qui fournit à la place sa propre méthode `list::sort()`.

L'itérateur de `LostNumbers` appartient à la catégorie vers l'avant. Pour le rendre bidirectionnel, il suffirait d'ajouter les opérateurs `--`, et pour en faire un itérateur à accès aléatoire, d'ajouter l'arithmétique (`+=`, `-`, `[]`) et les comparaisons `<`, `>`.
