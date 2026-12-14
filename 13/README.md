# Semaine 13/16

- [x] Itérateurs
  - [x] Écrire son propre itérateur
  - [x] Catégories d'itérateurs
- [ ] Exceptions : écrire du code sûr
  - [ ] Exceptions dans un constructeur
  - [ ] Garanties d'exception et copy-and-swap
  - [ ] Spécificateur `noexcept`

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

## Exceptions : écrire du code sûr

La semaine 12 a présenté le mécanisme des exceptions : comment les lever, les attraper, et comment la pile se déroule en appelant les destructeurs. Savoir lever une exception ne suffit pourtant pas. Il faut encore que le code traversé par l'exception reste correct : aucune ressource ne doit fuir et les objets doivent rester utilisables. Trois points complètent donc ce chapitre : ce qui se passe quand un constructeur échoue, les garanties qu'une fonction peut offrir face aux exceptions, et le spécificateur `noexcept`.

### Exceptions dans un constructeur

Un constructeur n'a pas de valeur de retour. Lever une exception est donc la seule manière propre de signaler qu'un objet n'a pas pu être construit, par exemple parce qu'un fichier est introuvable ou qu'un paramètre est invalide. L'appelant ne récupère alors jamais d'objet à moitié initialisé.

La règle à retenir est la suivante : un objet dont le constructeur n'est pas allé jusqu'au bout n'est pas considéré comme construit, et son destructeur n'est donc pas appelé. En revanche, les membres et les classes de base déjà construits au moment de l'exception sont détruits normalement, dans l'ordre inverse de leur construction :

```cpp
struct Reservoir {
    Reservoir()  { std::cout << "Réservoir installé\n"; }
    ~Reservoir() { std::cout << "Réservoir retiré\n"; }
};

struct Broyeur {
    Broyeur() { throw std::runtime_error("broyeur en panne"); }
};

struct Machine {
    Reservoir reservoir;
    Broyeur broyeur;

    Machine()  { std::cout << "Machine prête\n"; }
    ~Machine() { std::cout << "Machine éteinte\n"; }
};

int main() {
    try {
        Machine machine;
    } catch (const std::exception& e) {
        std::cerr << "Erreur : " << e.what() << '\n';
    }
}
```

Le programme affiche :

```text
Réservoir installé
Réservoir retiré
Erreur : broyeur en panne
```

Le réservoir, déjà installé, est correctement retiré. Le corps du constructeur de `Machine` n'est en revanche jamais exécuté, et son destructeur non plus.

Cette règle a une conséquence directe sur la gestion de la mémoire. Considérons une classe qui alloue deux tableaux avec `new` :

```cpp
class Machine {
    int* eau;
    int* capsules;

  public:
    Machine() : eau{new int[100]}, capsules{new int[10]} {}
    ~Machine() { delete[] eau; delete[] capsules; }
};
```

Si le second `new` échoue et lève `std::bad_alloc`, le destructeur de `Machine` n'est pas appelé, et le premier tableau n'est jamais libéré. Un pointeur brut n'a pas de destructeur qui ferait le ménage à sa place. Il suffit de confier chaque ressource à un membre RAII pour que le problème disparaisse :

```cpp
class Machine {
    std::vector<int> eau;
    std::vector<int> capsules;

  public:
    Machine() : eau(100), capsules(10) {}
};
```

Si la construction de `capsules` échoue, `eau` est un membre déjà construit : son destructeur est appelé et la mémoire est libérée. La classe n'a même plus besoin d'écrire de destructeur. C'est l'argument le plus fort en faveur du RAII : une classe qui possède plusieurs ressources brutes ne peut pas être construite de manière sûre sans lui, alors qu'avec des membres RAII la sûreté est obtenue sans effort.

### Garanties d'exception

Lorsqu'une exception traverse une fonction, on veut savoir dans quel état elle laisse les objets qu'elle manipulait. On distingue trois niveaux de garantie, du plus faible au plus fort.

La garantie de base promet qu'aucune ressource ne fuit et que les objets restent dans un état valide : on peut encore les utiliser ou les détruire. Leur contenu a toutefois pu changer, et l'on ne sait pas forcément lequel. Tout code devrait offrir au moins cette garantie.

La garantie forte promet que l'opération est transactionnelle : soit elle réussit complètement, soit elle échoue et l'état du programme est exactement celui d'avant l'appel. C'est par exemple le cas de `std::vector::push_back` : si l'ajout échoue, le vecteur est inchangé.

La garantie de non-levée (*nothrow*) promet enfin qu'aucune exception ne sortira de la fonction. Les destructeurs, les fonctions d'échange (`swap`) et les opérations de déplacement devraient l'offrir, car les autres garanties reposent sur elles.

La documentation de la bibliothèque standard précise pour chaque fonction la garantie qu'elle offre. Pour comprendre comment les obtenir dans son propre code, prenons une classe qui gère un tampon alloué dynamiquement, avec un opérateur d'affectation écrit naïvement :

```cpp
class Tampon {
    std::size_t taille;
    int* donnees;

  public:
    explicit Tampon(std::size_t n) : taille{n}, donnees{new int[n]{}} {}

    Tampon(const Tampon& autre)
        : taille{autre.taille}, donnees{new int[autre.taille]} {
        std::copy(autre.donnees, autre.donnees + taille, donnees);
    }

    ~Tampon() { delete[] donnees; }

    Tampon& operator=(const Tampon& autre) {
        if (this != &autre) {
            delete[] donnees;
            donnees = new int[autre.taille]; // peut lever std::bad_alloc
            taille = autre.taille;
            std::copy(autre.donnees, autre.donnees + taille, donnees);
        }
        return *this;
    }
};
```

Si le `new` échoue, l'ancien tableau a déjà été libéré mais `donnees` pointe toujours dessus. Le destructeur appellera plus tard `delete[]` une seconde fois sur la même adresse. Cet opérateur n'offre donc même pas la garantie de base.

La solution classique s'appelle copy-and-swap. On commence par faire tout ce qui peut échouer, c'est-à-dire la copie, sans toucher à l'objet courant. On échange ensuite le contenu de la copie avec celui de l'objet, à l'aide d'opérations qui ne peuvent pas échouer :

```cpp
class Tampon {
    // ... attributs, constructeurs et destructeur inchangés

  public:
    void swap(Tampon& autre) noexcept {
        std::swap(taille, autre.taille);
        std::swap(donnees, autre.donnees);
    }

    Tampon& operator=(Tampon autre) { // copie faite au moment de l'appel
        swap(autre);
        return *this;
    } // autre est détruit et emporte l'ancien tableau
};
```

Le paramètre `autre` est passé par valeur : la copie est donc faite par le constructeur de copie avant même d'entrer dans l'opérateur. Si elle échoue, l'objet courant n'a pas été modifié. Si elle réussit, il ne reste qu'à échanger deux pointeurs et deux entiers, ce qui ne peut pas lever d'exception. À la sortie de l'opérateur, `autre` est détruit et libère l'ancien tableau. On obtient ainsi la garantie forte, le test d'auto-affectation devient inutile, et, si la classe définit un constructeur de déplacement, ce même opérateur sert aussi à l'affectation par déplacement.

### Le spécificateur `noexcept`

On a vu la semaine 12 que les destructeurs sont implicitement `noexcept`. On peut aussi ajouter ce spécificateur à n'importe quelle fonction pour déclarer qu'elle ne lève jamais d'exception :

```cpp
void swap(Tampon& autre) noexcept;
```

Le compilateur ne vérifie pas cette promesse. Si une exception tente malgré tout de sortir d'une fonction `noexcept`, le programme est interrompu par `std::terminate`, sans que la pile soit forcément déroulée. `noexcept` fait donc partie de l'interface de la fonction, au même titre que son type de retour : c'est un engagement envers l'appelant, qu'on ne peut plus retirer sans risquer de casser le code qui s'y fie.

Le mot-clé existe aussi sous forme d'opérateur. L'expression `noexcept(expr)` vaut `true` à la compilation si `expr` est déclarée comme ne levant pas d'exception, sans évaluer `expr`. La bibliothèque standard s'en sert pour choisir la stratégie la plus efficace qui reste sûre.

L'exemple le plus important est celui de `std::vector`. Lorsqu'il est plein et qu'on ajoute un élément, il alloue un nouveau tableau plus grand et doit y transférer les éléments existants. Déplacer serait plus rapide que copier, mais si un déplacement échouait au milieu du transfert, une partie des éléments aurait déjà quitté l'ancien tableau et `push_back` ne pourrait plus offrir la garantie forte. Le vecteur ne déplace donc ses éléments que si leur constructeur de déplacement est `noexcept`. Dans le cas contraire, il les copie :

```cpp
struct Capsule {
    Capsule() = default;
    Capsule(const Capsule&) { std::cout << "copie\n"; }
    Capsule(Capsule&&) { std::cout << "déplacement\n"; } // sans noexcept
};

int main() {
    std::vector<Capsule> v(2); // capacité de 2, déjà pleine
    v.push_back(Capsule{});
}
```

Ce programme affiche un déplacement pour le nouvel élément, puis deux copies pour transférer les anciens :

```text
déplacement
copie
copie
```

Il suffit d'ajouter `noexcept` au constructeur de déplacement pour obtenir trois déplacements. Un constructeur de déplacement oublié sans `noexcept` ne provoque aucune erreur de compilation, mais rend le programme silencieusement plus lent, puisque chaque agrandissement du vecteur copie tous ses éléments.

Il ne faut pas pour autant ajouter `noexcept` partout. On le réserve aux fonctions qui ne peuvent réellement pas échouer et dont la bibliothèque tire parti : constructeur et affectation par déplacement, `swap`, destructeurs. Les membres spéciaux générés par le compilateur (`= default`) sont d'ailleurs automatiquement `noexcept` lorsque ceux de tous les attributs le sont, ce qui est une raison de plus de s'en tenir à la règle du zéro.
