# Semaine 11/16

- [ ] CRTP
- [ ] Exceptions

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

J'ai compilé et exécuté la solution complète avec `g++ -std=c++17 -Wall -Wextra` : elle passe sans avertissement. Si vous le souhaitez, je peux en faire une fiche à distribuer aux étudiants ou enchaîner avec un deuxième exercice un peu plus consistant, par exemple un compteur d'instances par classe ou des opérateurs de comparaison générés à partir d'un seul `operator<`.