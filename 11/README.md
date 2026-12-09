# Semaine 11/16

- [x] CRTP
- [ ] Exceptions

## CRTP

Le CRTP (Curiously Recurring Template Pattern) est un idiome de programmation C++ qui consiste à faire hériter une classe d'un template instancié avec elle-même. Cela permet à la classe de base de connaître le type exact de la classe dérivée au moment de la compilation, ce qui peut être utilisé pour implémenter des fonctionnalités polymorphiques sans utiliser de méthodes virtuelles.

Ce patron de conception est largement utilisé dans les bibliothèques C++ comme Eigen, Boost, et d'autres, pour fournir des fonctionnalités génériques tout en maintenant des performances élevées.

## Exercice CRTP : les animaux qui parlent (10 min)

Le CRTP (Curiously Recurring Template Pattern) consiste à faire hériter une classe d'un template instancié avec elle-même : `class Chien : public Animal<Chien>`. La classe de base connaît ainsi le type exact de la classe fille au moment de la compilation et peut appeler ses méthodes sans `virtual`.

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

## Avantages de l'implémentation de l'exercice

- Pas de surcharge de méthodes virtuelles, donc pas de coût d'appel indirect.
- Pas de vtable, donc pas de coût mémoire supplémentaire.
- Résolution des appels à la compilation, ce qui permet d'obtenir des performances élevées.

## Inconvénients de l'implémentation de l'exercice

- Pas de polymorphisme dynamique, donc pas de possibilité de stocker des objets de types différents dans un même conteneur.
- Complexité de maintenance, car chaque classe dérivée doit implémenter les méthodes nécessaires pour fonctionner avec `Animal`.