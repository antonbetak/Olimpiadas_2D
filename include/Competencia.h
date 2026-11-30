#pragma once
#include "Atleta.h"
#include "ControlTeclas.h"
#include <memory>
#include <vector>
#include <array>

enum class Disciplina { Atletismo, Natacion };
class Competencia {
private:
    Disciplina disciplina_;
    float meta_;
    float tiempo_ = 0;
    float proximaRespiracion_ = 0;
    int combo_ = 0;
    int aciertos_ = 0;
    int errores_ = 0;
    bool finalizada_ = false;
    std::vector<std::unique_ptr<Atleta>> atletas_;
    std::vector<float> velocidadesIA_;
    ControlTeclas control_;
    int jugadores_ = 1;
    std::vector<ControlTeclas> controles_;
    std::array<int, 3> aciertosMulti_{}, erroresMulti_{}, combosMulti_{};
    std::array<float, 3> respiracionMulti_{};
public:
    explicit Competencia(Disciplina disciplina, const std::vector<std::string>& nombres = {});
    void actualizar(float dt);
    void dibujar() const;
    bool finalizada() const;
    Disciplina disciplina() const;
    const Atleta& jugador() const;
    int posicionJugador() const;
    int aciertos() const;
    int errores() const;
    float tiempo() const;
    const Atleta& participante(int i) const { return *atletas_.at(i); }
    int jugadores() const { return jugadores_; }
    int posicion(int i) const;
};
