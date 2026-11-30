#include "CarreraObstaculos.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float SUELO = 540, META = 9200;
constexpr Color TINTA{238,248,255,255};
}
CarreraObstaculos::CarreraObstaculos() {
    // Tramos variados, separados para que cada salto tenga espacio de preparacion.
    for (int tramo = 0; tramo < 8; ++tramo) {
        float base = 400.0f + tramo * 1080.0f;
        float variacion = (tramo % 3) * 18.0f;
        if (tramo % 3 != 1) vallas_.push_back({base, 490, 35, 50});
        if (tramo % 3 != 2) vallas_.push_back({base + 380 + variacion, 480, 40, 60});
        if (tramo % 2 == 0) vallas_.push_back({base + 790 - variacion, 485, 38, 55});
        if (tramo % 3 == 1) pinchos_.push_back({base, 518, 75, 22});
        if (tramo % 3 == 2) pinchos_.push_back({base + 380, 518, 75, 22});
        if (tramo % 2 == 1) criaturas_.push_back({base + 790, 505, 38, 35});
        if (tramo % 3 == 0) criaturas_.push_back({base + 1030, 505, 38, 35});
        if (tramo % 3 == 2) martillos_.push_back({base + 650, 0, 42, 45});
        plataformas_.push_back({base + 130, 410, 150, 18});
        plataformas_.push_back({base + 490, 395, 160, 18});
        plataformas_.push_back({base + 875, 415, 140, 18});
        premios_.push_back({{base + 205, 370}});
        premios_.push_back({{base + 570, 355}});
        premios_.push_back({{base + 945, 375}});
        trampolines_.push_back({base + 310, 520, 55, 20});
        if (tramo % 2 == 0) trampolines_.push_back({base + 710, 520, 55, 20});
        if (tramo % 3 != 2) bloques_.push_back({base + 650, 465, 34, 34});
        if (tramo % 2 != 0) bloques_.push_back({base + 975, 455, 34, 45});
    }
}
float CarreraObstaculos::progreso() const { return std::clamp(x_ / META, 0.0f, 1.0f); }
void CarreraObstaculos::actualizar(float dt, int control) {
    if (terminada_) return;
    dt = std::min(dt, 0.05f);
    tiempo_ += dt;
    invulnerable_ = std::max(0.0f, invulnerable_ - dt);
    const int izquierda[] = {KEY_A, KEY_A, KEY_H, KEY_LEFT};
    const int derecha[] = {KEY_D, KEY_D, KEY_L, KEY_RIGHT};
    const int salto[] = {KEY_W, KEY_W, KEY_I, KEY_UP};
    float dx = control < 0 ? 1.0f : (IsKeyDown(derecha[control]) || (control == 0 && IsKeyDown(KEY_RIGHT)) ? 1.0f : 0.0f)
             - (IsKeyDown(izquierda[control]) || (control == 0 && IsKeyDown(KEY_LEFT)) ? 1.0f : 0.0f);
    x_ = std::clamp(x_ + dx * 250.0f * dt, 15.0f, META + 20);
    bool saltar = control >= 0 && (IsKeyPressed(salto[control]) || (control == 0 && (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_UP))));
    if (control < 0 && enSuelo_) {
        auto cerca = [&](Rectangle r) { return r.x + r.width > x_ && r.x - x_ < 55 && r.y + r.height > SUELO - 110; };
        for (auto r : vallas_) saltar = saltar || cerca(r);
        for (auto r : pinchos_) saltar = saltar || cerca(r);
        for (auto r : criaturas_) { r.x += std::sin(tiempo_*1.8f+r.x*.01f)*55; saltar = saltar || cerca(r); }
        for (auto r : bloques_) { r.y += std::sin(tiempo_*2.5f+r.x)*22; saltar = saltar || cerca(r); }
        for (auto r : martillos_) { r.y = 425 + (0.5f+0.5f*std::sin(tiempo_*2.5f+r.x*.01f))*70; saltar = saltar || cerca(r); }
    }
    if (saltar && enSuelo_) {
        velocidadY_ = -620; enSuelo_ = false;
    }
    float pieAnterior = y_ + 30;
    velocidadY_ += 1550 * dt;
    y_ += velocidadY_ * dt;
    enSuelo_ = false;
    float escala = pequeno_ ? 0.65f : 1.0f;
    Rectangle jugador{x_-16*escala, y_+30-58*escala, 32*escala, 58*escala};
    if (y_ + 30 >= SUELO) { y_ = SUELO - 30; velocidadY_ = 0; enSuelo_ = true; }
    for (const auto& p : plataformas_) {
        if (velocidadY_ >= 0 && pieAnterior <= p.y && y_+30 >= p.y && x_+17 > p.x && x_-17 < p.x+p.width) {
            y_ = p.y-30; velocidadY_ = 0; enSuelo_ = true;
        }
    }
    jugador = {x_-16*escala, y_+30-58*escala, 32*escala, 58*escala};
    for (const auto& t : trampolines_) {
        if (CheckCollisionRecs(jugador, t) && velocidadY_ >= 0) { velocidadY_ = -820; enSuelo_ = false; }
    }
    for (const auto& b : bloques_) {
        Rectangle anim = b; anim.y += std::sin(tiempo_ * 2.5f + b.x) * 22;
        if (invulnerable_ <= 0 && CheckCollisionRecs(jugador, anim)) { --vidas_; pequeno_ = true; invulnerable_ = 1.4f; x_ = std::max(30.0f, anim.x-70);
            if (vidas_ <= 0) terminada_ = true;
            break; }
    }
    for (const auto& v : vallas_) {
        if (invulnerable_ <= 0 && CheckCollisionRecs(jugador, v)) {
            --vidas_; pequeno_ = true; invulnerable_ = 1.4f; x_ = std::max(30.0f, v.x-75); y_ = SUELO-30; velocidadY_ = 0;
            if (vidas_ == 0) terminada_ = true;
            break;
        }
    }
    auto chocar = [&](Rectangle peligro) {
        if (invulnerable_ > 0 || !CheckCollisionRecs(jugador, peligro)) return;
        --vidas_; pequeno_ = true; invulnerable_ = 1.4f;
        x_ = std::max(30.0f, peligro.x - 70.0f);
        y_ = SUELO - 30; velocidadY_ = 0;
        if (vidas_ <= 0) terminada_ = true;
    };
    for (const auto& p : pinchos_) chocar(p);
    for (const auto& c : criaturas_) {
        Rectangle anim = c;
        anim.x += std::sin(tiempo_ * 1.8f + c.x * 0.01f) * 55;
        chocar(anim);
    }
    for (const auto& m : martillos_) {
        Rectangle anim = m;
        anim.y = 425 + (0.5f + 0.5f * std::sin(tiempo_ * 2.5f + m.x * 0.01f)) * 70;
        chocar(anim);
    }
    escala = pequeno_ ? 0.65f : 1.0f;
    jugador = {x_-16*escala, y_+30-58*escala, 32*escala, 58*escala};
    for (auto& premio : premios_) {
        if (!premio.recogida && CheckCollisionCircleRec(premio.posicion, 16, jugador)) {
            premio.recogida = true; ++medallas_;
        }
    }
    if (!terminada_ && x_ >= META) { terminada_ = true; victoria_ = true; }
}
void CarreraObstaculos::dibujar() const {
    float camara = std::clamp(x_ - 300, 0.0f, META - 950);
    // Estadio de atletismo: cubierta, gradas, publico y pista.
    DrawRectangleGradientV(0,0,1100,540,Color{55,111,169,255},Color{179,216,222,255});
    DrawCircleGradient({900,145},115,Color{255,237,177,125},Color{255,237,177,0});
    DrawCircle(900,145,32,Color{255,238,189,255});
    DrawRectangle(0,200,1100,27,Color{30,54,82,255});
    DrawRectangle(0,227,1100,9,Color{190,215,226,255});
    for (int i=0; i<10; ++i) {
        float x = i*170.0f-std::fmod(camara*.12f,170.0f);
        DrawLineEx({x,200},{x+65,135},7,Color{54,81,111,255});
        DrawLineEx({x+65,135},{x+160,200},7,Color{54,81,111,255});
        DrawRectangle((int)x+50,128,31,12,Color{245,241,205,255});
    }
    DrawRectangleGradientV(0,236,1100,224,Color{35,62,91,255},Color{56,87,111,255});
    for (int fila=0; fila<8; ++fila) {
        int y = 247 + fila*23;
        DrawLine(0,y+14,1100,y+14,Color{142,175,189,110});
        for (int col=0; col<56; ++col) {
            int x = (int)(col*23 - std::fmod(camara*.28f,23));
            const Color publico[] = {{246,202,137,255},{125,205,214,255},{245,126,116,255},{224,233,238,255},{114,163,208,255}};
            Color color = publico[(col*3+fila*2)%5];
            DrawCircle(x+(fila%2)*9,y,3.5f,color);
            DrawRectangle(x-3+(fila%2)*9,y+4,7,7,color);
        }
    }
    // Pancartas y banderines refuerzan el ambiente de competicion.
    for (int i=0;i<7;++i) {
        float x = i*220.0f-std::fmod(camara*.4f,220.0f)-30;
        DrawRectangleRounded({x,407,150,33},.18f,6,Color{35,98,148,255});
        DrawRectangleRoundedLinesEx({x,407,150,33},.18f,6,2,Color{189,225,239,255});
        DrawText(i%2 ? "ATLETISMO" : "OLIMPIADAS",(int)x+15,416,14,WHITE);
        DrawRectangle((int)x+172,240,3,55,Color{228,238,240,255});
        DrawTriangle({x+175,241},{x+202,249},{x+175,258},i%2 ? Color{249,194,83,255} : Color{246,114,108,255});
    }
    DrawRectangle(0,452,1100,88,Color{50,116,91,255});
    DrawRectangleGradientV(0,452,1100,70,Color{83,160,120,255},Color{45,117,92,255});
    DrawLineEx({0,505},{1100,505},3,Color{195,231,198,170});
    DrawRectangleGradientV(0,540,1100,200,Color{206,95,79,255},Color{125,54,67,255});
    DrawRectangle(0,540,1100,7,Color{255,228,204,255});
    DrawLineEx({0,610},{1100,610},3,Color{255,230,211,160});
    for (int i=0;i<15;++i) {
        int x=(int)(i*110-std::fmod(camara,110));
        DrawRectangle(x,566,52,3,Color{255,228,209,145});
        DrawRectangle(x+42,633,52,3,Color{255,228,209,100});
    }
    for (const auto& p : plataformas_) {
        Rectangle r{p.x-camara,p.y,p.width,p.height};
        DrawRectangleRounded({r.x+5,r.y+6,r.width,r.height},.25f,6,Color{32,39,60,100});
        DrawRectangleRounded(r,.25f,6,Color{42,94,106,255});
        DrawRectangleRoundedLinesEx(r,.25f,6,2,Color{169,232,213,200});
        DrawRectangle((int)r.x+8,(int)r.y+4,(int)r.width-16,3,Color{151,238,200,255});
    }
    for (const auto& v : vallas_) {
        float x=v.x-camara;
        DrawRectangle((int)x+3,(int)v.y+5,(int)v.width,(int)v.height,Color{42,40,51,95});
        DrawRectangle((int)x,(int)v.y,(int)v.width,(int)v.height,Color{239,105,72,255});
        DrawRectangleLines((int)x,(int)v.y,(int)v.width,(int)v.height,Color{255,222,183,255});
        DrawRectangle((int)x,(int)v.y+8,(int)v.width,9,Color{255,240,218,255});
        DrawRectangle((int)x,(int)v.y+31,(int)v.width,9,Color{255,240,218,255});
    }
    for (const auto& t : trampolines_) {
        Rectangle r{t.x-camara,t.y,t.width,t.height};
        DrawRectangleRounded(r,.3f,7,Color{73,210,188,255});
        DrawTriangle({r.x+8,r.y},{r.x+r.width/2,r.y-12},{r.x+r.width-8,r.y},Color{242,239,157,255});
    }
    for (const auto& b : bloques_) {
        float y=b.y+std::sin(tiempo_*2.5f+b.x)*22;
        DrawRectangle((int)(b.x-camara),(int)y,(int)b.width,(int)b.height,Color{113,80,165,255});
        DrawRectangleLines((int)(b.x-camara),(int)y,(int)b.width,(int)b.height,Color{224,176,255,255});
    }
    for (const auto& p : pinchos_) {
        float x = p.x-camara;
        DrawRectangle((int)x, (int)p.y+16, (int)p.width, 6, Color{106,70,89,255});
        for (int i=0;i<3;++i) {
            float izquierda = x + i*p.width/3;
            DrawTriangle({izquierda,p.y+18},{izquierda+p.width/6,p.y},{izquierda+p.width/3,p.y+18},Color{246,222,198,255});
            DrawLineEx({izquierda,p.y+18},{izquierda+p.width/6,p.y},2,Color{133,87,106,255});
        }
    }
    for (const auto& c : criaturas_) {
        float x = c.x + std::sin(tiempo_*1.8f+c.x*.01f)*55-camara;
        float rebote = std::abs(std::sin(tiempo_*5+c.x*.01f))*4;
        DrawEllipse((int)x+19,539,23,5,Color{49,42,54,100});
        DrawEllipse((int)x+19,(int)(c.y+18-rebote),21,18,Color{202,95,128,255});
        DrawCircle((int)x+13,(int)(c.y+14-rebote),4,WHITE);
        DrawCircle((int)x+25,(int)(c.y+14-rebote),4,WHITE);
        DrawCircle((int)x+14,(int)(c.y+14-rebote),2,Color{48,45,69,255});
        DrawCircle((int)x+26,(int)(c.y+14-rebote),2,Color{48,45,69,255});
        DrawLineEx({x+7,c.y+31-rebote},{x+3,c.y+35-rebote},4,Color{107,62,85,255});
        DrawLineEx({x+30,c.y+31-rebote},{x+35,c.y+35-rebote},4,Color{107,62,85,255});
    }
    for (const auto& m : martillos_) {
        float y = 425 + (0.5f + 0.5f*std::sin(tiempo_*2.5f+m.x*.01f))*70;
        float x = m.x-camara;
        DrawLineEx({x+m.width/2,360},{x+m.width/2,y},5,Color{113,82,119,255});
        DrawRectangleRounded({x,y,m.width,m.height},.2f,6,Color{144,85,162,255});
        DrawRectangleRoundedLinesEx({x,y,m.width,m.height},.2f,6,3,Color{244,194,228,255});
        DrawText("!",(int)x+14,(int)y+8,26,WHITE);
    }
    for (const auto& p : premios_) if (!p.recogida) {
        DrawCircleGradient({p.posicion.x-camara,p.posicion.y},29,Color{255,218,85,100},Color{255,218,85,0});
        DrawCircle((int)(p.posicion.x-camara),(int)p.posicion.y,16,GOLD);
        DrawCircleLines((int)(p.posicion.x-camara),(int)p.posicion.y,12,WHITE);
        DrawText("*",(int)(p.posicion.x-camara)-6,(int)p.posicion.y-11,20,WHITE);
    }
    float metaX=META-camara;
    DrawRectangle((int)metaX,315,8,225,WHITE);
    DrawTriangle({metaX+8,315},{metaX+85,338},{metaX+8,360},Color{255,100,86,255});
    if (invulnerable_ <= 0 || (int)(invulnerable_*10)%2==0) {
        float escala = pequeno_ ? 0.65f : 1.0f;
        DrawEllipse((int)(x_-camara), (int)(enSuelo_ ? y_+29 : SUELO-2), 23*escala, 5, Color{29,35,49,100});
        rlPushMatrix();
        rlTranslatef(x_-camara, y_+30, 0);
        rlScalef(escala, escala, 1);
        rlTranslatef(0, -30, 0);
        float x=0, y=0;
        float paso = enSuelo_ && (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D) || IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) ? std::sin(tiempo_*14)*10 : 0;
        DrawLineEx({x-4,y+12},{x-11-paso,y+27},7,Color{30,47,78,255});
        DrawLineEx({x+4,y+12},{x+11+paso,y+27},7,Color{30,47,78,255});
        DrawLineEx({x-13-paso,y+28},{x-3-paso,y+28},5,WHITE);
        DrawLineEx({x+10+paso,y+28},{x+20+paso,y+28},5,WHITE);
        DrawRectangleRounded({x-12,y-10,25,26},.3f,8,Color{255,198,72,255});
        DrawRectangle((int)x-8,(int)y-3,17,5,Color{255,236,188,180});
        DrawLineEx({x-9,y-5},{x-17+paso*.5f,y+8},5,Color{238,175,130,255});
        DrawLineEx({x+10,y-5},{x+17-paso*.5f,y+8},5,Color{238,175,130,255});
        DrawCircle((int)x,(int)y-20,12,Color{248,190,144,255});
        DrawCircleSector({x,y-24},12,190,350,12,Color{34,45,66,255});
        DrawCircle((int)x+5,(int)y-20,2,Color{27,43,58,255});
        rlPopMatrix();
    }
    DrawRectangle(0,0,1100,75,Color{9,28,48,225});
    DrawText("CARRERA DE OBSTACULOS",25,17,25,TINTA);
    DrawText(TextFormat("VIDAS: %d  MEDALLAS: %d/%d  %.1f s",vidas_,medallas_,(int)premios_.size(),tiempo_),430,20,20,TINTA);
    DrawText(pequeno_ ? "PEQUENO" : "GRANDE", 950, 22, 18, TINTA);
    DrawRectangleRounded({18,663,690,48},.25f,8,Color{9,28,48,210});
    DrawText("A / D o FLECHAS: MOVER    ESPACIO: SALTAR    M: MENU",34,678,17,TINTA);
    DrawRectangleRounded({745,675,320,14},.5f,8,Color{20,44,64,210});
    if (x_>0) DrawRectangleRounded({745,675,320*std::min(x_/META,1.0f),14},.5f,8,Color{255,207,94,255});
    DrawText("META",1015,695,15,TINTA);
}
