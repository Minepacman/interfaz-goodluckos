// Estilo Switch: fila de mosaicos grandes con borde luminoso, botones redondos debajo
// y una rejilla con todos los juegos de la categoria. Tema claro u oscuro.
#include "base.h"

constexpr float T = 188, HUECO = 12, X0 = 44, Y0 = 108;          // fila de inicio
constexpr float GT = 138, GHUECO = 12, GX0 = 26, GY0 = 74, GPASO = 150;   // rejilla
constexpr int COLS = 4;
constexpr float REJ_ARRIBA = 64, REJ_ABAJO = 428;

struct Boton { Icono icono; const char* nombre; Uint32 color; };
static const Boton kBotones[] = {
    {I_TODOS, "Biblioteca", 0xE5484D}, {I_ESTRELLA, "Favoritos", 0xF0A52B},
    {I_ENGRANAJE, "Ajustes", 0x7B8089}, {I_ENCENDIDO, "Apagar", 0x7B8089},
};
constexpr int N_BOTONES = 4;

static Color pulso(const App& a, const Paleta& p) {
    float s = .5f + .5f * std::sin(a.tAmbiente * 3.4f);
    return mezcla(p.resalte, mezcla(p.resalte, rgb(0xFFFFFF), .55f), s);
}

static void marco(const App& a, const Paleta& p, float x, float y, float w, float h, float r) {
    Color c = pulso(a, p);
    graf::halo(x - 6, y - 6, w + 12, h + 12, r + 3, 9, conAlfa(c, .55f));
    graf::rborde(x - 7, y - 7, w + 14, h + 14, r + 4, 4, c);
}

static void estrella(float x, float y) {
    graf::circulo(x, y, 12, rgb(0x000000, .55f));
    graf::icono(I_ESTRELLA, x, y, 15, rgb(0xFFD25A));
}

static void cabecera(App& a, const Paleta& p, const Categoria& c, bool rejilla) {
    using namespace graf;
    circulo(42, 34, 18, p.panel);
    anillo(42, 34, 18, 2, conAlfa(p.texto, .12f));
    if (c.consola >= 0) consola(c.consola, c.color, 26, 22, 32, 24);
    else icono(c.icono, 42, 34, 22, p.acento);
    float x = 70 + texto(c.nombre, 70, 23, 18, p.texto, IZQ, 280);
    int n = (int)c.ents.size();
    if (n > 0)      // cuantos hay en la categoria, siempre a la vista
    {
        bool rec = rejilla && c.sel < c.recientes;      // en los ultimos abiertos de la consola: un reloj, que cabe siempre
        if (rec) { icono(I_RELOJ, x + 18, 34, 14, p.acento); x += 18; }
        int de = rec ? c.recientes : n - c.recientes, va = c.sel + 1 - (rec ? 0 : c.recientes);
        x += 10 + texto(rejilla ? std::to_string(va) + " / " + std::to_string(de) : std::to_string(de), x + 10, 27, 13, p.tenue);
    }
    // Recordatorio de que L1 y R1 cambian de categoria.
    for (const char* b : {"L1", "R1"}) {
        x += 10;
        rborde(x, 24, 30, 20, 10, 2, conAlfa(p.tenue, .7f));
        texto(b, x + 15, 34 - altoTexto(11) / 2.f, 11, p.tenue, CENTRO, 0, true);
        x += 30;
    }
    dibEstado(a, 612, 34, p.texto, 15);
}

static void pie(const Paleta& p, const char* ok, bool volver, const std::string& titulo, bool juego = true, bool opciones = true) {
    using namespace graf;
    rect(24, 430, ANCHO - 48, 1, p.linea);
    std::vector<Pista> ps{{"SELECT", TR("Buscar"), 4}};
    if (juego && opciones) ps.push_back({"Y", TR("Opciones"), 1});
    if (juego) ps.push_back({"X", TR("Favorito"), 3});
    if (volver) ps.push_back({"B", TR("Volver"), 5});
    ps.push_back({"A", ok, 6});
    float x = dibPistas(ps, 612, 455, p.texto, p.fondo, titulo.empty() ? 76 : 300);      // el titulo necesita su sitio
    if (!titulo.empty()) texto(titulo, 28, 455 - altoTexto(16) / 2.f, 16, p.acento, IZQ, (int)(x - 28), true);
    else icono(I_MANDO, 46, 455, 30, conAlfa(p.tenue, .8f));
}

static void rejilla(App& a, const Paleta& p) {
    using namespace graf;
    Categoria& c = cat::C[a.cat];
    int n = (int)c.ents.size();
    cabecera(a, p, c, true);
    rect(24, 62, ANCHO - 48, 1, p.linea);

    float alto = REJ_ABAJO - REJ_ARRIBA;
    float filaY = (c.sel / COLS) * GPASO;
    if (a.swRejObj < 0) { a.swRejObj = std::max(0.f, filaY - GPASO); a.swRejScroll = a.swRejObj; }
    if (filaY - a.swRejObj < 0) a.swRejObj = filaY;
    if (filaY + GT - a.swRejObj > alto - 22) a.swRejObj = filaY + GT - (alto - 22);
    a.animando |= acercar(a.swRejScroll, a.swRejObj, a.dt, 15);

    SDL_Rect clip{0, (int)REJ_ARRIBA, ANCHO, (int)alto};
    SDL_RenderSetClipRect(R, &clip);
    int f0 = std::max(0, (int)(a.swRejScroll / GPASO) - 1);
    for (int i = f0 * COLS; i < n && i < (f0 + 5) * COLS; ++i) {
        float x = GX0 + (i % COLS) * (GT + GHUECO), y = GY0 + (i / COLS) * GPASO - a.swRejScroll;
        if (y > REJ_ABAJO || y + GT < REJ_ARRIBA) continue;
        Entrada& e = cat::E[c.ents[i]];
        bool cargando = false;
        dibPortada(e, x, y, GT, GT, true, 1, &cargando);
        if (cargando) a.animando = true;
        if (estado::esFavorito(e.clave())) estrella(x + GT - 17, y + 17);
        if (i == c.sel) marco(a, p, x, y, GT, GT, 2);
    }
    SDL_RenderSetClipRect(R, nullptr);
    if (n == 0) texto(TR("No hay nada en esta categoría"), ANCHO / 2, 230, 18, p.tenue, CENTRO);

    int filas = (n + COLS - 1) / COLS;
    float total = filas * GPASO;
    if (total > alto) {                       // barra de posicion
        float th = std::max(24.f, alto * alto / total), ty = REJ_ARRIBA + (alto - th) * std::clamp(a.swRejScroll / (total - alto), 0.f, 1.f);
        rrect(630, REJ_ARRIBA + 4, 4, alto - 8, 2, conAlfa(p.texto, .10f));
        rrect(630, ty + 4, 4, th - 8, 2, conAlfa(p.texto, .45f));
    }
    Entrada* e = a.actual();
    std::string titulo = !e ? "" : esCarpeta(e) ? e->visible + "  ·  " + e->desc : e->visible;
    pie(p, TR("Abrir"), true, titulo, !esCarpeta(e), false);   // sin la pista de Y: deja sitio al titulo
}

void swDibujar(App& a, bool vp) {
    using namespace graf;
    Paleta p = paleta(a);
    rect(0, 0, ANCHO, ALTO, p.fondo);
    if (a.swRejilla && !vp) { rejilla(a, p); return; }

    Categoria& c = cat::C[a.cat];
    int n = (int)c.ents.size(), m = filaInicio(c);
    cabecera(a, p, c, false);
    int fila = std::clamp(a.swFila, 0, std::max(0, m - 1));

    // La fila se desplaza lo justo para que el mosaico elegido quede a la vista.
    float xa = fila * (T + HUECO);
    if (xa - a.swObj < 0) a.swObj = xa;
    if (xa - a.swObj > ANCHO - 2 * X0 - T) a.swObj = xa - (ANCHO - 2 * X0 - T);
    if (vp) a.swScroll = a.swObj; else a.animando |= acercar(a.swScroll, a.swObj, a.dt, 15);

    bool focoFila = vp || a.swFoco == 0;
    for (int i = 0; i < m; ++i) {
        float x = X0 + i * (T + HUECO) - a.swScroll;
        if (x > ANCHO || x + T < 0) continue;
        bool todos = n > FILA_MAX && i == FILA_MAX;
        if (todos) {
            rrect(x, Y0, T, T, 6, p.panel);
            circulo(x + T / 2, Y0 + 78, 36, conAlfa(p.texto, .08f));
            icono(I_TODOS, x + T / 2, Y0 + 78, 34, p.acento);
            texto(TR("Ver todo"), x + T / 2, Y0 + 126, 16, p.texto, CENTRO);
            texto(a.cat == cat::TODO || c.id == "consolas" ? std::to_string(n) : cuantosJuegos(n), x + T / 2, Y0 + 148, 13, p.tenue, CENTRO);
        } else {
            Entrada& e = cat::E[c.ents[i]];
            bool cargando = false;
            dibPortada(e, x, Y0, T, T, true, 1, &cargando);
            if (cargando && !vp) a.animando = true;
            if (estado::esFavorito(e.clave())) estrella(x + T - 19, Y0 + 19);
        }
        if (i == fila && focoFila) {
            marco(a, p, x, Y0, T, T, todos ? 6 : 2);
            const Entrada* el = todos ? nullptr : &cat::E[c.ents[i]];
            std::string titulo = !el ? (a.cat == cat::TODO ? c.nombre : c.id == "consolas" ? std::string(TR("Todas las consolas")) : rellena(TR("Todos los juegos de {}"), {c.nombre}))
                               : esCarpeta(el) ? el->visible + "  ·  " + el->desc : el->visible;
            int w = std::min(anchoTexto(titulo, 20), ANCHO - 48);
            texto(titulo, std::clamp(x - 2, 24.f, (float)(ANCHO - 24 - w)), 70, 20, p.acento, IZQ, ANCHO - 48);
        }
    }
    if (m == 0) {
        const char* msg = vacioMsg(a);
        rborde(X0, Y0, ANCHO - 2 * X0, T, 8, 2, conAlfa(p.tenue, .35f));
        icono(c.icono, ANCHO / 2, Y0 + 70, 44, conAlfa(p.tenue, .7f));
        texto(msg, ANCHO / 2, Y0 + 108, 17, p.tenue, CENTRO);
    }

    // Botones redondos.
    const float D = 56, SEP = 34, CYB = 352;
    float bx = (ANCHO - (N_BOTONES * D + (N_BOTONES - 1) * SEP)) / 2 + D / 2;
    for (int i = 0; i < N_BOTONES; ++i) {
        float cx = bx + i * (D + SEP);
        halo(cx - D / 2, CYB - D / 2 + 2, D, D, D / 2, 6, rgb(0x000000, p.oscuro ? .30f : .13f));
        circulo(cx, CYB, D / 2, p.panel);
        Color ci = i >= 2 ? (p.oscuro ? rgb(0xD0D0D6) : rgb(0x55595F)) : rgb(kBotones[i].color);
        icono(kBotones[i].icono, cx, CYB, 26, ci);
        if (!vp && a.swFoco == 1 && i == a.swBoton) {
            Color cpul = pulso(a, p);
            halo(cx - D / 2 - 5, CYB - D / 2 - 5, D + 10, D + 10, D / 2 + 5, 8, conAlfa(cpul, .5f));
            anillo(cx, CYB, D / 2 + 6, 4, cpul);
            texto(TR(kBotones[i].nombre), cx, CYB + D / 2 + 13, 15, p.acento, CENTRO);
        }
    }
    bool enBotones = a.swFoco == 1 && !vp;
    pie(p, enBotones ? TR("Elegir") : TR("Abrir"), dentroConsola(a) && !vp, "", !enBotones && fila < std::min(n, FILA_MAX) && !esCarpeta(a.actual()));
}

void swEntrada(App& a, Accion ac) {
    Categoria& c = cat::C[a.cat];
    int n = (int)c.ents.size();
    if (a.swRejilla) {
        int paso = a.repeticion > 30 ? 3 : 1;
        auto mover = [&](int d) { if (n > 0) c.sel = std::clamp(c.sel + d, 0, n - 1); };
        switch (ac) {
        case A_IZQ:    mover(-1); break;
        case A_DER:    mover(1); break;
        case A_ARRIBA: if (c.sel >= COLS) mover(-COLS * paso); break;
        case A_ABAJO:  if (c.sel / COLS < (n - 1) / COLS) mover(COLS * paso); break;
        case A_L:      moverCategoria(a, -1); a.swRejilla = true; break;
        case A_R:      moverCategoria(a, 1); a.swRejilla = true; break;
        case A_OK:     if (n > 0) abrir(a, c.ents[c.sel]); break;
        case A_FAV:    alternarFavorito(a); break;
        case A_OPC:    abrirOpciones(a); break;
        case A_AJUSTES: capaAbrir(a, CAPA_AJUSTES); break;
        case A_ATRAS: {
            if (salirConsola(a)) break;      // de una consola se vuelve a la lista de consolas, no a su fila
            a.swRejilla = false;
            int m = filaInicio(c);
            a.swFila = std::min(c.sel, std::max(0, m - 1));
            a.swFoco = 0;
            break;
        }
        default: break;
        }
        return;
    }
    int m = filaInicio(c);
    a.swFila = std::clamp(a.swFila, 0, std::max(0, m - 1));
    bool enTodos = n > FILA_MAX && a.swFila == FILA_MAX;
    auto sincroniza = [&]() { if (a.swFila < std::min(n, FILA_MAX)) c.sel = a.swFila; };
    auto abrirRejilla = [&]() { a.swRejilla = true; a.swRejObj = a.swRejScroll = -1; };
    if (a.swFoco == 0) {
        switch (ac) {
        case A_IZQ:   if (a.swFila > 0) --a.swFila; sincroniza(); break;
        case A_DER:   if (a.swFila < m - 1) ++a.swFila; sincroniza(); break;
        case A_ABAJO: a.swFoco = 1; break;
        case A_L:     moverCategoria(a, -1); break;
        case A_R:     moverCategoria(a, 1); break;
        case A_OK:
            if (enTodos) { if (c.sel < FILA_MAX) c.sel = FILA_MAX; abrirRejilla(); }
            else if (n > 0) { sincroniza(); abrir(a, c.ents[c.sel]); }
            break;
        case A_FAV:   if (!enTodos && n > 0) { sincroniza(); alternarFavorito(a); } break;
        case A_OPC:   if (!enTodos && n > 0) { sincroniza(); abrirOpciones(a); } break;
        case A_ATRAS: if (!salirConsola(a)) { a.swFila = 0; sincroniza(); } break;
        case A_AJUSTES: capaAbrir(a, CAPA_AJUSTES); break;
        default: break;
        }
        return;
    }
    switch (ac) {
    case A_IZQ:    if (a.swBoton > 0) --a.swBoton; break;
    case A_DER:    if (a.swBoton < N_BOTONES - 1) ++a.swBoton; break;
    case A_ARRIBA: case A_ATRAS: a.swFoco = 0; break;
    case A_L:      moverCategoria(a, -1); break;
    case A_R:      moverCategoria(a, 1); break;
    case A_AJUSTES: capaAbrir(a, CAPA_AJUSTES); break;
    case A_OK:
        switch (a.swBoton) {
        case 0:      // Biblioteca: la lista completa, no la categoria en la que se estuviera
            irCategoria(a, cat::TODO);
            a.swFoco = 0;
            abrirRejilla();
            break;
        case 1: irCategoria(a, cat::FAVORITOS); a.swFoco = 0; break;
        case 2: capaAbrir(a, CAPA_AJUSTES); break;
        case 3: abrirEnergia(a); break;
        }
        break;
    default: break;
    }
}
