#pragma once
#include "Competencia.h"
#include "CarreraObstaculos.h"
#include "GestorArchivos.h"
#include <memory>
#include <array>
#include <string>
#include <vector>

class Juego {
private:
    enum class Pantalla { Menu, Configuracion, Cinematica, Carrera, Resultados };
    Pantalla pantalla_ = Pantalla::Menu;
    std::unique_ptr<Competencia> competencia_;
    bool obstaculos_ = false;
    std::unique_ptr<CarreraObstaculos> carreraObstaculos_;
    bool multijugador_ = false;
    bool disciplinaObstaculos_ = false;
    Disciplina disciplinaElegida_ = Disciplina::Atletismo;
    int cantidadJugadores_ = 2, nombreActivo_ = 0;
    std::array<std::string,3> nombres_{};
    std::array<std::unique_ptr<CarreraObstaculos>,3> carrerasMulti_;
    std::array<RenderTexture2D,3> vistas_{};
    std::vector<std::string> nombresActivos() const;
    void elegirDisciplina(Disciplina disciplina, bool obstaculos);
    float tiempoCinematica_ = 0.0f;
    GestorArchivos archivos_{"records.csv"};
    void iniciar(Disciplina disciplina);
    void iniciarObstaculos();
    void actualizar();
    void dibujar() const;
public:
    void ejecutar();
};
