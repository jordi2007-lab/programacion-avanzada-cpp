# Decisiones de diseno

## 1. Contenedores y retiro de destruidos
**Elegi:** `std::vector<std::unique_ptr<Enemigo>>` y `std::vector<std::unique_ptr<Proyectil>>`.
Los destruidos se retiran en el paso 6 con `erase(remove_if(...), end())`, una vez por cuadro y fuera de cualquier recorrido.
**Descarte:** `std::list` y borrar dentro del `for` con `erase(it)`.
**Por que:** se recorren todos los enemigos y proyectiles en cada cuadro y casi nunca se insertan elementos en medio del contenedor. El vector almacena los `unique_ptr` de forma contigua, aunque los objetos a los que apuntan no necesariamente lo esten. Borrar elementos durante un recorrido puede invalidar los iteradores, por eso se marcan los destruidos durante las colisiones y se retiran despues mediante `erase` y `remove_if`.

## 2. El candado de `ColaDeComandos`
**Elegi:** un `std::mutex` con `std::lock_guard` en `agregar`, `sacar` y `tamano`. Protege el `std::deque<char>`: el hilo del teclado hace `push_back` mientras el hilo del juego hace `front` y `pop_front`.
**Sin el candado:** hay una carrera de datos (comportamiento indefinido): teclas perdidas o repetidas, o un `deque` corrupto. ThreadSanitizer lo reporta.
**Descarte:** un `std::atomic` por tecla; un atomic protege una variable, no el invariante interno de un contenedor.

## 3. Duenos de memoria
**Elegi:** `std::unique_ptr`. Cada enemigo y cada proyectil tiene un solo dueno: el vector de `Juego`. Las consultas devuelven referencias o indices (`optional<size_t>`), no punteros duenos.
**Descarte:** `std::shared_ptr`, que agrega un contador atomico y duenos difusos que aqui no hacen falta. No se uso `shared_ptr` en ningun lugar.
**Ademas:** `new[]` y `delete[]` solo viven en `Grilla<T>` (RAII, sin copia, con movimiento).