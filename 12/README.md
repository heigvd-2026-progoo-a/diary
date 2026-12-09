# Semaine 12/16

- [x] CRTP
  - [x] Polymorphisme statique
  - [x] Exercice : les animaux qui parlent
- [x] Exceptions
  - [x] Codes d'erreur en C
  - [x] `setjmp` et `longjmp`
  - [x] `try`, `catch`, `throw`
  - [x] Déroulement de la pile et RAII
  - [x] Hiérarchie `std::exception`
- [x] Itérateurs
  - [x] Écrire son propre itérateur
  - [x] Catégories d'itérateurs

## CRTP

Le CRTP (*Curiously Recurring Template Pattern*) est un idiome de programmation C++ qui consiste à faire hériter une classe d'un template instancié avec elle-même :

```cpp
template <typename Derived>
class Base { /* ... */ };

class Derivee : public Base<Derivee> { /* ... */ };
```

Cette écriture paraît circulaire au premier abord, d'où le « curiously » du nom. Elle est pourtant valide : au moment où l'on écrit `Base<Derivee>`, le compilateur sait déjà que `Derivee` est une classe, même s'il ne connaît pas encore son contenu. La classe de base connaît ainsi le type exact de la classe dérivée au moment de la compilation. Elle peut donc renvoyer des objets de ce type ou appeler ses méthodes, sans recourir à des méthodes virtuelles. On parle de polymorphisme statique, par opposition au polymorphisme dynamique vu avec `virtual`.

### Renvoyer le bon type

Le fichier [crtp.cpp](crtp.cpp) illustre un premier usage. On souhaite écrire une seule fois le code commun à tous les points (norme, addition) et l'utiliser pour des points 2D, 3D, etc.

```cpp
template <typename T, int N, typename C>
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
```

Avec un héritage classique, `operator+` serait déclaré dans la classe de base et ne pourrait renvoyer qu'un objet de la classe de base. Le résultat de `a + b` perdrait alors les méthodes `x()` et `y()` propres à `Point2D`. Grâce au troisième paramètre `C`, la classe de base sait qu'elle doit fabriquer un `Point2D`, et l'addition renvoie le bon type.

Les triples accolades de `Point2D a{{{1.0, 2.0}}}` s'expliquent par l'imbrication des agrégats : la première paire initialise `Point2D`, la deuxième sa classe de base `PointCRTP` et la troisième le `std::array`.

### Appeler les méthodes de la classe dérivée

Le second usage, le plus courant, consiste à appeler depuis la classe de base une méthode définie dans la classe dérivée. Puisque la base connaît `Derived`, il suffit de convertir `*this` avec un `static_cast` :

```cpp
template <typename Derived>
class Base {
public:
    void interface() {
        static_cast<Derived&>(*this).implementation();
    }
};
```

Ce `static_cast` est sûr, car par construction l'objet est bel et bien un `Derived`. L'appel est résolu à la compilation et peut même être intégré directement (*inlining*) par le compilateur, ce qui est impossible avec un appel virtuel.

Ce patron est largement utilisé dans les bibliothèques C++ qui cherchent la performance, comme Eigen (calcul matriciel) ou Boost. La bibliothèque standard l'utilise aussi, par exemple avec `std::enable_shared_from_this<T>`.

## Exercice CRTP : les animaux qui parlent (10 min)

On reprend l'exemple classique des animaux, mais sans aucune méthode virtuelle : `Chien` hérite de `Animal<Chien>`.

### Code fourni

```cpp
#include <iostream>
#include <string>

template <typename Derived>
class Animal {
public:
    void parler() const {
        std::cout << static_cast<const Derived&>(*this).nom() << " dit : "
                  << static_cast<const Derived&>(*this).cri() << '\n';
    }
};

class Chien : public Animal<Chien> {
public:
    std::string nom() const { return "Le chien"; }
    std::string cri() const { return "Wouf"; }
};

int main() {
    Chien c;
    c.parler();
}
```

### Questions

1. (2 min) Qu'affiche ce programme ? Dans `parler()`, que vaut `Derived` lorsqu'on l'appelle sur `c` ?
2. (3 min) Ajoutez une classe `Chat` qui affiche « Le chat dit : Miaou ». Vous ne devez pas modifier `Animal`.
3. (2 min) Supprimez la méthode `cri()` de `Chat` et recompilez. Que se passe-t-il, et à quel moment l'erreur apparaît-elle : à la compilation ou à l'exécution ?
4. (3 min) Écrivez une fonction libre `faireParler` qui accepte n'importe quel animal et appelle `parler()`. Indice : sa signature commence par `template <typename T>`.

Question bonus pour la discussion : `Animal` ne contient aucune méthode `virtual`. Pourquoi peut-on tout de même appeler la « bonne » méthode `cri()` ? Peut-on ranger un `Chien` et un `Chat` dans un même `std::vector<Animal*>` ?

### Corrigé

1. Le programme affiche `Le chien dit : Wouf`. `Derived` vaut `Chien`, donc le `static_cast` convertit `*this` en `const Chien&`.
2. La classe à ajouter :
   ```cpp
   class Chat : public Animal<Chat> {
   public:
       std::string nom() const { return "Le chat"; }
       std::string cri() const { return "Miaou"; }
   };
   ```
3. On obtient une erreur à la compilation, du type « no member named 'cri' in 'Chat' ». Elle ne survient que si `parler()` est effectivement appelée sur un `Chat`, car le compilateur n'instancie une méthode de template que si elle est utilisée.
4. La fonction libre :
   ```cpp
   template <typename T>
   void faireParler(const Animal<T>& a) { a.parler(); }
   ```

Bonus : la résolution se fait à la compilation (polymorphisme statique). Il n'y a donc ni vtable ni coût d'appel indirect. En revanche, `Animal<Chien>` et `Animal<Chat>` sont deux types totalement distincts, sans base commune. On ne peut donc pas les ranger dans un même conteneur, et c'est le prix à payer par rapport à `virtual`.

### Avantages et limites du CRTP

Le CRTP supprime le coût du polymorphisme dynamique. Comme il n'y a pas de méthode virtuelle, les objets ne portent pas de pointeur vers une vtable, et chaque appel est résolu à la compilation au lieu de passer par une indirection. Le compilateur peut ainsi intégrer les appels et optimiser l'ensemble, ce qui rend l'idiome intéressant dans un contexte embarqué ou temps réel.

En contrepartie, on perd ce qui fait la force de `virtual`. Les classes `Animal<Chien>` et `Animal<Chat>` n'ont aucun ancêtre commun, de sorte qu'on ne peut pas choisir à l'exécution quel animal faire parler ni les stocker ensemble dans un conteneur. Par ailleurs, le contrat imposé aux classes dérivées reste implicite : rien dans `Animal` n'indique qu'il faut fournir `nom()` et `cri()`, et l'oubli d'une méthode se traduit par un message d'erreur de template parfois difficile à lire. Enfin, chaque instanciation génère son propre code, ce qui peut augmenter la taille de l'exécutable.

## Exceptions

### Codes d'erreur en C

Une bonne manière de comprendre les exceptions est de faire un retour au C. En C, lorsqu'une erreur survient, une fonction retourne généralement un code d'erreur et laisse l'appelant décider quoi en faire. Prenons une machine à café :

```c
int remplir_reservoir(void) {
    if (pas_d_eau()) {
        return -1; // code d'erreur
    }
    return 0; // succès
}

int mettre_capsule(void) {
    if (pas_de_capsule()) {
        return -2; // code d'erreur
    }
    return 0; // succès
}

int faire_cafe(void) {
    int erreur;
    if ((erreur = remplir_reservoir()) != 0) {
        return erreur; // on propage l'erreur
    }
    if ((erreur = mettre_capsule()) != 0) {
        return erreur; // on propage l'erreur
    }
    printf("Voici votre café.\n");
    return 0; // succès
}

int main(void) {
    if (faire_cafe() != 0) {
        fprintf(stderr, "Erreur : impossible de faire le café.\n");
        return 1;
    }
    return 0;
}
```

Chaque fonction utilise sa valeur de retour pour signaler une erreur, et chaque niveau de la pile d'appels doit vérifier cette valeur puis la propager vers le haut. La fonction `faire_cafe` ne sait rien faire d'une erreur de capsule, elle se contente de la transmettre, et pourtant la moitié de son code y est consacrée. Dans un programme réel, avec des dizaines de niveaux d'appel, cette discipline devient fastidieuse et il suffit d'un seul oubli pour qu'une erreur passe inaperçue. De plus, la valeur de retour est monopolisée par l'erreur : une fonction qui calcule un résultat doit le renvoyer par un pointeur passé en paramètre.

### `setjmp` et `longjmp`

L'idéal serait de disposer d'un « super `goto` » permettant de remonter directement de l'endroit où l'erreur survient jusqu'à l'endroit où l'on sait la traiter. Le `goto` du C ne permet de sauter qu'à l'intérieur d'une même fonction, mais la bibliothèque standard fournit, dans `<setjmp.h>`, le couple `setjmp`/`longjmp` qui permet de sauter d'une fonction à une autre.

La difficulté d'un tel saut est la pile d'appels. Chaque fonction appelée y dépose ses variables locales, son adresse de retour et une partie des registres. Lorsqu'on remonte de plusieurs fonctions d'un coup, il faut remettre le pointeur de pile et les registres dans l'état exact où ils étaient au point d'arrivée, faute de quoi le programme plante.

Le principe est le suivant. On place un point de retour avec `setjmp(env)`, qui enregistre dans la structure opaque `env` (de type `jmp_buf`) le contexte d'exécution courant : le pointeur de pile, le compteur de programme et quelques registres. Il ne copie pas le contenu de la pile, seulement de quoi y revenir. Ce premier appel retourne `0`. Plus tard, depuis n'importe quelle fonction appelée entre-temps, `longjmp(env, valeur)` restaure ce contexte. L'exécution reprend alors comme si `setjmp` retournait une seconde fois, mais en renvoyant cette fois `valeur`. On sait ainsi qu'on revient d'un saut, et pour quelle raison.

Voici l'exemple du café avec `setjmp`/`longjmp` :

```c
#include <setjmp.h>
#include <stdio.h>

#define ERR_EAU     1
#define ERR_CAPSULE 2

static jmp_buf point_de_retour;

void remplir_reservoir(void) {
    if (pas_d_eau()) longjmp(point_de_retour, ERR_EAU);
}

void mettre_capsule(void) {
    if (pas_de_capsule()) longjmp(point_de_retour, ERR_CAPSULE);
}

void faire_cafe(void) {
    remplir_reservoir();
    mettre_capsule();
    printf("Voici votre café.\n");
}

int main(void) {
    switch (setjmp(point_de_retour)) {
    case 0:            // premier passage : on travaille normalement
        faire_cafe();
        break;
    case ERR_EAU:      // retour depuis un longjmp(..., ERR_EAU)
        fprintf(stderr, "Erreur : le réservoir est vide.\n");
        return 1;
    case ERR_CAPSULE:  // retour depuis un longjmp(..., ERR_CAPSULE)
        fprintf(stderr, "Erreur : plus de capsule.\n");
        return 1;
    }
    return 0;
}
```

Les fonctions intermédiaires sont redevenues simples : `faire_cafe` ne contient plus aucune vérification, car l'erreur saute directement par-dessus elle jusqu'au `switch` de `main`.

Ce mécanisme impose toutefois quelques règles. La fonction qui a appelé `setjmp` doit être encore active au moment du `longjmp`, puisqu'on ne peut revenir que vers le haut de la pile. Les variables locales modifiées entre `setjmp` et `longjmp` ont une valeur indéterminée après le saut, sauf si elles sont déclarées `volatile`. Enfin, `setjmp` ne peut apparaître que dans certaines expressions simples (condition d'un `if` ou d'un `switch`, comparaison avec une constante), ce qui explique l'usage du `switch` ci-dessus plutôt que d'un `int code = setjmp(...)`.

### Imiter `try`/`catch` en C

En Python, et dans bien d'autres langages, un mécanisme analogue est intégré au langage sous le nom d'exceptions. Il repose sur les mots-clés `try`, `except` ou `catch`, et `raise` ou `throw`. On peut imiter cette syntaxe en C avec quelques macros, comme dans [longjump.c](longjump.c) :

```c
#include <setjmp.h>
#include <stdio.h>

static jmp_buf env;

#define TRY          switch (setjmp(env)) { case 0:
#define CATCH(e)     break; case (e):
#define CATCH_ALL    break; default:
#define THROW(e)     longjmp(env, (e))
#define END_TRY      }

#define ERR_DIV_ZERO 1
#define ERR_NEGATIVE 2

int division(int a, int b) {
    if (b == 0) THROW(ERR_DIV_ZERO);
    if (b < 0)  THROW(ERR_NEGATIVE);
    return a / b;
}

int main(void) {
    TRY {
        printf("%d\n", division(10, 0));
        printf("Jamais exécuté\n");
    } CATCH(ERR_DIV_ZERO) {
        printf("Erreur : division par zéro\n");
    } CATCH(ERR_NEGATIVE) {
        printf("Erreur : nombre négatif\n");
    } CATCH_ALL {
        printf("Erreur inconnue\n");
    } END_TRY;

    printf("Fin du programme\n");
    return 0;
}
```

Une fois les macros développées, on retrouve exactement le `switch` de l'exemple précédent. Ce bricolage reste cependant limité : il n'existe qu'un seul `env` global, on ne peut donc pas imbriquer deux blocs `TRY`, et l'erreur n'est qu'un entier qui ne transporte aucune information sur ce qui s'est passé.

### Les exceptions en C++

C++ intègre ce mécanisme directement dans le langage. Voici à nouveau la machine à café :

```cpp
#include <iostream>
#include <stdexcept>

void remplir_reservoir() {
    if (pas_d_eau()) throw std::runtime_error("le réservoir est vide");
}

void mettre_capsule() {
    if (pas_de_capsule()) throw std::runtime_error("plus de capsule");
}

void faire_cafe() {
    remplir_reservoir();
    mettre_capsule();
    std::cout << "Voici votre café.\n";
}

int main() {
    try {
        faire_cafe();
    } catch (const std::exception& e) {
        std::cerr << "Erreur : " << e.what() << '\n';
        return 1;
    }
}
```

Le bloc `try` contient le code susceptible de lever une exception. L'instruction `throw` lève une exception, c'est-à-dire un objet de n'importe quel type, ici un `std::runtime_error` qui transporte un message. Le flux d'exécution quitte alors immédiatement la fonction courante et remonte la pile d'appels jusqu'au premier bloc `try` dont un `catch` accepte ce type. Si aucune exception n'est levée, les blocs `catch` sont ignorés et l'exécution continue après eux. Si au contraire aucun `catch` ne correspond jusqu'à `main`, le programme s'arrête en appelant `std::terminate`.

Contrairement aux codes d'erreur, l'exception ne peut pas être ignorée par oubli, et elle transporte un objet complet plutôt qu'un simple entier. Les fonctions intermédiaires comme `faire_cafe` n'ont rien à écrire pour la laisser passer.

### Plusieurs blocs `catch`

L'association à un bloc `catch` se fait par le type de l'exception. On peut écrire plusieurs blocs `catch` à la suite, et le premier dont le type correspond est choisi. Un `catch` d'une classe de base attrape aussi toutes ses classes dérivées, il faut donc placer les types les plus spécifiques en premier :

```cpp
try {
    faire_cafe();
} catch (const std::out_of_range& e) {      // le plus spécifique d'abord
    std::cerr << "Indice invalide : " << e.what() << '\n';
} catch (const std::exception& e) {         // toutes les exceptions standard
    std::cerr << "Erreur : " << e.what() << '\n';
} catch (...) {                             // n'importe quoi d'autre
    std::cerr << "Erreur inconnue\n";
}
```

On attrape les exceptions par référence constante. Attraper par valeur provoquerait une copie et surtout un découpage (*slicing*) : un `std::out_of_range` attrapé comme `std::exception` par valeur perdrait sa partie dérivée, et `what()` ne renverrait plus le bon message.

Dans un bloc `catch`, l'instruction `throw;` sans argument relance l'exception en cours vers le niveau supérieur. C'est utile lorsqu'on veut journaliser une erreur sans la traiter complètement.

### Déroulement de la pile et RAII

La grande différence avec `longjmp` concerne les objets locaux. Lorsqu'une exception remonte la pile, C++ appelle le destructeur de chaque objet local des fonctions qu'elle traverse. On parle de déroulement de la pile (*stack unwinding*) :

```cpp
struct Tasse {
    Tasse()  { std::cout << "Tasse sortie du placard\n"; }
    ~Tasse() { std::cout << "Tasse rangée\n"; }
};

void faire_cafe() {
    Tasse tasse;
    remplir_reservoir();               // lève une exception
    std::cout << "Voici votre café.\n"; // jamais exécuté
}
```

Si le réservoir est vide, le programme affiche :

```text
Tasse sortie du placard
Tasse rangée
Erreur : le réservoir est vide
```

La tasse est rangée avant que le `catch` de `main` ne s'exécute. C'est précisément ce qui rend l'idiome RAII fiable : un `std::unique_ptr`, un `std::vector` ou un `std::fstream` libèrent leurs ressources quel que soit le chemin de sortie de la fonction, retour normal ou exception. À l'inverse, `longjmp` saute par-dessus les destructeurs sans les appeler. **En C++, il ne faut donc jamais utiliser `setjmp`/`longjmp` dans du code qui manipule des objets possédant un destructeur.**

Un destructeur ne doit en revanche jamais laisser s'échapper une exception. Si cela se produit pendant le déroulement de la pile, deux exceptions seraient en vol simultanément et le programme serait interrompu par `std::terminate`. C'est pourquoi les destructeurs sont implicitement `noexcept`.

### Hiérarchie `std::exception`

La bibliothèque standard définit une hiérarchie d'exceptions dont la racine est `std::exception` (en-tête `<exception>`). Les principales classes, déclarées pour la plupart dans `<stdexcept>`, sont les suivantes :

```text
std::exception
├── std::logic_error          erreur de programmation, détectable avant l'exécution
│   ├── std::invalid_argument
│   ├── std::domain_error
│   ├── std::length_error
│   └── std::out_of_range     levée par vector::at, string::at, etc.
├── std::runtime_error        erreur qui ne dépend que des conditions d'exécution
│   ├── std::range_error
│   ├── std::overflow_error
│   ├── std::underflow_error
│   └── std::system_error     erreur du système d'exploitation
├── std::bad_alloc            échec de new
├── std::bad_cast             échec de dynamic_cast sur une référence
└── ...
```

Toutes ces classes partagent la méthode virtuelle `what()`, qui renvoie un message décrivant l'erreur. C'est grâce à ce polymorphisme qu'un seul `catch (const std::exception& e)` suffit à attraper et afficher n'importe quelle exception standard.

Pour déclarer sa propre exception, on hérite de l'une de ces classes. La manière la plus directe consiste à hériter de `std::exception` et à redéfinir `what()` :

```cpp
class MyException : public std::exception {
public:
    const char* what() const noexcept override {
        return "My custom exception occurred";
    }
};
```

En pratique, il est souvent plus simple d'hériter de `std::runtime_error` ou de `std::logic_error`, qui stockent déjà le message passé au constructeur :

```cpp
class CapsuleManquante : public std::runtime_error {
public:
    CapsuleManquante() : std::runtime_error("plus de capsule") {}
};

void mettre_capsule() {
    if (pas_de_capsule()) throw CapsuleManquante{};
}

int main() {
    try {
        faire_cafe();
    } catch (const CapsuleManquante& e) {
        std::cerr << "Allez acheter des capsules : " << e.what() << '\n';
    } catch (const std::exception& e) {
        std::cerr << "Erreur : " << e.what() << '\n';
    }
}
```

Disposer de son propre type permet à l'appelant de traiter ce cas précis différemment des autres, tout en restant attrapable par un `catch` générique sur `std::exception`.

### Quand utiliser les exceptions

Les exceptions sont réservées aux situations exceptionnelles, c'est-à-dire aux erreurs que la fonction ne peut pas traiter elle-même : fichier introuvable, mémoire épuisée, indice hors limites. Elles ne servent pas à piloter le déroulement normal du programme, comme sortir d'une boucle ou signaler la fin d'une recherche infructueuse.

Lever une exception a un coût : tant qu'aucune n'est levée, le code s'exécute quasiment sans surcoût, mais le lancement et la remontée de la pile sont lents et leur durée est difficile à borner. C'est pourquoi certains projets embarqués ou temps réel compilent sans exceptions (option `-fno-exceptions` de GCC) et reviennent à des codes d'erreur, ou à des types comme `std::optional` et `std::expected` (C++23) qui renvoient soit un résultat, soit une erreur.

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
