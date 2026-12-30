// Estilo Nintendo DS: dos pantallas una sobre otra. Arriba, los detalles del juego elegido;
// abajo, la rejilla donde se elige. L1 y R1 cambian de categoria.
#include "base.h"

using namespace graf;

constexpr int DCOLS = 5, DFILAS = 2, DPAG = DCOLS * DFILAS;
constexpr float DW = 112, DH = 78, DHUECO = 10, DX0 = 20, DY0 = 258;
constexpr float BISAGRA = 236;

Paleta dsPaleta(const App&) {
    Paleta p;
    p.fondo = rgb(0xE8ECF0); p.panel = rgb(0xFFFFFF); p.texto = rgb(0x2B3440); p.tenue = rgb(0x64707F);
    p.acento = rgb(0x2470C8); p.resalte = rgb(0x39A0F0); p.linea = rgb(0x2B3440, .3f); p.oscuro = false;
    p.selBorde = true; p.pista = rgb(0xEEF2F6); p.menu = rgb(0xFFFFFF);
    return p;
}

void dsFondo(App&) { degradadoV(0, 0, ANCHO, ALTO, rgb(0xF4F7FA), rgb(0xDCE3EB)); }

void dsDibujar(App& a, bool vp) {
    Categoria& c = cat::C[a.cat];
    int n = (int)c.ents.size();
    Paleta p = dsPaleta(a);
    int pag = n > 0 ? c.sel / DPAG : 0, paginas = std::max(1, (n + DPAG - 1) / DPAG);
    if ((int)a.an[2] != a.cat) { a.an[2] = (float)a.cat; a.an[1] = (float)pag; }
    if (!vp) a.animando |= acercar(a.an[1], (float)pag, a.dt, 14);
    float pp = vp ? (float)pag : a.an[1];

    // ---- pantalla de arriba: detalles ----
    degradadoV(0, 0, ANCHO, BISAGRA, rgb(0xF8FAFC), rgb(0xDDE5EE));
    rect(0, 0, ANCHO, 32, rgb(0x2F86DC));
    icono(c.icono, 26, 16, 20, rgb(0xFFFFFF));
    float x = 44 + texto(c.nombre, 44, 5, 17, rgb(0xFFFFFF), IZQ, 300, true);
    if (n > 0) texto(std::to_string(c.sel + 1) + " / " + std::to_string(n), x + 12, 9, 13, rgb(0xFFFFFF, .8f));
    dibEstado(a, 616, 16, rgb(0xFFFFFF), 14);
    Entrada* e = a.actual();
    if (e) {
        halo(24, 48, 236, 176, 6, 9, rgb(0x000000, .14f));
        rrect(24, 46, 236, 176, 6, rgb(0xFFFFFF));
        bool cargando = false;
        dibPortada(*e, 30, 52, 224, 164, false, 1, &cargando);
        if (cargando && !vp) a.animando = true;
        float ty = 50;
        for (auto& l : envolver(e->visible, 22, 336, 2, true)) { texto(l, 280, ty, 22, p.texto, IZQ, 336, true); ty += 28; }
        ty += 6;
        if (!e->corto.empty()) {
            float w = (float)anchoTexto(e->corto, 12, true) + 18;
            rrect(280, ty, w, 22, 11, p.acento);
            texto(e->corto, 280 + w / 2, ty + 11 - altoTexto(12) / 2.f, 12, rgb(0xFFFFFF), CENTRO, 0, true);
            ty += 30;
        }
        for (auto& l : envolver(e->desc, 14, 336, 3)) { texto(l, 280, ty, 14, p.tenue, IZQ, 336); ty += 19; }
        if (estado::esFavorito(e->clave())) { icono(I_ESTRELLA, 288, 208, 16, rgb(0xF0A52B)); texto(TR("Favorito"), 302, 199, 13, p.tenue); }
    } else {
        icono(c.icono, ANCHO / 2, 112, 56, conAlfa(p.tenue, .6f));
        texto(vacioMsg(a), ANCHO / 2, 156, 17, p.tenue, CENTRO);
    }

    // ---- bisagra ----
    rect(0, BISAGRA, ANCHO, 10, rgb(0x8C98A8));
    rect(0, BISAGRA, ANCHO, 1, rgb(0xFFFFFF, .5f));
    rect(0, BISAGRA + 9, ANCHO, 1, rgb(0x000000, .25f));

    // ---- pantalla de abajo: rejilla por paginas ----
    rect(0, BISAGRA + 10, ANCHO, ALTO - BISAGRA - 10, rgb(0xEEF2F6));
    SDL_Rect clip{0, (int)BISAGRA + 10, ANCHO, 190};
    SDL_RenderSetClipRect(R, &clip);
    for (int pg = (int)std::floor(pp); pg <= (int)std::ceil(pp) && pg < paginas; ++pg) {
        float dx = (pg - pp) * ANCHO;
        for (int k = 0; k < DPAG; ++k) {
            int i = pg * DPAG + k;
            if (i >= n) break;
            float tx = DX0 + (k % DCOLS) * (DW + DHUECO) + dx, ty = DY0 + (k / DCOLS) * (DH + DHUECO);
            if (tx > ANCHO || tx + DW < 0) continue;
            Entrada& en = cat::E[c.ents[i]];
            rect(tx - 2, ty - 2, DW + 4, DH + 4, rgb(0xFFFFFF));
            bool cargando = false;
            dibPortada(en, tx, ty, DW, DH, true, 1, &cargando);
            if (cargando && !vp) a.animando = true;
            if (estado::esFavorito(en.clave())) { circulo(tx + DW - 13, ty + 13, 10, rgb(0x000000, .5f)); icono(I_ESTRELLA, tx + DW - 13, ty + 13, 12, rgb(0xFFD25A)); }
            if (i == c.sel) {
                float s = .5f + .5f * std::sin(a.tAmbiente * 3.2f);
                Color cb = mezcla(p.resalte, rgb(0xFFFFFF), .45f * s);
                halo(tx - 5, ty - 5, DW + 10, DH + 10, 6, 7, conAlfa(cb, .5f));
                rborde(tx - 6, ty - 6, DW + 12, DH + 12, 7, 4, cb);
            }
        }
    }
    SDL_RenderSetClipRect(R, nullptr);
    rect(0, 440, ANCHO, 1, conAlfa(p.linea, .5f));
    // Pagina y recordatorio de L1 / R1.
    float px = 20;
    for (const char* b : {"L1", "R1"}) { float w = 0; dibTecla(px, 460, b, conAlfa(p.tenue, .85f), rgb(0xEEF2F6), &w); px += w + 6; }
    texto(rellena(TR("Pág. {} / {}"), {std::to_string(pag + 1), std::to_string(paginas)}), px + 6, 460 - altoTexto(13) / 2.f, 13, p.tenue);
    float xd = 620;
    xd = dibPista(xd, 460, "Y", TR("Opciones"), p.texto, p.pista);
    xd = dibPista(xd, 460, "X", TR("Favorito"), p.texto, p.pista);
    xd = dibPista(xd, 460, "A", TR("Abrir"), p.texto, p.pista);
    dibPista(xd, 460, "START", TR("Ajustes"), p.texto, p.pista);
}

void dsEntrada(App& a, Accion ac) {
    Categoria& c = cat::C[a.cat];
    int n = (int)c.ents.size();
    switch (ac) {
    case A_IZQ:    listaMover(a, -1); break;
    case A_DER:    listaMover(a, 1); break;
    case A_ARRIBA: if (c.sel >= DCOLS) listaMover(a, -DCOLS); break;
    case A_ABAJO:  if (n > 0 && c.sel / DCOLS < (n - 1) / DCOLS) listaMover(a, DCOLS); break;
    case A_L:      moverCategoria(a, -1); break;
    case A_R:      moverCategoria(a, 1); break;
    case A_ATRAS:  c.sel = 0; break;
    default:       accionComun(a, ac); break;
    }
}
