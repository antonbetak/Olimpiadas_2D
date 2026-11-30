#include "Juego.h"
#include "raylib.h"
#include "Corredor.h"
#include "Nadador.h"
#include <cmath>
#include <algorithm>

namespace {
constexpr Color BG{10, 18, 34, 255};
constexpr Color PANEL{20, 34, 57, 255};
constexpr Color TEXT{236, 244, 255, 255};
constexpr Color MUTED{151, 170, 193, 255};
constexpr Color CYAN{69, 212, 233, 255};
constexpr Color GOLD2{255, 202, 91, 255};

void textoCentrado(const char* s, int y, int size, Color c) {
    DrawText(s, (1100 - MeasureText(s, size))/2, y, size, c);
}
void boton(Rectangle r, Color fill, const char* titulo, const char* subtitulo, int numero) {
    bool hover = CheckCollisionPointRec(GetMousePosition(), r);
    if (hover) { fill.r = (unsigned char)std::min(255, (int)fill.r + 25); fill.g = (unsigned char)std::min(255, (int)fill.g + 25); fill.b = (unsigned char)std::min(255, (int)fill.b + 25); }
    DrawRectangleRounded({r.x + 5, r.y + 7, r.width, r.height}, .22f, 12, Color{5, 12, 24, 160});
    DrawRectangleRounded(r, .22f, 12, fill);
    DrawRectangleRoundedLinesEx(r, .22f, 12, hover ? 3 : 2, Color{255, 255, 255, hover ? (unsigned char)160 : (unsigned char)65});
    int cx = (int)(r.x+52), cy = (int)(r.y+r.height/2);
    DrawCircle(cx, cy, 29, Color{255,255,255,35});
    const char* n = TextFormat("%d", numero);
    DrawText(n, cx - MeasureText(n, 28)/2, cy - 14, 28, WHITE);
    DrawText(titulo, (int)r.x+100, (int)r.y+20, 28, WHITE);
    DrawText(subtitulo, (int)r.x+101, (int)r.y+57, 17, Color{229,238,252,220});
    DrawText(">", (int)(r.x+r.width-48), (int)r.y+26, 30, WHITE);
}
void fondoMenu(float t) {
    ClearBackground(Color{10, 24, 48, 255});
    DrawRectangleGradientV(0, 0, 1100, 740, Color{19,48,83,255}, Color{7,17,34,255});
    DrawCircleGradient({905, 108}, 180, Color{255,199,115,90}, Color{255,199,115,0});
    DrawCircle(905,108,34,Color{255,217,150,190});
    // Gradas, luces y publico animado forman un estadio al atardecer.
    DrawRectangle(0, 262, 1100, 230, Color{12,28,48,255});
    for (int row=0; row<7; ++row) {
        DrawLine(0, 285+row*28, 1100, 285+row*28, Color{87,125,154,45});
        for (int col=0; col<55; ++col) {
            int x=col*21+(row%2)*10;
            float brillo = 0.5f + 0.5f*std::sin(t*1.8f+col*0.7f+row);
            DrawCircle(x, 275+row*28, 2.5f, Color{120,195,218,(unsigned char)(60+brillo*100)});
        }
    }
    for (int i=0; i<4; ++i) {
        int x=90+i*310;
        DrawLineEx({(float)x,115},{(float)x,270},4,Color{86,120,142,150});
        DrawRectangle(x-34,108,68,9,Color{158,203,216,180});
        for (int j=0;j<5;++j) DrawCircle(x-26+j*13,112,3,Color{255,242,198,230});
    }
    DrawRectangle(0, 482, 1100, 258, Color{100,48,52,255});
    for (int i=0;i<5;++i) DrawLineEx({0.0f,500.0f+i*54},{1100.0f,500.0f+i*54},2,Color{255,236,217,80});
    // Oscurecer el centro mantiene el texto legible sobre el escenario.
    DrawRectangle(0,0,1100,740,Color{4,13,28,105});
    for (int i=0;i<5;++i) {
        const Color colores[5]={{89,176,243,210},{246,213,86,210},{235,239,245,210},{103,210,161,210},{238,112,105,210}};
        DrawCircleLines(452+i*48, 105+(i%2)*18, 20, colores[i]);
        DrawCircleLines(453+i*48, 105+(i%2)*18, 20, colores[i]);
    }
}
void fondo() {
    ClearBackground(BG);
    DrawCircleGradient({160, 140}, 360, Color{35, 84, 145, 115}, BG);
    DrawCircleGradient({980, 650}, 350, Color{24, 118, 121, 86}, BG);
    for (int i=0; i<12; ++i) {
        int x = i*110-100;
        DrawLine(x, 0, x+370, 740, Color{90, 145, 183, 17});
    }
}
void medalla(int puesto, int y) {
    Color c = puesto == 1 ? GOLD2 : (puesto == 2 ? Color{201,216,230,255} : Color{204,142,99,255});
    DrawTriangle({537.0f,(float)y-25}, {547.0f,(float)y+7}, {555.0f,(float)y-25}, Color{71,132,202,255});
    DrawTriangle({555.0f,(float)y-25}, {564.0f,(float)y+7}, {573.0f,(float)y-25}, Color{109,82,197,255});
    DrawCircle(555,y,32,c);
    DrawCircleLines(555,y,27,Color{255,255,255,155});
    DrawText(TextFormat("%d",puesto), 547,y-16,31,BG);
}
}

std::vector<std::string> Juego::nombresActivos() const {
    std::vector<std::string> resultado;
    for (int i=0;i<cantidadJugadores_;++i) resultado.push_back(nombres_[i].empty() ? "JUGADOR " + std::to_string(i+1) : nombres_[i]);
    return resultado;
}
void Juego::elegirDisciplina(Disciplina disciplina, bool obstaculos) {
    disciplinaElegida_ = disciplina; disciplinaObstaculos_ = obstaculos;
    if (multijugador_) { nombreActivo_ = 0; pantalla_ = Pantalla::Configuracion; }
    else if (obstaculos) iniciarObstaculos(); else iniciar(disciplina);
}
void Juego::iniciar(Disciplina disciplina) {
    obstaculos_ = false;
    carreraObstaculos_.reset();
    competencia_ = std::make_unique<Competencia>(disciplina, multijugador_ ? nombresActivos() : std::vector<std::string>{});
    tiempoCinematica_ = 0.0f;
    pantalla_ = Pantalla::Cinematica;
}
void Juego::iniciarObstaculos() {
    obstaculos_ = true;
    competencia_.reset();
    if (multijugador_) {
        carreraObstaculos_.reset();
        for (auto& carrera : carrerasMulti_) carrera = std::make_unique<CarreraObstaculos>();
    } else carreraObstaculos_ = std::make_unique<CarreraObstaculos>();
    tiempoCinematica_ = 0;
    pantalla_ = Pantalla::Cinematica;
}
void Juego::actualizar() {
    if (pantalla_ == Pantalla::Menu) {
        if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), {245, 300, 610, 82}))) elegirDisciplina(Disciplina::Atletismo, false);
        else if (IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), {245, 395, 610, 82}))) elegirDisciplina(Disciplina::Natacion, false);
        else if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), {245,490,610,82}))) elegirDisciplina(Disciplina::Atletismo, true);
        else if (IsKeyPressed(KEY_FOUR)) multijugador_ = !multijugador_;
    } else if (pantalla_ == Pantalla::Configuracion) {
        if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT)) { cantidadJugadores_ = cantidadJugadores_ == 2 ? 3 : 2; nombreActivo_ = std::min(nombreActivo_, cantidadJugadores_-1); }
        if (IsKeyPressed(KEY_TAB)) nombreActivo_ = (nombreActivo_+1)%cantidadJugadores_;
        int letra; while ((letra = GetCharPressed()) > 0) if (letra >= 32 && letra <= 126 && nombres_[nombreActivo_].size() < 12) nombres_[nombreActivo_] += (char)letra;
        if (IsKeyPressed(KEY_BACKSPACE) && !nombres_[nombreActivo_].empty()) nombres_[nombreActivo_].pop_back();
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) for (int i=0;i<cantidadJugadores_;++i) if (CheckCollisionPointRec(GetMousePosition(), {330.0f, 285.0f+i*70, 440, 55})) nombreActivo_=i;
        if (IsKeyPressed(KEY_ENTER)) { if (disciplinaObstaculos_) iniciarObstaculos(); else iniciar(disciplinaElegida_); }
    } else if (IsKeyPressed(KEY_M)) {
        competencia_.reset();
        carreraObstaculos_.reset();
        pantalla_ = Pantalla::Menu;
    } else if (pantalla_ == Pantalla::Cinematica) {
        tiempoCinematica_ += GetFrameTime();
        if (tiempoCinematica_ >= (multijugador_ ? 15.0f : 7.0f) || IsKeyPressed(multijugador_ ? KEY_ENTER : KEY_SPACE)) pantalla_ = Pantalla::Carrera;
    } else if (pantalla_ == Pantalla::Carrera) {
        if (obstaculos_) {
            if (multijugador_) {
                bool terminado = true;
                for (int i=0;i<3;++i) { carrerasMulti_[i]->actualizar(GetFrameTime(), i<cantidadJugadores_ ? i+1 : -1); terminado &= carrerasMulti_[i]->terminada(); }
                if (terminado) pantalla_ = Pantalla::Resultados;
            } else {
                carreraObstaculos_->actualizar(GetFrameTime());
                if (carreraObstaculos_->terminada()) pantalla_ = Pantalla::Resultados;
            }
        } else {
        competencia_->actualizar(GetFrameTime());
        if (competencia_->finalizada()) {
            if (!multijugador_) archivos_.guardar(competencia_->disciplina(), competencia_->jugador().tiempoLlegada(),
                              competencia_->posicionJugador(), competencia_->aciertos(), competencia_->errores());
            pantalla_ = Pantalla::Resultados;
        }
        }
    } else if (pantalla_ == Pantalla::Resultados) {
        if (IsKeyPressed(KEY_R)) { if (obstaculos_) iniciarObstaculos(); else iniciar(competencia_->disciplina()); }
    }
}
void Juego::dibujar() const {
    if (pantalla_ == Pantalla::Carrera && obstaculos_ && multijugador_) {
        for (int i=0;i<3;++i) { BeginTextureMode(vistas_[i]); carrerasMulti_[i]->dibujar(); EndTextureMode(); }
    }
    BeginDrawing();
    if (pantalla_ == Pantalla::Menu) {
        fondoMenu((float)GetTime());
        DrawText("OLYMPIC / 2D", 45, 30, 20, CYAN);
        DrawText("PROYECTO POO", 905, 30, 16, MUTED);
        textoCentrado("OLIMPIADAS", 105, 60, TEXT);
        textoCentrado("CHALLENGE 2D", 173, 36, GOLD2);
        textoCentrado("ELIGE TU DISCIPLINA", 242, 23, MUTED);
        boton({245, 300, 610, 82}, Color{29, 105, 113, 255}, "ATLETISMO", "100 metros  |  A  S  D  F", 1);
        boton({245, 395, 610, 82}, Color{36, 74, 153, 255}, "NATACION", "50 metros  |  RITMO + RESPIRACION", 2);
        boton({245,490,610,82}, Color{145,75,54,255}, "OBSTACULOS", "PLATAFORMAS  |  SALTA Y RECOGE MEDALLAS", 3);
        textoCentrado("PRESIONA 1, 2 O 3, O HAZ CLIC PARA EMPEZAR", 602, 20, TEXT);
        textoCentrado(multijugador_ ? "4: MODO MULTIJUGADOR (ACTIVADO)" : "4: ACTIVAR MULTIJUGADOR LOCAL", 638, 19, GOLD2);
        DrawRectangle(0, 721, 1100, 19, Color{7, 14, 25, 255});
    } else if (pantalla_ == Pantalla::Configuracion) {
        fondo();
        textoCentrado("MULTIJUGADOR LOCAL", 65, 42, TEXT);
        textoCentrado(TextFormat("JUGADORES: %d   < / > PARA CAMBIAR", cantidadJugadores_), 145, 25, GOLD2);
        textoCentrado(cantidadJugadores_ == 2 ? "SE AGREGA UN RIVAL CPU" : "TRES PERSONAS EN LA MISMA COMPUTADORA", 195, 19, MUTED);
        for (int i=0;i<cantidadJugadores_;++i) {
            Rectangle r{330.0f,285.0f+i*70,440,55};
            DrawRectangleRounded(r,.15f,8,PANEL);
            DrawRectangleRoundedLinesEx(r,.15f,8,2,i==nombreActivo_ ? CYAN : MUTED);
            DrawText(TextFormat("J%d: %s%s",i+1,nombres_[i].c_str(),i==nombreActivo_ ? "_" : ""),350,(int)r.y+16,22,TEXT);
        }
        textoCentrado("ESCRIBE LOS NOMBRES  |  TAB O CLIC: CAMBIAR", 530, 19, MUTED);
        textoCentrado("ENTER: CONTINUAR", 590, 25, GOLD2);
    } else if (pantalla_ == Pantalla::Cinematica) {
        bool agua = !obstaculos_ && competencia_->disciplina() == Disciplina::Natacion;
        float t = tiempoCinematica_;
        fondoMenu(t);
        if (agua) {
            DrawRectangleGradientV(0,250,1100,490, Color{13,86,125,255}, Color{4,34,67,255});
            for (int i=0; i<9; ++i) {
                float y=300.0f+i*52;
                DrawLineEx({0,y},{1100,y},2,Color{119,218,240,80});
                for (int j=0; j<12; ++j) {
                    float x=std::fmod(j*120.0f+t*55.0f+i*30.0f, 1200.0f)-50;
                    DrawLineEx({x,y+20},{x+35,y+18},2,Color{182,239,255,90});
                }
            }
        }
        DrawRectangle(0,0,1100,85,Color{2,8,17,245});
        DrawRectangle(0,655,1100,85,Color{2,8,17,245});
        if (multijugador_) {
            textoCentrado(obstaculos_ ? "CARRERA DE OBSTACULOS" : (agua ? "NATACION" : "ATLETISMO"), 105, 40, GOLD2);
            const char* carrera[] = {"A S D F", "H J K L", "FLECHAS"};
            const char* natacion[] = {"F: BRAZADA   G: RESPIRAR", "J: BRAZADA   K: RESPIRAR", "DERECHA: BRAZADA   ABAJO: RESPIRAR"};
            const char* obstaculos[] = {"A / D: MOVER   W: SALTAR", "H / L: MOVER   I: SALTAR", "IZQUIERDA / DERECHA: MOVER   ARRIBA: SALTAR"};
            for (int i=0;i<cantidadJugadores_;++i) {
                int y=210+i*100;
                DrawText(TextFormat("J%d  %s",i+1,nombresActivos()[i].c_str()),150,y,24,TEXT);
                DrawText(obstaculos_ ? obstaculos[i] : (agua ? natacion[i] : carrera[i]),150,y+36,22,CYAN);
            }
            if (cantidadJugadores_ == 2) textoCentrado("EL TERCER PARTICIPANTE ES CPU", 540, 20, MUTED);
            textoCentrado("ENTER: EMPEZAR", 590, 24, GOLD2);
        } else if (t < 2.3f) {
            textoCentrado("EL ESTADIO ESTA LISTO", 210, 36, TEXT);
            textoCentrado(obstaculos_ ? "SALTA. ESQUIVA. LLEGA A LA META." : (agua ? "UNA PISCINA. UNA OPORTUNIDAD." : "UNA PISTA. UNA OPORTUNIDAD."), 275, 22, GOLD2);
        } else if (t < 4.7f) {
            textoCentrado(obstaculos_ ? "OBSTACULOS" : (agua ? "NATACION" : "ATLETISMO"), 160, 58, TEXT);
            textoCentrado(obstaculos_ ? "LA GRAN CARRERA" : (agua ? "50 METROS" : "100 METROS"), 230, 30, GOLD2);
            if (obstaculos_) {
                DrawRectangle(260, 470, 580, 18, Color{137,193,100,255});
                DrawRectangle(650, 410, 35, 60, Color{231,105,74,255});
                DrawCircle(530, 360, 15, GOLD);
            }
            for (int i=0;i<(obstaculos_ ? 1 : 3);++i) {
                float x=(obstaculos_ ? 420.0f : 330.0f+i*220.0f) + std::sin(t*2+i)*8;
                Color c=i==0 ? GOLD2 : (i==1 ? Color{118,239,183,255} : Color{255,127,125,255});
                if (agua) { Nadador nadador("", false); nadador.actualizar(t); nadador.dibujar({x,425}, c); }
                else { Corredor corredor("", false); corredor.actualizar(t); corredor.dibujar({x,425}, c); }
                DrawText(i==0 ? "TU" : (i==1 ? "RAPIDO" : "RITMICO"), (int)x-30, 480, 18, TEXT);
            }
        } else {
            int cuenta = std::max(1, 3-(int)(t-4.7f));
            textoCentrado("PREPARADOS", 225, 38, TEXT);
            textoCentrado(TextFormat("%d", cuenta), 310, 100, GOLD2);
            textoCentrado(obstaculos_ ? "A / D: MOVER  |  ESPACIO: SALTAR" : (agua ? "ESPACIO EN VERDE / B RESPIRA" : "ACERTA LAS LETRAS / CUIDA TU RESISTENCIA"), 475, 20, TEXT);
        }
        DrawText(multijugador_ ? "ENTER: EMPEZAR" : "ESPACIO: SALTAR", 840, 687, 18, MUTED);
    } else if (pantalla_ == Pantalla::Carrera) {
        if (obstaculos_ && multijugador_) {
            ClearBackground(BG);
            const Color colores[] = {GOLD2, Color{118,239,183,255}, Color{255,127,125,255}};
            const char* controles[] = {"A / D + W", "H / L + I", "FLECHAS"};
            const auto nombres = nombresActivos();
            for (int i=0;i<3;++i) {
                const int y = 5 + i*244;
                const int escenaY = y+34, escenaAlto = 200;
                const float escalaY = escenaAlto / 330.0f;
                const auto& carrera = *carrerasMulti_[i];
                // Cada franja muestra el area de juego completa y tiene su propio encabezado.
                BeginScissorMode(6, escenaY, 1088, escenaAlto);
                DrawTexturePro(vistas_[i].texture, {0,0,1100,-740},
                               {0.0f, escenaY-240*escalaY, 1100, 740*escalaY}, {0,0}, 0, WHITE);
                EndScissorMode();
                DrawRectangle(6,y,1088,34,Color{16,34,54,255});
                DrawRectangle(6,y,7,234,colores[i]);
                std::string etiqueta = i<cantidadJugadores_ ? "J" + std::to_string(i+1) + "  " + nombres[i] : "CPU";
                DrawText(etiqueta.c_str(), 22,y+8,19,colores[i]);
                DrawText(i<cantidadJugadores_ ? controles[i] : "AUTOMATICO", 300,y+9,16,MUTED);
                DrawText(TextFormat("VIDAS %d   MEDALLAS %d",carrera.vidas(),carrera.medallas()), 485,y+9,16,TEXT);
                DrawRectangleRounded({745.0f,(float)y+11,200,12},.5f,8,Color{55,75,98,255});
                if (carrera.progreso() > 0) DrawRectangleRounded({745.0f,(float)y+11,200*carrera.progreso(),12},.5f,8,colores[i]);
                DrawText(TextFormat("%.0f%%",carrera.progreso()*100), 958,y+8,17,TEXT);
                if (carrera.terminada()) {
                    DrawRectangle(390,escenaY+75,320,50,Color{9,20,38,220});
                    const char* estado = carrera.victoria() ? "META ALCANZADA" : "SIN VIDAS";
                    DrawText(estado,550-MeasureText(estado,24)/2,escenaY+88,24,WHITE);
                }
            }
        } else if (obstaculos_) carreraObstaculos_->dibujar(); else competencia_->dibujar();
    } else if (multijugador_) {
        fondo(); textoCentrado("RESULTADOS", 75, 45, GOLD2);
        std::array<int,3> orden{{0,1,2}};
        std::sort(orden.begin(),orden.end(),[&](int a,int b) {
            if (!obstaculos_) return competencia_->participante(a).tiempoLlegada() < competencia_->participante(b).tiempoLlegada();
            const auto& x=*carrerasMulti_[a]; const auto& y=*carrerasMulti_[b];
            if (x.victoria()!=y.victoria()) return x.victoria();
            return x.victoria() ? x.tiempo()<y.tiempo() : x.distancia()>y.distancia();
        });
        for (int p=0;p<3;++p) {
            int i=orden[p]; std::string nombre = i<cantidadJugadores_ ? nombresActivos()[i] : "CPU";
            DrawRectangleRounded({220.0f,180.0f+p*115,660,90},.15f,8,PANEL);
            DrawText(TextFormat("%d.  %s",p+1,nombre.c_str()),245,200+p*115,26,TEXT);
            if (obstaculos_) DrawText(carrerasMulti_[i]->victoria() ? TextFormat("META  %.2f s",carrerasMulti_[i]->tiempo()) : "SIN VIDAS",620,203+p*115,20,CYAN);
            else DrawText(TextFormat("%.2f s",competencia_->participante(i).tiempoLlegada()),650,203+p*115,22,CYAN);
        }
        textoCentrado("R  REVANCHA             M  MENU", 600, 24, TEXT);
    } else if (obstaculos_) {
        fondo();
        textoCentrado(carreraObstaculos_->victoria() ? "META ALCANZADA" : "SIN VIDAS", 145, 48, TEXT);
        textoCentrado(carreraObstaculos_->victoria() ? "VICTORIA" : "INTENTALO DE NUEVO", 235, 32, GOLD2);
        textoCentrado(TextFormat("MEDALLAS: %d / %d", carreraObstaculos_->medallas(), carreraObstaculos_->totalMedallas()), 340, 30, CYAN);
        textoCentrado(TextFormat("TIEMPO: %.2f s", carreraObstaculos_->tiempo()), 395, 26, TEXT);
        textoCentrado("R  REINTENTAR             M  MENU", 600, 24, TEXT);
    } else {
        fondo();
        int puesto = competencia_->posicionJugador();
        textoCentrado(puesto == 1 ? "VICTORIA" : "DERROTA", 70, 37, TEXT);
        medalla(puesto, 222);
        textoCentrado(puesto == 1 ? "MEDALLA DE ORO" : puesto == 2 ? "MEDALLA DE PLATA" : "MEDALLA DE BRONCE", 280, 28, GOLD2);
        DrawRectangleRounded({260, 349, 580, 188}, .13f, 12, PANEL);
        DrawText(TextFormat("POSICION            %d / 3", puesto), 315, 373, 24, TEXT);
        DrawText(TextFormat("TIEMPO              %.2f s", competencia_->jugador().tiempoLlegada()), 315, 413, 24, TEXT);
        DrawText(TextFormat("ACIERTOS / ERRORES   %d / %d", competencia_->aciertos(), competencia_->errores()), 315, 453, 24, TEXT);
        float mejor = archivos_.mejorTiempo(competencia_->disciplina());
        if (mejor >= 0) textoCentrado(TextFormat("MEJOR REGISTRO: %.2f s", mejor), 558, 22, CYAN);
        textoCentrado("R  REVANCHA             M  MENU", 635, 24, TEXT);
    }
    EndDrawing();
}
void Juego::ejecutar() {
    InitWindow(1100, 740, "Olimpiadas 2D - Proyecto POO");
    for (auto& vista : vistas_) vista = LoadRenderTexture(1100,740);
    SetTargetFPS(60);
    while (!WindowShouldClose()) {
        actualizar();
        dibujar();
    }
    for (auto& vista : vistas_) UnloadRenderTexture(vista);
    CloseWindow();
}
