#pragma once

#include <algorithm>
#include <cstddef>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <numeric>
#include <optional>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

constexpr int ANCHO = 60;
constexpr int ALTO = 20;
constexpr int MAX_FILAS_NIVEL = 18;
constexpr int FILA_NAVE = 19;

struct Vector2D {
    int x = 0;
    int y = 0;
};

constexpr Vector2D operator+(const Vector2D& a, const Vector2D& b) {
    return Vector2D{a.x + b.x, a.y + b.y};
}

constexpr bool operator==(const Vector2D& a, const Vector2D& b) {
    return a.x == b.x && a.y == b.y;
}

inline std::ostream& operator<<(std::ostream& os, const Vector2D& v) {
    return os << '(' << v.x << ", " << v.y << ')';
}

template <typename T>
class Grilla {
public:
    Grilla(int ancho, int alto, const T& valor = T{}) : ancho_(ancho), alto_(alto), datos_(nullptr) {
        if (ancho <= 0 || alto <= 0) {
            throw std::invalid_argument("dimensiones de grilla invalidas");
        }
        const std::size_t total = static_cast<std::size_t>(ancho) * static_cast<std::size_t>(alto);
        datos_ = new T[total];
        std::fill(datos_, datos_ + total, valor);
    }

    ~Grilla() { delete[] datos_; }

    Grilla(const Grilla&) = delete;
    Grilla& operator=(const Grilla&) = delete;

    Grilla(Grilla&& otra) noexcept
        : ancho_(otra.ancho_), alto_(otra.alto_), datos_(otra.datos_) {
        otra.ancho_ = 0;
        otra.alto_ = 0;
        otra.datos_ = nullptr;
    }

    Grilla& operator=(Grilla&& otra) noexcept {
        if (this != &otra) {
            delete[] datos_;
            ancho_ = otra.ancho_;
            alto_ = otra.alto_;
            datos_ = otra.datos_;
            otra.ancho_ = 0;
            otra.alto_ = 0;
            otra.datos_ = nullptr;
        }
        return *this;
    }

    int ancho() const { return ancho_; }
    int alto() const { return alto_; }
    bool vacia() const { return datos_ == nullptr; }
    bool dentro(int x, int y) const { return x >= 0 && x < ancho_ && y >= 0 && y < alto_; }

    T& at(int x, int y) {
        validar(x, y);
        return datos_[indice(x, y)];
    }
    const T& at(int x, int y) const {
        validar(x, y);
        return datos_[indice(x, y)];
    }

    void llenar(const T& valor) {
        if (datos_ != nullptr) {
            std::fill(datos_, datos_ + static_cast<std::size_t>(ancho_) * alto_, valor);
        }
    }

private:
    void validar(int x, int y) const {
        if (!dentro(x, y)) throw std::out_of_range("celda fuera de la grilla");
    }
    std::size_t indice(int x, int y) const {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(ancho_) + static_cast<std::size_t>(x);
    }

    int ancho_;
    int alto_;
    T* datos_;
};

class Dibujable {
public:
    virtual ~Dibujable() = default;
    virtual void dibujar(Grilla<char>& pantalla) const = 0;
};

class Colisionable {
public:
    virtual ~Colisionable() = default;
    virtual Vector2D posicion() const = 0;
    virtual void recibirImpacto() = 0;
};

class Entidad : public Dibujable, public Colisionable {
public:
    Entidad(Vector2D posicion, char simbolo, int vidas)
        : pos_(posicion), simbolo_(simbolo), vidas_(vidas) {}
    ~Entidad() override = default;

    Vector2D posicion() const override { return pos_; }
    void recibirImpacto() override {
        if (vidas_ > 0) --vidas_;
    }
    void dibujar(Grilla<char>& pantalla) const override {
        if (enCampo()) pantalla.at(pos_.x, pos_.y) = simbolo_;
    }

    virtual void mover(int cuadro) = 0;

    int vidas() const { return vidas_; }
    bool destruido() const { return vidas_ <= 0; }
    bool enCampo() const { return pos_.x >= 0 && pos_.x < ANCHO && pos_.y >= 0 && pos_.y < ALTO; }

protected:
    Vector2D pos_;
    char simbolo_;
    int vidas_;
};

class Proyectil : public Entidad {
public:
    enum class Origen { Nave, Enemigo };

    Proyectil(Vector2D posicion, Origen origen)
        : Entidad(posicion, origen == Origen::Nave ? '|' : '!', 1), origen_(origen) {}

    void mover(int) override {
        pos_ = pos_ + Vector2D{0, origen_ == Origen::Nave ? -1 : 1};
    }
    void recibirImpacto() override { vidas_ = 0; }

    Origen origen() const { return origen_; }
    bool esDeLaNave() const { return origen_ == Origen::Nave; }

private:
    Origen origen_;
};

class Arma {
public:
    explicit Arma(int cadencia = 5) : cadencia_(validar(cadencia)) {}

    int cadencia() const { return cadencia_; }

    void fijarCadencia(int cadencia) { cadencia_ = validar(cadencia); }

    bool puedeDisparar(int cuadro) const {
        return !ultimoDisparo_.has_value() || cuadro >= *ultimoDisparo_ + cadencia_;
    }

    bool disparar(int cuadro) {
        if (!puedeDisparar(cuadro)) return false;
        ultimoDisparo_ = cuadro;
        return true;
    }

private:
    static int validar(int cadencia) {
        if (cadencia < 1) throw std::invalid_argument("la cadencia debe ser al menos 1");
        return cadencia;
    }

    int cadencia_;
    std::optional<int> ultimoDisparo_;
};

class NaveJugador : public Entidad {
public:
    NaveJugador() : Entidad(Vector2D{ANCHO / 2, FILA_NAVE}, 'A', 3) {}

    void mover(int) override {}

    void moverIzquierda() {
        if (pos_.x > 0) --pos_.x;
    }
    void moverDerecha() {
        if (pos_.x < ANCHO - 1) ++pos_.x;
    }

    bool disparar(int cuadro) { return arma_.disparar(cuadro); }
    Vector2D origenDisparo() const { return pos_ + Vector2D{0, -1}; }
    void aniquilar() { vidas_ = 0; }
    const Arma& arma() const { return arma_; }

private:
    Arma arma_;
};


class Enemigo : public Entidad {
public:
    Enemigo(Vector2D posicion, char simbolo, int vidas)
        : Entidad(posicion, simbolo, vidas), columnaInicial_(posicion.x) {}
    ~Enemigo() override = default;

    virtual int puntos() const = 0;
    virtual bool debeDisparar(int cuadro) const = 0;

    int columnaInicial() const { return columnaInicial_; }

protected:
    static bool fueraDeColumnas(int x) { return x < 0 || x >= ANCHO; }

    int columnaInicial_;
};

class EnemigoRaso : public Enemigo {
public:
    explicit EnemigoRaso(Vector2D posicion) : Enemigo(posicion, 'W', 1) {}

    void mover(int cuadro) override {
        if (cuadro % 10 != 0) return;
        const int siguiente = pos_.x + direccion_;
        if (fueraDeColumnas(siguiente)) {
            pos_.y += 1;
            direccion_ = -direccion_;
        } else {
            pos_.x = siguiente;
        }
    }
    int puntos() const override { return 10; }
    bool debeDisparar(int cuadro) const override { return (cuadro + columnaInicial_) % 60 == 0; }

private:
    int direccion_ = 1;
};

class EnemigoZigzag : public Enemigo {
public:
    explicit EnemigoZigzag(Vector2D posicion) : Enemigo(posicion, 'M', 1) {}

    void mover(int cuadro) override {
        if (cuadro % 5 != 0) return;
        const int siguiente = pos_.x + direccion_;
        if (fueraDeColumnas(siguiente)) {
            direccion_ = -direccion_;
            avances_ = 0;
            return;
        }
        pos_.x = siguiente;
        ++avances_;
        if (avances_ == 4) {
            direccion_ = -direccion_;
            pos_.y += 1;
            avances_ = 0;
        }
    }
    int puntos() const override { return 20; }
    bool debeDisparar(int) const override { return false; }

private:
    int direccion_ = 1;
    int avances_ = 0;
};

class Nodriza : public Enemigo {
public:
    explicit Nodriza(Vector2D posicion) : Enemigo(posicion, 'N', 3) {}

    void mover(int cuadro) override {
        if (cuadro % 3 != 0) return;
        if (fueraDeColumnas(pos_.x + direccion_)) direccion_ = -direccion_;
        pos_.x += direccion_;
    }
    int puntos() const override { return 100; }
    bool debeDisparar(int cuadro) const override { return cuadro % 15 == 0; }

    void dibujar(Grilla<char>& pantalla) const override {
        if (enCampo()) pantalla.at(pos_.x, pos_.y) = (vidas_ >= 3) ? 'N' : 'n';
    }

private:
    int direccion_ = 1;
};

class EnemigoBuzo : public Enemigo {
public:
    explicit EnemigoBuzo(Vector2D posicion) : Enemigo(posicion, 'V', 2) {}

    void mover(int cuadro) override {
        if (cuadro % 20 == 0) pos_.y += 1;
    }
    int puntos() const override { return 40; }
    bool debeDisparar(int cuadro) const override { return (cuadro + columnaInicial_) % 40 == 0; }
};

using ConstructorEnemigo = std::function<std::unique_ptr<Enemigo>(Vector2D)>;

inline const std::map<char, ConstructorEnemigo>& registroEnemigos() {
    static const std::map<char, ConstructorEnemigo> registro = {
        {'W', [](Vector2D p) { return std::make_unique<EnemigoRaso>(p); }},
        {'M', [](Vector2D p) { return std::make_unique<EnemigoZigzag>(p); }},
        {'N', [](Vector2D p) { return std::make_unique<Nodriza>(p); }},
        {'V', [](Vector2D p) { return std::make_unique<EnemigoBuzo>(p); }},
    };
    return registro;
}

inline bool esCaracterEnemigo(char c) { return registroEnemigos().count(c) > 0; }

inline std::unique_ptr<Enemigo> crearEnemigo(char c, Vector2D posicion) {
    const auto it = registroEnemigos().find(c);
    if (it == registroEnemigos().end()) {
        throw std::invalid_argument("caracter desconocido en el nivel");
    }
    return it->second(posicion);
}

class Nivel {
public:
    explicit Nivel(std::vector<std::string> filas) : filas_(std::move(filas)) { validar(); }

    Nivel(const Nivel&) = delete;
    Nivel& operator=(const Nivel&) = delete;
    Nivel(Nivel&&) noexcept = default;
    Nivel& operator=(Nivel&&) noexcept = default;

    const std::vector<std::string>& filas() const { return filas_; }

    std::vector<std::unique_ptr<Enemigo>> crearEnemigos() const {
        std::vector<std::unique_ptr<Enemigo>> enemigos;
        for (int y = 0; y < static_cast<int>(filas_.size()); ++y) {
            for (int x = 0; x < ANCHO; ++x) {
                const char c = filas_[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)];
                if (esCaracterEnemigo(c)) enemigos.push_back(crearEnemigo(c, Vector2D{x, y}));
            }
        }
        return enemigos;
    }

    Grilla<int> crearBunkeres() const {
        Grilla<int> bunkeres(ANCHO, ALTO, 0);
        for (int y = 0; y < static_cast<int>(filas_.size()); ++y) {
            for (int x = 0; x < ANCHO; ++x) {
                if (filas_[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)] == '#') {
                    bunkeres.at(x, y) = 3;
                }
            }
        }
        return bunkeres;
    }

private:
    static bool caracterValido(char c) { return c == ' ' || c == '#' || esCaracterEnemigo(c); }

    void validar() const {
        if (filas_.empty() || filas_.size() > static_cast<std::size_t>(MAX_FILAS_NIVEL)) {
            throw std::invalid_argument("cantidad de filas invalida");
        }
        for (const std::string& fila : filas_) {
            if (fila.size() != static_cast<std::size_t>(ANCHO)) {
                throw std::invalid_argument("fila de largo distinto a 60");
            }
            if (!std::all_of(fila.begin(), fila.end(), caracterValido)) {
                throw std::invalid_argument("caracter desconocido en el nivel");
            }
        }
    }

    std::vector<std::string> filas_;
};

class Marcador {
public:
    int puntaje() const { return puntaje_; }

    void sumar(int puntos) {
        if (puntos < 0) throw std::invalid_argument("no se pueden sumar puntos negativos");
        puntaje_ += puntos;
    }

    void registrarPartida() { terminadas_.push_back(puntaje_); }

    void reiniciar() { puntaje_ = 0; }

    std::size_t partidasTerminadas() const { return terminadas_.size(); }

    std::optional<int> mejor() const {
        const auto it = std::max_element(terminadas_.begin(), terminadas_.end());
        if (it == terminadas_.end()) return std::nullopt;
        return *it;
    }

private:
    int puntaje_ = 0;
    std::vector<int> terminadas_;
};

class ColaDeComandos {
public:
    void agregar(char tecla) {
        std::lock_guard<std::mutex> candado(mutex_);
        teclas_.push_back(tecla);
    }

    std::optional<char> sacar() {
        std::lock_guard<std::mutex> candado(mutex_);
        if (teclas_.empty()) return std::nullopt;
        const char tecla = teclas_.front();
        teclas_.pop_front();
        return tecla;
    }

    std::size_t tamano() const {
        std::lock_guard<std::mutex> candado(mutex_);
        return teclas_.size();
    }

private:
    mutable std::mutex mutex_;
    std::deque<char> teclas_;
};

class Estadisticas {
public:
    void registrar(long long microsegundos) { tiempos_.push_back(microsegundos); }

    std::size_t cuadros() const { return tiempos_.size(); }

    long long promedio() const {
        if (tiempos_.empty()) return 0;
        const long long suma = std::accumulate(tiempos_.begin(), tiempos_.end(), 0LL);
        return suma / static_cast<long long>(tiempos_.size());
    }

    long long peor() const {
        if (tiempos_.empty()) return 0;
        return *std::max_element(tiempos_.begin(), tiempos_.end());
    }

    std::size_t sobre(long long umbral) const {
        return static_cast<std::size_t>(
            std::count_if(tiempos_.begin(), tiempos_.end(), [umbral](long long t) { return t > umbral; }));
    }

private:
    std::vector<long long> tiempos_;
};

enum class Comando { Izquierda, Derecha, Disparar, Reiniciar, Salir };
enum class Estado { Jugando, Perdida, Ganada };

class Juego {
public:
    explicit Juego(const std::vector<std::vector<std::string>>& oleadas)
        : pantalla_(ANCHO, ALTO, ' '),
          bunkeres_(ANCHO, ALTO, 0),
          comandos_{{'a', Comando::Izquierda}, {'A', Comando::Izquierda},
                    {'d', Comando::Derecha},   {'D', Comando::Derecha},
                    {' ', Comando::Disparar},
                    {'r', Comando::Reiniciar}, {'R', Comando::Reiniciar},
                    {'q', Comando::Salir},     {'Q', Comando::Salir}} {
        if (oleadas.empty()) throw std::invalid_argument("el juego necesita al menos una oleada");
        for (const auto& descripcion : oleadas) niveles_.emplace_back(descripcion);
        cargarOleada();
        dibujar();
    }

    // ---- entrada ----
    std::optional<Comando> traducir(char tecla) const {
        const auto it = comandos_.find(tecla);
        if (it == comandos_.end()) return std::nullopt;
        return it->second;
    }

    void aplicarTecla(char tecla) {
        const std::optional<Comando> comando = traducir(tecla);
        if (!comando) return;
        if (*comando == Comando::Salir) {
            salir_ = true;
            return;
        }
        if (estado_ != Estado::Jugando) {
            if (*comando == Comando::Reiniciar) nuevaPartida();
            return;
        }
        switch (*comando) {
            case Comando::Izquierda: nave_.moverIzquierda(); break;
            case Comando::Derecha: nave_.moverDerecha(); break;
            case Comando::Disparar: disparar(); break;
            case Comando::Reiniciar: break;
            case Comando::Salir: break;
        }
    }

    void avanzar() {
        if (estado_ != Estado::Jugando) return;
        ++cuadro_;
        for (auto& p : proyectiles_) p->mover(cuadro_);
        moverEnemigos();
        resolverColisiones();
        retirarDestruidos();
        actualizarEstado();
        dibujar();
    }

    const Grilla<char>& pantalla() const { return pantalla_; }
    const NaveJugador& nave() const { return nave_; }
    const std::vector<std::unique_ptr<Enemigo>>& enemigos() const { return enemigos_; }
    const std::vector<std::unique_ptr<Proyectil>>& proyectiles() const { return proyectiles_; }
    const Marcador& marcador() const { return marcador_; }
    Estado estado() const { return estado_; }
    int cuadro() const { return cuadro_; }
    std::size_t oleada() const { return oleada_ + 1; }  // empieza en 1
    std::size_t totalOleadas() const { return niveles_.size(); }
    bool quiereSalir() const { return salir_; }
    int resistenciaBunker(int x, int y) const { return bunkeres_.at(x, y); }

    std::string texto() const {
        std::ostringstream salida;
        salida << rellenar("Puntos: " + std::to_string(marcador_.puntaje()) +
                           "  Vidas: " + std::to_string(nave_.vidas()) +
                           "  Oleada: " + std::to_string(oleada()) + "/" +
                           std::to_string(totalOleadas()))
               << '\n';
        for (int y = 0; y < ALTO; ++y) {
            salida << std::string(&pantalla_.at(0, y), static_cast<std::size_t>(ANCHO)) << '\n';
        }
        salida << rellenar(pie()) << '\n';
        return salida.str();
    }

private:
    static std::string rellenar(std::string linea) {
        if (linea.size() < static_cast<std::size_t>(ANCHO)) linea.append(ANCHO - linea.size(), ' ');
        return linea;
    }

    std::string pie() const {
        switch (estado_) {
            case Estado::Jugando: return "a/d: mover   espacio: disparar   q: salir";
            case Estado::Perdida:
                return "PERDISTE con " + std::to_string(marcador_.puntaje()) +
                       " puntos.  r: otra partida   q: salir";
            case Estado::Ganada:
                return "GANASTE con " + std::to_string(marcador_.puntaje()) +
                       " puntos.  r: otra partida   q: salir";
        }
        return "";
    }

    void disparar() {
        if (nave_.disparar(cuadro_)) {
            proyectiles_.push_back(
                std::make_unique<Proyectil>(nave_.origenDisparo(), Proyectil::Origen::Nave));
        }
    }

    void moverEnemigos() {
        for (auto& e : enemigos_) {
            e->mover(cuadro_);
            if (e->debeDisparar(cuadro_)) {
                proyectiles_.push_back(std::make_unique<Proyectil>(
                    e->posicion() + Vector2D{0, 1}, Proyectil::Origen::Enemigo));
            }
        }
    }

    std::optional<std::size_t> buscarEnemigoVivoEn(Vector2D posicion) const {
        const auto it = std::find_if(enemigos_.begin(), enemigos_.end(),
                                     [&posicion](const std::unique_ptr<Enemigo>& e) {
                                         return !e->destruido() && e->posicion() == posicion;
                                     });
        if (it == enemigos_.end()) return std::nullopt;
        return static_cast<std::size_t>(it - enemigos_.begin());
    }

    void resolverColisiones() {

        for (auto& p : proyectiles_) {
            if (!p->enCampo()) p->recibirImpacto();
        }

        for (auto& p : proyectiles_) {
            if (p->destruido()) continue;
            int& resistencia = bunkeres_.at(p->posicion().x, p->posicion().y);
            if (resistencia > 0) {
                --resistencia;
                p->recibirImpacto();
            }
        }

        for (auto& p : proyectiles_) {
            if (p->destruido() || !p->esDeLaNave()) continue;
            if (const auto indice = buscarEnemigoVivoEn(p->posicion())) {
                Enemigo& enemigo = *enemigos_[*indice];
                enemigo.recibirImpacto();
                if (enemigo.destruido()) marcador_.sumar(enemigo.puntos());
                p->recibirImpacto();
            }
        }

        for (auto& p : proyectiles_) {
            if (p->destruido() || p->esDeLaNave()) continue;
            if (p->posicion() == nave_.posicion()) {
                nave_.recibirImpacto();
                p->recibirImpacto();
            }
        }

        for (auto& e : enemigos_) {
            if (!e->destruido() && e->enCampo()) {
                bunkeres_.at(e->posicion().x, e->posicion().y) = 0;
            }
        }
        // un enemigo que llega a la fila 19 destruye la nave
        const bool llego = std::any_of(enemigos_.begin(), enemigos_.end(),
                                       [](const std::unique_ptr<Enemigo>& e) {
                                           return !e->destruido() && e->posicion().y >= FILA_NAVE;
                                       });
        if (llego) nave_.aniquilar();
    }

    void retirarDestruidos() {
        enemigos_.erase(std::remove_if(enemigos_.begin(), enemigos_.end(),
                                       [](const std::unique_ptr<Enemigo>& e) { return e->destruido(); }),
                        enemigos_.end());
        proyectiles_.erase(std::remove_if(proyectiles_.begin(), proyectiles_.end(),
                                          [](const std::unique_ptr<Proyectil>& p) { return p->destruido(); }),
                           proyectiles_.end());
    }

    void actualizarEstado() {
        if (nave_.destruido()) {
            estado_ = Estado::Perdida;
            marcador_.registrarPartida();
            return;
        }
        if (enemigos_.empty()) {
            if (oleada_ + 1 < niveles_.size()) {
                ++oleada_;
                cargarOleada();
            } else {
                estado_ = Estado::Ganada;
                marcador_.registrarPartida();
            }
        }
    }

    void cargarOleada() {
        proyectiles_.clear();
        enemigos_ = niveles_[oleada_].crearEnemigos();
        bunkeres_ = niveles_[oleada_].crearBunkeres();
    }

    void nuevaPartida() {
        nave_ = NaveJugador{};
        marcador_.reiniciar();
        cuadro_ = 0;
        oleada_ = 0;
        estado_ = Estado::Jugando;
        cargarOleada();
        dibujar();
    }

    void dibujar() {
        pantalla_.llenar(' ');
        for (int y = 0; y < ALTO; ++y) {
            for (int x = 0; x < ANCHO; ++x) {
                const int resistencia = bunkeres_.at(x, y);
                if (resistencia > 0) {
                    pantalla_.at(x, y) = resistencia >= 3 ? '#' : (resistencia == 2 ? '+' : '.');
                }
            }
        }
        for (const auto& p : proyectiles_) p->dibujar(pantalla_);
        for (const auto& e : enemigos_) e->dibujar(pantalla_);
        nave_.dibujar(pantalla_);
    }

    std::vector<Nivel> niveles_;
    Grilla<char> pantalla_;
    Grilla<int> bunkeres_;
    NaveJugador nave_;
    std::vector<std::unique_ptr<Enemigo>> enemigos_;
    std::vector<std::unique_ptr<Proyectil>> proyectiles_;
    Marcador marcador_;
    std::map<char, Comando> comandos_;
    int cuadro_ = 0;
    std::size_t oleada_ = 0;
    Estado estado_ = Estado::Jugando;
    bool salir_ = false;
};

namespace detalle {

inline std::vector<std::string> vacia() {
    return std::vector<std::string>(MAX_FILAS_NIVEL, std::string(ANCHO, ' '));
}

inline void poner(std::vector<std::string>& nivel, int fila, int columna, const std::string& texto) {
    nivel[static_cast<std::size_t>(fila)].replace(static_cast<std::size_t>(columna), texto.size(), texto);
}

inline void bunkers(std::vector<std::string>& nivel) {
    for (int fila : {14, 15}) {
        poner(nivel, fila, 8, "######");
        poner(nivel, fila, 27, "######");
        poner(nivel, fila, 46, "######");
    }
}

}

inline std::vector<std::vector<std::string>> oleadasPorDefecto() {
    using namespace detalle;

    auto uno = vacia();
    poner(uno, 2, 5, "W   W   W   W   W   W   W");
    poner(uno, 4, 5, "W   W   W   W   W   W   W");
    bunkers(uno);

    auto dos = vacia();
    poner(dos, 1, 10, "V       V       V");
    poner(dos, 3, 6, "M   M   M   M   M   M");
    poner(dos, 5, 6, "W   W   W   W   W   W");
    bunkers(dos);

    auto tres = vacia();
    poner(tres, 1, 12, "N                   N");
    poner(tres, 3, 10, "V   V   V   V   V");
    poner(tres, 5, 6, "M   M   M   M   M   M");
    poner(tres, 7, 6, "W   W   W   W   W   W");
    bunkers(tres);

    return {uno, dos, tres};
}