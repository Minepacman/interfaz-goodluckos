// Estilo Xbox 360: fondo claro, nombres de seccion apilados y una fila de tarjetas que se desliza.
// Arriba y abajo cambian de seccion; izquierda y derecha recorren las tarjetas.
#include "base.h"

using namespace graf;

constexpr float FX = 36, FY = 136, FW = 252, FH = 186;      // tarjeta con el foco
constexpr float CW = 150, CH = 112, CPASO = 162;            // tarjetas que esperan a la derecha

Paleta x360Paleta(const App&) {
    Paleta p;
    p.fondo = rgb(0xE9EDEA); p.panel = rgb(0xFFFFFF); p.texto = rgb(0x262B27); p.tenue = rgb(0x66706A);
    p.acento = rgb(0x4E9A1E); p.resalte = rgb(0x7CC242); p.linea = rgb(0x262B27, .28f); p.oscuro = false;
    p.selBorde = true; p.pista = rgb(0xF4F6F4); p.menu = rgb(0xFFFFFF);
    return p;
}

void x360Fondo(App&) {
    degradadoV(0, 0, ANCHO, ALTO, rgb(0xF8FAF8), rgb(0xD3DCD5));
    degradadoV(0, 396, ANCHO, 84, rgb(0x7CC242, 0), rgb(0x7CC242, .22f));
}

// Sitio de la tarjeta que esta a d puestos de la elegida (d puede ser fraccion mientras se desliza).
static void sitio(float d, float& x, float& y, float& w, float& h, float& alfa) {
    if (d <= 0) {                       // sale por la izquierda
        float t = std::min(1.f, -d);
        w = FW; h = FH; x = FX - t * (FW + 60); y = FY; alfa = 1 - t;
    } else if (d < 1) {                 // de la primera de la fila al foco
        w = lerp(FW, CW, d); h = lerp(FH, CH, d);
        x = lerp(FX, FX + FW + 22, d); y = FY + FH - h; alfa = 1;
    } else {
        w = CW; h = CH; x = FX + FW + 22 + (d - 1) * CPASO; y = FY + FH - h;
        alfa = std::clamp(1.15f - (d - 1) * .22f, 0.f, 1.f);
    }
}

void x360Dibujar(App& a, bool vp) {
    auto& C = cat::C;
    Categoria& c = C[a.cat];
    int n = (int)c.ents.size();
    Paleta p = x360Paleta(a);
    if ((int)a.an[2] != a.cat) { a.an[2] = (float)a.cat; a.an[1] = (float)c.sel; }
    const std::vector<int>& V = nivel(a);
    int pos = posNivel(a);
    if (!vp) {
        a.animando |= acercar(a.an[0], (float)pos, a.dt, 13);
        a.animando |= acercar(a.an[1], (float)c.sel, a.dt, 15);
    }
    float pc = vp ? (float)pos : a.an[0], ps = vp ? (float)c.sel : a.an[1];
    x360Fondo(a);

    // Secciones: la actual en grande, la anterior y la siguiente asomando arriba y abajo.
    for (int j = std::max(0, (int)pc - 1); j < (int)V.size() && j <= (int)pc + 2; ++j) {
        int i = V[j];
        float d = j - pc, k = 1 - std::min(1.f, std::fabs(d));
        float y = 50 + d * 30;
        if (y < 8 || y > 100) continue;
        float tenue = std::clamp(1.25f - std::fabs(d), 0.f, 1.f) * .5f;
        if (k < .99f) texto(C[i].nombre, FX, y + 6, 16, conAlfa(p.tenue, tenue * (1 - k)), IZQ, 330);
        // Un nombre largo ("Nintendo Entertainment System") baja de cuerpo antes que salir cortado.
        int px = 30;
        while (px > 20 && anchoTexto(C[i].nombre, px, true) > 440) px -= 2;
        if (k > .01f) texto(C[i].nombre, FX, y - 6 + (30 - px) * .5f, px, conAlfa(p.texto, k), IZQ, 440, true);
    }
    rect(FX, 112, 56, 4, p.resalte);
    if (n > 0) texto(posicion(c, TR("{} de {}")), FX + 68, 106, 13, p.tenue);
    dibEstado(a, 612, 30, p.texto, 15);

    // Tarjetas, de la mas lejana a la elegida.
    int desde = std::max(0, (int)std::floor(ps) - 1), hasta = std::min(n - 1, (int)std::ceil(ps) + 3);
    for (int i = hasta; i >= desde; --i) {
        float x, y, w, h, alfa;
        sitio(i - ps, x, y, w, h, alfa);
        if (alfa <= .02f || x > ANCHO) continue;
        Entrada& e = cat::E[c.ents[i]];
        bool foco = i == c.sel;
        halo(x - 3, y, w + 6, h + 8, 6, 10, rgb(0x000000, .16f * alfa));
        rrect(x - 4, y - 4, w + 8, h + 8, 5, conAlfa(foco ? p.resalte : rgb(0xFFFFFF), alfa));
        bool cargando = false;
        dibPortada(e, x, y, w, h, true, alfa, &cargando);
        if (cargando && !vp) a.animando = true;
        if (estado::esFavorito(e.clave())) { circulo(x + w - 16, y + 16, 11, rgb(0x000000, .5f * alfa)); icono(I_ESTRELLA, x + w - 16, y + 16, 14, rgb(0xFFD25A, alfa)); }
    }
    if (n == 0) {
        rborde(FX, FY, FW, FH, 6, 2, conAlfa(p.tenue, .4f));
        icono(c.icono, FX + FW / 2, FY + 76, 48, conAlfa(p.tenue, .7f));
        texto(vacioMsg(a), FX + FW / 2, FY + 116, 15, p.tenue, CENTRO, (int)FW - 20);
    } else {
        Entrada& e = cat::E[c.ents[c.sel]];
        texto(e.visible, FX, FY + FH + 16, 22, p.texto, IZQ, 568, true);
        texto(e.desc, FX, FY + FH + 46, 14, p.tenue, IZQ, 568);
    }
    rect(24, 432, ANCHO - 48, 1, conAlfa(p.linea, .6f));
    pistasComunes(a, 616, 456, p.texto, p.pista);
}

void x360Entrada(App& a, Accion ac) {
    int paso = a.repeticion > 30 ? 5 : a.repeticion > 14 ? 2 : 1;
    switch (ac) {
    case A_IZQ:    listaMover(a, -paso); break;
    case A_DER:    listaMover(a, paso); break;
    case A_ARRIBA: moverCategoria(a, -1); break;
    case A_ABAJO:  moverCategoria(a, 1); break;
    case A_L:      listaMover(a, -10); break;
    case A_R:      listaMover(a, 10); break;
    default:       accionComun(a, ac); break;
    }
}
