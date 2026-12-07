#include <atomic>
#include <exception>
#include <iostream>
#include <string>
#include <thread>

#include "invasores.h"


namespace {

constexpr int TECLAS_DEL_GUION = 5400;
constexpr int CUADROS = 3000;


char teclaDelGuion(int i) {
    static const std::string ciclo = "aa ddd a  dd x";
    if (i % 200 == 199) return 'r';
    return ciclo[static_cast<std::size_t>(i) % ciclo.size()];
}

class UnirAlSalir {
public:
    explicit UnirAlSalir(std::thread& hilo) : hilo_(hilo) {}
    ~UnirAlSalir() {
        if (hilo_.joinable()) hilo_.join();
    }
    UnirAlSalir(const UnirAlSalir&) = delete;
    UnirAlSalir& operator=(const UnirAlSalir&) = delete;

private:
    std::thread& hilo_;
};

}

int main() {
    try {
        Juego juego(oleadasPorDefecto());
        ColaDeComandos cola;
        std::atomic<int> enviadas{0};
        int procesadas = 0;

        auto aplicarPendientes = [&] {
            while (const auto tecla = cola.sacar()) {
                juego.aplicarTecla(*tecla);
                ++procesadas;
            }
        };

        std::thread guion([&cola, &enviadas] {
            for (int i = 0; i < TECLAS_DEL_GUION; ++i) {
                cola.agregar(teclaDelGuion(i));
                ++enviadas;
            }
        });
        UnirAlSalir unir(guion);

        for (int cuadro = 0; cuadro < CUADROS; ++cuadro) {
            aplicarPendientes();
            juego.avanzar();
        }
        guion.join();
        aplicarPendientes();

        const int total = enviadas;
        std::cout << "Teclas enviadas: " << total << '\n'
                  << "Teclas procesadas: " << procesadas << '\n'
                  << "Partidas terminadas: " << juego.marcador().partidasTerminadas() << '\n'
                  << "Oleada actual: " << juego.oleada() << '\n';
        if (total == procesadas) {
            std::cout << "Cuadra\n";
            return 0;
        }
        std::cout << "No cuadra\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}