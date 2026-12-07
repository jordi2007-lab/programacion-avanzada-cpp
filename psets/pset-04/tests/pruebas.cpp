#include "invasores.h"

#include <gtest/gtest.h>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <tuple>
#include <utility>
#include <vector>

TEST(Vector2D, Suma) {
    EXPECT_EQ((Vector2D{1, 2} + Vector2D{3, -5}), (Vector2D{4, -3}));
}

TEST(Vector2D, Igualdad) {
    EXPECT_TRUE((Vector2D{2, 2} == Vector2D{2, 2}));
    EXPECT_FALSE((Vector2D{2, 2} == Vector2D{2, 3}));
}

TEST(Vector2D, Salida) {
    std::ostringstream os;
    os << Vector2D{7, 9};
    EXPECT_EQ(os.str(), "(7, 9)");
}

TEST(Grilla, LeerYEscribir) {
    Grilla<int> g(4, 3, 0);
    g.at(3, 2) = 42;
    EXPECT_EQ(g.at(3, 2), 42);
    EXPECT_EQ(g.at(0, 0), 0);
}

TEST(Grilla, FueraDeRangoLanza) {
    Grilla<char> g(4, 3, ' ');
    EXPECT_THROW(g.at(4, 0), std::out_of_range);
    EXPECT_THROW(g.at(0, 3), std::out_of_range);
    EXPECT_THROW(g.at(-1, 0), std::out_of_range);
}

TEST(Grilla, DimensionesInvalidasLanzan) {
    EXPECT_THROW(Grilla<int>(0, 5), std::invalid_argument);
    EXPECT_THROW(Grilla<int>(5, -1), std::invalid_argument);
}

TEST(Grilla, MovimientoDejaElOrigenVacio) {
    Grilla<int> a(3, 2, 7);
    Grilla<int> b(std::move(a));
    EXPECT_EQ(b.at(2, 1), 7);
    EXPECT_TRUE(a.vacia());
    EXPECT_EQ(a.ancho(), 0);
    EXPECT_EQ(a.alto(), 0);

    Grilla<int> c(1, 1, 0);
    c = std::move(b);
    EXPECT_EQ(c.at(0, 0), 7);
    EXPECT_TRUE(b.vacia());
}

TEST(Arma, RespetaLaCadencia) {
    Arma arma(5);
    EXPECT_TRUE(arma.disparar(10));
    EXPECT_FALSE(arma.disparar(11));
    EXPECT_FALSE(arma.disparar(14));
    EXPECT_TRUE(arma.disparar(15));
}

TEST(Arma, CadenciaInvalidaNoCambiaNada) {
    EXPECT_THROW(Arma(0), std::invalid_argument);
    Arma arma(5);
    EXPECT_THROW(arma.fijarCadencia(0), std::invalid_argument);
    EXPECT_EQ(arma.cadencia(), 5);
    arma.fijarCadencia(1);
    EXPECT_EQ(arma.cadencia(), 1);
}

TEST(Marcador, PuntosNegativosLanzanSinCambiar) {
    Marcador m;
    m.sumar(30);
    EXPECT_THROW(m.sumar(-1), std::invalid_argument);
    EXPECT_EQ(m.puntaje(), 30);
}

TEST(Marcador, MejorPuntajeEsOptional) {
    Marcador m;
    EXPECT_FALSE(m.mejor().has_value());
    m.sumar(50);
    m.registrarPartida();
    m.reiniciar();
    m.sumar(20);
    m.registrarPartida();
    ASSERT_TRUE(m.mejor().has_value());
    EXPECT_EQ(*m.mejor(), 50);
    EXPECT_EQ(m.partidasTerminadas(), 2u);
}

TEST(Raso, AvanzaCadaDiezCuadros) {
    EnemigoRaso e(Vector2D{10, 5});
    e.mover(9);
    EXPECT_EQ(e.posicion(), (Vector2D{10, 5}));
    e.mover(10);
    EXPECT_EQ(e.posicion(), (Vector2D{11, 5}));
}

TEST(Raso, EnElBordeBajaYCambiaDeDireccion) {
    EnemigoRaso e(Vector2D{59, 5});
    e.mover(10);
    EXPECT_EQ(e.posicion(), (Vector2D{59, 6}));
    e.mover(20);
    EXPECT_EQ(e.posicion(), (Vector2D{58, 6}));
}

TEST(Raso, DisparaSegunColumnaInicial) {
    EnemigoRaso e(Vector2D{27, 5});
    EXPECT_TRUE(e.debeDisparar(33));
    EXPECT_FALSE(e.debeDisparar(34));
}

TEST(Zigzag, CuatroAvancesLuegoBajaYCambia) {
    EnemigoZigzag e(Vector2D{10, 5});
    for (int c : {5, 10, 15}) e.mover(c);
    EXPECT_EQ(e.posicion(), (Vector2D{13, 5}));
    e.mover(20);
    EXPECT_EQ(e.posicion(), (Vector2D{14, 6}));
    e.mover(25);
    EXPECT_EQ(e.posicion(), (Vector2D{13, 6}));
    EXPECT_FALSE(e.debeDisparar(60));
}

TEST(Zigzag, EnElBordeCambiaSinAvanzarNiBajar) {
    EnemigoZigzag e(Vector2D{59, 5});
    e.mover(5);
    EXPECT_EQ(e.posicion(), (Vector2D{59, 5}));
    e.mover(10);
    EXPECT_EQ(e.posicion(), (Vector2D{58, 5}));
}

TEST(Nodriza, RebotaEnElBordeYNuncaBaja) {
    Nodriza n(Vector2D{59, 5});
    n.mover(1);
    EXPECT_EQ(n.posicion(), (Vector2D{59, 5}));
    n.mover(3);
    EXPECT_EQ(n.posicion(), (Vector2D{58, 5}));
    n.mover(6);
    EXPECT_EQ(n.posicion(), (Vector2D{57, 5}));
}

TEST(Nodriza, DisparaCadaQuinceYSeDibujaSegunVidas) {
    Nodriza n(Vector2D{5, 5});
    EXPECT_TRUE(n.debeDisparar(15));
    EXPECT_FALSE(n.debeDisparar(14));
    Grilla<char> pantalla(ANCHO, ALTO, ' ');
    n.dibujar(pantalla);
    EXPECT_EQ(pantalla.at(5, 5), 'N');
    n.recibirImpacto();
    EXPECT_FALSE(n.destruido());
    n.dibujar(pantalla);
    EXPECT_EQ(pantalla.at(5, 5), 'n');
}

TEST(Buzo, BajaCadaVeinteCuadros) {
    EnemigoBuzo b(Vector2D{5, 5});
    b.mover(19);
    EXPECT_EQ(b.posicion(), (Vector2D{5, 5}));
    b.mover(20);
    EXPECT_EQ(b.posicion(), (Vector2D{5, 6}));
}

namespace {
std::vector<std::string> filasVacias(int n) { return std::vector<std::string>(n, std::string(60, ' ')); }

std::string mensaje(std::vector<std::string> filas) {
    try {
        Nivel n(std::move(filas));
    } catch (const std::invalid_argument& e) {
        return e.what();
    }
    return "no lanzo";
}
}

TEST(Nivel, CantidadDeFilasInvalida) {
    EXPECT_EQ(mensaje({}), "cantidad de filas invalida");
    EXPECT_EQ(mensaje(filasVacias(19)), "cantidad de filas invalida");
}

TEST(Nivel, FilaDeLargoDistinto) {
    auto filas = filasVacias(3);
    filas[1] = std::string(59, ' ');
    EXPECT_EQ(mensaje(filas), "fila de largo distinto a 60");
}

TEST(Nivel, CaracterDesconocido) {
    auto filas = filasVacias(3);
    filas[2][10] = '?';
    EXPECT_EQ(mensaje(filas), "caracter desconocido en el nivel");
}

TEST(Nivel, CreaEnemigosYBunkers) {
    auto filas = filasVacias(4);
    filas[1][3] = 'W';
    filas[2][7] = 'V';
    filas[3][9] = '#';
    Nivel nivel(filas);
    auto enemigos = nivel.crearEnemigos();
    ASSERT_EQ(enemigos.size(), 2u);
    EXPECT_EQ(enemigos[0]->posicion(), (Vector2D{3, 1}));
    EXPECT_EQ(enemigos[1]->puntos(), 40);
    EXPECT_EQ(nivel.crearBunkeres().at(9, 3), 3);
}

namespace {

using Descripcion = std::vector<std::string>;
using Oleadas = std::vector<Descripcion>;

Descripcion nivelCon(std::initializer_list<std::tuple<int, int, char>> celdas) {
    Descripcion filas(18, std::string(60, ' '));
    for (const auto& [x, y, c] : celdas) filas[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)] = c;
    return filas;
}

void avanzarN(Juego& j, int n) {
    for (int i = 0; i < n; ++i) j.avanzar();
}

}

TEST(Juego, ProyectilDestruyeEnemigoYSumaPuntos) {
    Juego j(Oleadas{nivelCon({{30, 17, 'W'}, {5, 0, 'W'}})});
    j.aplicarTecla(' ');
    j.avanzar();
    EXPECT_EQ(j.marcador().puntaje(), 10);
    EXPECT_EQ(j.enemigos().size(), 1u);
    EXPECT_TRUE(j.proyectiles().empty());
}

TEST(Juego, ProyectilEnemigoQuitaUnaVidaALaNave) {
    Juego j(Oleadas{nivelCon({{27, 16, 'W'}})});
    avanzarN(j, 34);
    EXPECT_EQ(j.nave().vidas(), 3);
    j.avanzar();
    EXPECT_EQ(j.nave().vidas(), 2);
    EXPECT_EQ(j.estado(), Estado::Jugando);
}

TEST(Juego, PasaALaOleadaSiguienteConservandoLaNave) {
    Juego j(Oleadas{nivelCon({{29, 17, 'W'}}), nivelCon({{5, 0, 'W'}})});
    j.aplicarTecla('a');
    j.aplicarTecla(' ');
    j.avanzar();
    EXPECT_EQ(j.oleada(), 2u);
    EXPECT_EQ(j.estado(), Estado::Jugando);
    EXPECT_EQ(j.marcador().puntaje(), 10);
    EXPECT_EQ(j.nave().posicion().x, 29);
    EXPECT_TRUE(j.proyectiles().empty());
}

TEST(Juego, GanaAlTerminarLaUltimaOleada) {
    Juego j(Oleadas{nivelCon({{30, 17, 'W'}})});
    j.aplicarTecla(' ');
    j.avanzar();
    EXPECT_EQ(j.estado(), Estado::Ganada);
    ASSERT_TRUE(j.marcador().mejor().has_value());
    EXPECT_EQ(*j.marcador().mejor(), 10);
}

TEST(Juego, PierdeCuandoUnEnemigoLlegaALaFila19) {
    Juego j(Oleadas{nivelCon({{59, 17, 'M'}})});
    for (int i = 0; i < 100 && j.estado() == Estado::Jugando; ++i) j.avanzar();
    EXPECT_EQ(j.estado(), Estado::Perdida);
    EXPECT_EQ(j.nave().vidas(), 0);
    ASSERT_TRUE(j.marcador().mejor().has_value());
}

TEST(Juego, ConLaPartidaTerminadaSoloFuncionanRYQ) {
    Juego j(Oleadas{nivelCon({{59, 17, 'M'}})});
    for (int i = 0; i < 100 && j.estado() == Estado::Jugando; ++i) j.avanzar();
    const int x = j.nave().posicion().x;
    j.aplicarTecla('a');
    j.aplicarTecla(' ');
    EXPECT_EQ(j.nave().posicion().x, x);
    EXPECT_TRUE(j.proyectiles().empty());
    j.aplicarTecla('r');
    EXPECT_EQ(j.estado(), Estado::Jugando);
    EXPECT_EQ(j.nave().vidas(), 3);
    EXPECT_EQ(j.cuadro(), 0);
    EXPECT_EQ(j.marcador().partidasTerminadas(), 1u);
}

TEST(Juego, TeclasDesconocidasSeIgnoranYQSale) {
    Juego j(Oleadas{nivelCon({{5, 0, 'W'}})});
    j.aplicarTecla('z');
    EXPECT_FALSE(j.quiereSalir());
    EXPECT_FALSE(j.traducir('z').has_value());
    j.aplicarTecla('Q');
    EXPECT_TRUE(j.quiereSalir());
}

TEST(Juego, ElBunkerGastaElProyectil) {
    Juego j(Oleadas{nivelCon({{30, 15, '#'}, {5, 0, 'W'}})});
    j.aplicarTecla(' ');
    avanzarN(j, 3);
    EXPECT_EQ(j.resistenciaBunker(30, 15), 2);
    EXPECT_TRUE(j.proyectiles().empty());
}

TEST(Juego, ValidaLasOleadasAlConstruir) {
    Descripcion mala(18, std::string(60, ' '));
    mala[0][0] = '?';
    EXPECT_THROW(Juego(Oleadas{mala}), std::invalid_argument);
}

TEST(Juego, NaveNoSaleDelCampo) {
    Juego j(Oleadas{nivelCon({{5, 0, 'W'}})});
    for (int i = 0; i < 100; ++i) j.aplicarTecla('a');
    EXPECT_EQ(j.nave().posicion().x, 0);
    for (int i = 0; i < 100; ++i) j.aplicarTecla('D');
    EXPECT_EQ(j.nave().posicion().x, 59);
}

TEST(ColaDeComandos, DosHilosSinPerderTeclas) {
    ColaDeComandos cola;
    auto productor = [&cola](char c) {
        for (int i = 0; i < 5000; ++i) cola.agregar(c);
    };
    std::thread a(productor, 'a');
    std::thread b(productor, 'b');
    a.join();
    b.join();
    EXPECT_EQ(cola.tamano(), 10000u);
    int as = 0, bs = 0;
    while (const auto t = cola.sacar()) (*t == 'a' ? as : bs)++;
    EXPECT_EQ(as, 5000);
    EXPECT_EQ(bs, 5000);
    EXPECT_FALSE(cola.sacar().has_value());
}