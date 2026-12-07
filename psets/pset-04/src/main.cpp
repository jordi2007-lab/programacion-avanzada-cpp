#include <atomic>
#include <exception>
#include <iostream>
#include <thread>

#include "invasores.h"
#include "terminal.h"

namespace {

class ModoTerminal {
public:
    ModoTerminal() { activarModoCrudo(); }
    ~ModoTerminal() { restaurarTerminal(); }
    ModoTerminal(const ModoTerminal&) = delete;
    ModoTerminal& operator=(const ModoTerminal&) = delete;
};

class UnirAlSalir {
public:
    UnirAlSalir(std::thread& hilo, std::atomic<bool>& terminar) : hilo_(hilo), terminar_(terminar) {}
    ~UnirAlSalir() {
        terminar_ = true;
        if (hilo_.joinable()) hilo_.join();
    }
    UnirAlSalir(const UnirAlSalir&) = delete;
    UnirAlSalir& operator=(const UnirAlSalir&) = delete;

private:
    std::thread& hilo_;
    std::atomic<bool>& terminar_;
};

}

int main() {
    try {
        Juego juego(oleadasPorDefecto());
        Estadisticas estadisticas;

        {
            ModoTerminal modo;
            ColaDeComandos cola;
            std::atomic<bool> terminar{false};
            std::thread teclado([&cola, &terminar] {
                while (!terminar) {
                    if (const auto tecla = leerTecla(50)) cola.agregar(*tecla);
                }
            });
            UnirAlSalir unir(teclado, terminar);

            limpiarPantalla();
            while (true) {
                const long long inicio = static_cast<long long>(microsegundos());
                while (const auto tecla = cola.sacar()) juego.aplicarTecla(*tecla);
                if (juego.quiereSalir()) break;
                juego.avanzar();
                irAlInicio();
                std::cout << juego.texto() << std::flush;
                estadisticas.registrar(static_cast<long long>(microsegundos()) - inicio);
                esperarMilisegundos(50);
            }
        }

        std::cout << "Cuadros: " << estadisticas.cuadros() << '\n'
                  << "Promedio por cuadro: " << estadisticas.promedio() << " us\n"
                  << "Peor cuadro: " << estadisticas.peor() << " us\n"
                  << "Cuadros sobre 16,7 ms: " << estadisticas.sobre(16700) << '\n';
        if (const auto mejor = juego.marcador().mejor()) {
            std::cout << "Mejor puntaje: " << *mejor << '\n';
        } else {
            std::cout << "Mejor puntaje: ninguna partida terminada\n";
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}