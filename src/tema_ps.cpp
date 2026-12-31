// Estilo PlayStation: una barra horizontal de categorias cruzada por la lista vertical de juegos,
// sobre un fondo de ondas lentas con el color elegido.
#include "base.h"

struct TemaColor { const char* nombre; Uint32 arriba, abajo; };
static const TemaColor kColores[PS_COLORES] = {
    {"Azul", 0x051535, 0x1B66C4},     {"Violeta", 0x160A33, 0x6B42BD}, {"Verde", 0x04231A, 0x1D8A58},
    {"Rojo", 0x2A080E, 0xB5333D},     {"Naranja", 0x2E1208, 0xCC6C28}, {"Turquesa", 0x04222B, 0x1791A6},
    {"Rosa", 0x2A0922, 0xBB4496},     {"Gris", 0x121419, 0x56606F},
};

Color psTinte(int i) { return rgb(kColores[std::clamp(i, 0, PS_COLORES - 1)].abajo); }
const char* psNombreColor(int i) { return kColores[std::clamp(i, 0, PS_COLORES - 1)].nombre; }

constexpr float CX = 150, CY = 118, PASO_CAT = 104;
constexpr float Y_ARRIBA = 58, Y_SEL = 234, Y_SIG = 306, PASO = 54;

// Cinta ondulada translucida: tres filas de vertices, opaca en el centro y transparente en los bordes.
static void cinta(float t, float base, float amp, float grosor, float vel, float fase, Color c) {
    constexpr int N = 33;
    SDL_Vertex v[N * 3];
    int idx[(N - 1) * 12];
    for (int i = 0; i < N; ++i) {
        float x = i * (ANCHO / (float)(N - 1));
        float y = base + amp * std::sin(x * .0062f + t * vel + fase) + amp * .45f * std::sin(x * .0131f - t * vel * .7f + fase * 1.7f);
        float g = grosor * (.62f + .38f * std::sin(x * .0085f + t * vel * .5f + fase * .6f));
        SDL_Color lleno{c.r, c.g, c.b, c.a}, vacio{c.r, c.g, c.b, 0};
        v[i * 3]     = {{x, y - g}, vacio, {0, 0}};
        v[i * 3 + 1] = {{x, y}, lleno, {0, 0}};
        v[i * 3 + 2] = {{x, y + g * 1.3f}, vacio, {0, 0}};
    }
    int k = 0;
    for (int i = 0; i < N - 1; ++i)
        for (int f = 0; f < 2; ++f) {
            int a = i * 3 + f, b = a + 3;
            idx[k++] = a; idx[k++] = b; idx[k++] = a + 1;
            idx[k++] = a + 1; idx[k++] = b; idx[k++] = b + 1;
        }
    ++graf::llamadas;
    SDL_RenderGeometry(graf::R, nullptr, v, N * 3, idx, k);
}

void psFondo(App& a, bool conArte) {
    using namespace graf;
    const TemaColor& tc = kColores[std::clamp(estado::aj.psColor, 0, PS_COLORES - 1)];
    Color ar = rgb(tc.arriba), ab = rgb(tc.abajo);
    degradado4(0, 0, ANCHO, ALTO, ar, mezcla(ar, ab, .30f), mezcla(ar, ab, .55f), ab);
    if (conArte && a.fondoAlfa > 0.01f) {
        const Arte* f = arte(a.fondoRuta);
        if (f && !f->alfa && f->w >= 200) dibArte(f, 0, 0, ANCHO, ALTO, true, (f->w > 256 ? .24f : .13f) * a.fondoAlfa);   // las pequenas se verian pixeladas
    }
    Color luz = mezcla(ab, rgb(0xFFFFFF), .7f);
    float t = a.tAmbiente;
    cinta(t, 300, 34, 62, .42f, 0.0f, conAlfa(luz, .15f));
    cinta(t, 344, 26, 44, .55f, 2.1f, conAlfa(luz, .11f));
    cinta(t, 388, 30, 70, .33f, 4.4f, conAlfa(luz, .08f));
}

static float yDe(float d) {
    if (d <= -1) return Y_ARRIBA + (d + 1) * PASO;
    if (d < 0) return lerp(Y_SEL, Y_ARRIBA, -d);
    if (d < 1) return lerp(Y_SEL, Y_SIG, d);
    return Y_SIG + (d - 1) * PASO;
}

void psDibujar(App& a, bool vp) {
    using namespace graf;
    auto& C = cat::C;
    Categoria& c = C[a.cat];
    int n = (int)c.ents.size();
    const Color B = rgb(0xFFFFFF);

    const std::vector<int>& V = nivel(a);
    int pos = posNivel(a);
    bool dentro = dentroConsola(a);
    if (!vp) {
        a.animando |= acercar(a.nivelT, 1, a.dt, 9);
        a.animando |= acercar(a.psCat, (float)pos, a.dt, 13);
        a.animando |= acercar(a.psSel, (float)c.sel, a.dt, 17);
        a.animando |= acercar(a.psLista, 1, a.dt, 8);
        // Fondo con la caratula del juego elegido: sale la anterior, y entra la nueva tras una pausa.
        Entrada* e = a.actual();
        std::string quiere = !e ? std::string() : !e->arte.empty() ? cat::arteBanner(*e) : cat::iconoDe(*e);
        if (quiere != a.fondoQuiere) { a.fondoQuiere = quiere; a.fondoDesde = ahora; }
        if (a.fondoRuta != a.fondoQuiere) {
            if (acercar(a.fondoAlfa, 0, a.dt, 12)) a.animando = true;
            else if (ahora - a.fondoDesde > 260) a.fondoRuta = a.fondoQuiere;
            else a.animando = true;
        } else if (!a.fondoRuta.empty()) {
            const Arte* f = arte(a.fondoRuta);
            if (f) a.animando |= acercar(a.fondoAlfa, 1, a.dt, 4);
        }
    }
    float pc = vp ? (float)pos : a.psCat, ps = vp ? (float)c.sel : a.psSel, la = vp ? 1.f : a.psLista, nt = vp ? 1.f : a.nivelT;
    psFondo(a, !vp);

    // Cabecera: categoria, posicion, reloj y bateria.
    float xn = 24;
    if (dentro) {      // dentro de una consola: de donde se viene, y la flecha
        xn += texto(a.vieneDe == "todo" ? TR("Biblioteca") : TR("Consolas"), xn, 11, 17, conAlfa(B, .55f)) + 12;
        icono(I_FLECHA_DER, xn, 22, 11, conAlfa(B, .55f));
        xn += 12;
    }
    xn += texto(c.nombre, xn, 11, 17, conAlfa(B, .95f), IZQ, (int)(400 - xn));
    if (n > 0) texto(posicion(c), xn + 12, 14, 13, conAlfa(B, .55f));
    dibEstado(a, 616, 22, conAlfa(B, .95f), 15);

    // Barra de categorias.
    // Dentro de una consola la barra es la de las consolas, cada una con su dibujo.
    for (int j = 0; j < (int)V.size(); ++j) {
        int i = V[j];
        float x = CX + (j - pc) * PASO_CAT + (1 - nt) * (dentro ? 46 : -46);
        if (x < -70 || x > ANCHO + 70) continue;
        float k = 1 - std::min(1.f, std::fabs(j - pc));
        float tam = 40 + 20 * k, alfa = (.42f + .58f * k) * nt;
        if (C[i].consola >= 0) {
            float w = std::round(64 + 32 * k), h = w * .75f;
            tam = h - 6;
            consola(C[i].consola, C[i].color, std::round(x - w / 2), CY - h / 2, w, h, (.6f + .4f * k) * nt);
        } else icono(C[i].icono, x, CY, tam, conAlfa(B, alfa));
        texto(C[i].corto, x, CY + tam / 2 + 4, 12, conAlfa(B, alfa * .92f), CENTRO, 98, k > .5f);
    }

    // Lista de la categoria.
    if (n == 0) {
        texto(vacioMsg(a), CX - 56, Y_SEL - 12, 18, conAlfa(B, .75f * la));
    }
    int desde = std::max(0, (int)std::floor(ps) - 3), hasta = std::min(n - 1, (int)std::ceil(ps) + 5);
    for (int i = desde; i <= hasta; ++i) {
        float d = i - ps, y = yDe(d);
        if (y < -40 || y > 440) continue;
        float k = 1 - std::min(1.f, std::fabs(d));
        float alfa = d < -1 ? std::clamp(1 - (-d - 1) * 1.7f, 0.f, 1.f) * .42f : d < 0 ? lerp(1, .42f, -d) : lerp(1, .66f, std::min(1.f, d));
        if (y > 400) alfa *= std::clamp((440 - y) / 40.f, 0.f, 1.f);
        alfa *= la;
        if (alfa <= .01f) continue;
        Entrada& e = cat::E[c.ents[i]];
        float w = lerp(60, 112, k), h = w * .75f, x = CX - w / 2;
        bool cargando = false;
        if (sinCaratula(e)) {      // una consola, o un juego sin imagen: el dibujo suelto, como los iconos de la barra
            float cw = std::round(lerp(64, 128, k)), ch = cw * .75f;
            consola(e.consola, e.color, std::round(CX - cw / 2), std::round(y - ch / 2), cw, ch, alfa, &cargando);
        } else dibPortada(e, x, y - h / 2, w, h, false, alfa, &cargando);
        if (cargando && !vp) a.animando = true;
        float tx = CX + w / 2 + 18;
        int maxW = (int)(616 - tx);
        if (k < .99f) texto(e.visible, tx, y - 12, 18, conAlfa(B, alfa * (1 - k)), IZQ, maxW);
        if (k > .01f) {
            texto(e.visible, tx, y - 28, 24, conAlfa(B, alfa * k), IZQ, maxW);
            float sx = tx;
            if (estado::esFavorito(e.clave())) { icono(I_ESTRELLA, sx + 7, y + 15, 15, rgb(0xFFD25A, alfa * k)); sx += 21; }
            texto(e.desc, sx, y + 6, 14, conAlfa(B, alfa * k * .68f), IZQ, (int)(616 - sx));
        }
    }

    // Pistas de botones.
    degradadoV(0, 430, ANCHO, 50, rgb(0x000000, 0), rgb(0x000000, .38f));
    Color fondo = rgb(kColores[std::clamp(estado::aj.psColor, 0, PS_COLORES - 1)].arriba);
    Color cp = conAlfa(B, .9f);
    pistasComunes(a, 616, 461, cp, fondo);
}

void psEntrada(App& a, Accion ac) {
    Categoria& c = cat::C[a.cat];
    int n = (int)c.ents.size();
    int paso = a.repeticion > 30 ? 5 : a.repeticion > 14 ? 2 : 1;   // acelera al mantener pulsado
    auto mover = [&](int d) { if (n > 0) c.sel = std::clamp(c.sel + d, 0, n - 1); };
    switch (ac) {
    case A_IZQ:    moverCategoria(a, -1); break;
    case A_DER:    moverCategoria(a, 1); break;
    case A_ARRIBA: mover(-paso); break;
    case A_ABAJO:  mover(paso); break;
    case A_L:      mover(-10); break;
    case A_R:      mover(10); break;
    case A_OK:     if (n > 0) abrir(a, c.ents[c.sel]); break;
    case A_FAV:    alternarFavorito(a); break;
    case A_OPC:    abrirOpciones(a); break;
    case A_ATRAS:  if (!salirConsola(a) && n > 0) c.sel = 0; break;
    case A_AJUSTES: capaAbrir(a, CAPA_AJUSTES); break;
    default: break;
    }
}
