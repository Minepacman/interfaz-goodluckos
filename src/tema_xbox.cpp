// Estilo Xbox clasica: verde oscuro, una esfera luminosa a la izquierda y la lista de juegos
// curvandose a su alrededor. Izquierda y derecha cambian de seccion; arriba y abajo recorren la lista.
#include "base.h"

using namespace graf;

constexpr float OX = 152, OY = 250;       // centro de la esfera

Paleta xboxPaleta(const App&) {
    Paleta p;
    p.fondo = rgb(0x061A08); p.panel = rgb(0xB4FF3C, .13f); p.texto = rgb(0xDCFFB8); p.tenue = rgb(0xDCFFB8, .62f);
    p.acento = rgb(0xB4FF3C); p.resalte = rgb(0xD6FF7A); p.linea = rgb(0xB4FF3C, .32f); p.oscuro = true;
    p.selBorde = false; p.pista = rgb(0x061A08); p.menu = rgb(0x0B2A0E);
    return p;
}

void xboxFondo(App&) {
    degradado4(0, 0, ANCHO, ALTO, rgb(0x020A03), rgb(0x06200A), rgb(0x0A300E), rgb(0x124A18));
}

void xboxDibujar(App& a, bool vp) {
    auto& C = cat::C;
    Categoria& c = C[a.cat];
    int n = (int)c.ents.size();
    Paleta p = xboxPaleta(a);
    if ((int)a.an[2] != a.cat) { a.an[2] = (float)a.cat; a.an[1] = (float)c.sel; }
    if (!vp) {
        a.animando |= acercar(a.an[0], (float)a.cat, a.dt, 13);
        a.animando |= acercar(a.an[1], (float)c.sel, a.dt, 16);
    }
    float pc = vp ? (float)a.cat : a.an[0], ps = vp ? (float)c.sel : a.an[1];
    xboxFondo(a);

    // Secciones en fila, la actual a la izquierda y brillante.
    for (int i = std::max(0, (int)pc - 1); i < (int)C.size() && i <= (int)pc + 4; ++i) {
        float d = i - pc, x = 36 + d * 168;
        if (x < -160 || x > ANCHO) continue;
        float k = 1 - std::min(1.f, std::fabs(d));
        texto(C[i].corto, x, 22, 21, conAlfa(mezcla(p.texto, p.acento, k), .34f + .66f * k), IZQ, 156, true);
    }
    rect(36, 54, 568, 1, p.linea);
    dibEstado(a, 612, 78, conAlfa(p.texto, .9f), 14);

    // Esfera: resplandor, anillos y dentro la caratula del juego elegido.
    float pulso = .5f + .5f * std::sin(a.tAmbiente * 2.1f);
    halo(OX - 100, OY - 100, 200, 200, 100, 26, conAlfa(p.acento, .10f + .07f * pulso));
    circulo(OX, OY, 100, rgb(0x0C3A10));
    anillo(OX, OY, 100, 4, conAlfa(p.acento, .75f + .25f * pulso));
    anillo(OX, OY, 112, 1, conAlfa(p.acento, .30f));
    anillo(OX, OY, 84, 1, conAlfa(p.acento, .22f));
    Entrada* e = a.actual();
    if (e) {
        bool cargando = false;
        dibPortada(*e, OX - 62, OY - 47, 124, 94, true, 1, &cargando);
        if (cargando && !vp) a.animando = true;
        rborde(OX - 63, OY - 48, 126, 96, 2, 2, conAlfa(p.acento, .7f));
    } else icono(c.icono, OX, OY, 72, conAlfa(p.acento, .8f));
    if (n > 0) texto(std::to_string(c.sel + 1) + " / " + std::to_string(n), OX, OY + 124, 14, p.tenue, CENTRO);
    if (e && estado::esFavorito(e->clave())) icono(I_ESTRELLA, OX, OY - 126, 18, rgb(0xFFD25A));

    // Lista en arco alrededor de la esfera.
    if (n == 0) texto(vacioMsg(a), 320, OY - 10, 17, p.tenue, IZQ, 300);
    int desde = std::max(0, (int)std::floor(ps) - 4), hasta = std::min(n - 1, (int)std::ceil(ps) + 4);
    for (int i = desde; i <= hasta; ++i) {
        float d = i - ps, ang = d * .2f;
        float x = OX + 196 * std::cos(ang), y = OY + 318 * std::sin(ang);
        if (y < 76 || y > 420) continue;
        float k = 1 - std::min(1.f, std::fabs(d));
        float alfa = std::clamp(1.05f - std::fabs(d) * .2f, 0.f, 1.f);
        if (y > 396) alfa *= (420 - y) / 24.f;
        if (y < 96) alfa *= (y - 76) / 20.f;
        const Entrada& en = cat::E[c.ents[i]];
        int maxW = (int)(616 - x);
        if (k > .01f) {
            rrect(x - 14, y - 19, 630 - x, 38, 6, conAlfa(p.acento, .17f * k));
            rect(x - 14, y - 19, 4, 38, conAlfa(p.acento, k));
            texto(en.visible, x, y - 15, 22, conAlfa(p.resalte, alfa * k), IZQ, maxW, true);
        }
        if (k < .99f) texto(en.visible, x, y - 11, 17, conAlfa(p.texto, alfa * .78f * (1 - k)), IZQ, maxW);
    }
    if (e) texto(e->desc, 36, 404, 13, p.tenue, IZQ, 300);

    degradadoV(0, 432, ANCHO, 48, rgb(0x000000, 0), rgb(0x000000, .4f));
    pistasComunes(a, 616, 458, conAlfa(p.texto, .92f), p.pista);
}

void xboxEntrada(App& a, Accion ac) {
    int paso = a.repeticion > 30 ? 5 : a.repeticion > 14 ? 2 : 1;
    switch (ac) {
    case A_ARRIBA: listaMover(a, -paso); break;
    case A_ABAJO:  listaMover(a, paso); break;
    case A_IZQ:    moverCategoria(a, -1); break;
    case A_DER:    moverCategoria(a, 1); break;
    case A_L:      listaMover(a, -10); break;
    case A_R:      listaMover(a, 10); break;
    case A_ATRAS:  cat::C[a.cat].sel = 0; break;
    default:       accionComun(a, ac); break;
    }
}
