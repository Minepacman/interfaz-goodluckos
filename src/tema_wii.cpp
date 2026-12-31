// Estilo Wii: rejilla clara de canales redondeados que pasa por paginas, y abajo una barra con el reloj.
// L1 y R1 cambian de categoria.
#include "base.h"

using namespace graf;

constexpr int WCOLS = 4, WFILAS = 3, WPAG = WCOLS * WFILAS;
constexpr float WW = 138, WH = 92, WHX = 12, WHY = 11, WX0 = 26, WY0 = 20;

Paleta wiiPaleta(const App&) {
    Paleta p;
    p.fondo = rgb(0xF2F4F6); p.panel = rgb(0xFFFFFF); p.texto = rgb(0x454B54); p.tenue = rgb(0x818892);
    p.acento = rgb(0x1890CC); p.resalte = rgb(0x35B6F2); p.linea = rgb(0x454B54, .3f); p.oscuro = false;
    p.selBorde = true; p.pista = rgb(0xDDE2E8); p.menu = rgb(0xFFFFFF);
    return p;
}

void wiiFondo(App&) { degradadoV(0, 0, ANCHO, ALTO, rgb(0xFAFBFC), rgb(0xE2E6EB)); }

void wiiDibujar(App& a, bool vp) {
    Categoria& c = cat::C[a.cat];
    int n = (int)c.ents.size();
    Paleta p = wiiPaleta(a);
    int pag = n > 0 ? c.sel / WPAG : 0, paginas = std::max(1, (n + WPAG - 1) / WPAG);
    if ((int)a.an[2] != a.cat) { a.an[2] = (float)a.cat; a.an[1] = (float)pag; }
    if (!vp) a.animando |= acercar(a.an[1], (float)pag, a.dt, 12);
    float pp = vp ? (float)pag : a.an[1];
    wiiFondo(a);

    // Canales. Los huecos de la ultima pagina se pintan vacios, como canales sin usar.
    for (int pg = (int)std::floor(pp); pg <= (int)std::ceil(pp) && pg < paginas; ++pg) {
        float dx = (pg - pp) * ANCHO;
        for (int k = 0; k < WPAG; ++k) {
            int i = pg * WPAG + k;
            float x = WX0 + (k % WCOLS) * (WW + WHX) + dx, y = WY0 + (k / WCOLS) * (WH + WHY);
            if (x > ANCHO || x + WW < 0) continue;
            if (i >= n) {
                rrect(x, y, WW, WH, 14, rgb(0xE6EAEE));
                continue;
            }
            Entrada& e = cat::E[c.ents[i]];
            rrect(x, y, WW, WH, 14, p.panel);
            bool cargando = false;
            dibPortada(e, x + 7, y + 7, WW - 14, WH - 14, true, 1, &cargando);
            if (cargando && !vp) a.animando = true;
            if (estado::esFavorito(e.clave())) { circulo(x + WW - 18, y + 18, 10, rgb(0x000000, .5f)); icono(I_ESTRELLA, x + WW - 18, y + 18, 12, rgb(0xFFD25A)); }
            if (i == c.sel) {
                float s = .5f + .5f * std::sin(a.tAmbiente * 3.f);
                Color cb = mezcla(p.resalte, rgb(0xFFFFFF), .5f * s);
                halo(x - 4, y - 4, WW + 8, WH + 8, 17, 8, conAlfa(cb, .55f));
                rborde(x - 5, y - 5, WW + 10, WH + 10, 18, 5, cb);
            }
        }
    }
    if (n == 0) texto(vacioMsg(a), ANCHO / 2, 150, 18, p.tenue, CENTRO);
    if (pag > 0) icono(I_FLECHA_IZQ, 13, 170, 20, p.acento);
    if (pag < paginas - 1) icono(I_FLECHA_DER, 627, 170, 20, p.acento);

    // Barra inferior: hombros curvos, titulo del canal elegido, reloj grande y la categoria.
    halo(-60, 338, ANCHO + 120, 220, 70, 8, rgb(0x000000, .10f));
    rrect(-60, 336, ANCHO + 120, 220, 70, rgb(0xDDE2E8));
    rborde(-60, 336, ANCHO + 120, 220, 70, 2, rgb(0xFFFFFF, .95f));
    Entrada* e = a.actual();
    if (e) texto(esCarpeta(e) ? e->visible + "  ·  " + e->desc : e->visible, ANCHO / 2, 346, 17, p.texto, CENTRO, 420, true);
    texto(a.hora.empty() ? "--:--" : a.hora, ANCHO / 2, 372, 32, rgb(0x6A727D), CENTRO, 0, true);
    std::string pie = c.nombre + "  ·  " + (c.sel < c.recientes ? std::string(TR("Recientes")) + "  ·  " : "") + std::to_string(pag + 1) + " / " + std::to_string(paginas);
    texto(pie, ANCHO / 2, 414, 13, p.tenue, CENTRO, 300);
    // Botones redondos de los extremos: categoria (L1 / R1) y ajustes (START).
    for (int lado = 0; lado < 2; ++lado) {
        float cx = lado ? 566 : 74, cy = 396;
        halo(cx - 30, cy - 28, 60, 60, 30, 5, rgb(0x000000, .12f));
        circulo(cx, cy, 30, rgb(0xF7F8FA));
        anillo(cx, cy, 30, 3, p.resalte);
        if (!lado && c.consola >= 0) consola(c.consola, c.color, cx - 24, cy - 18, 48, 36);
        else icono(lado ? I_ENGRANAJE : c.icono, cx, cy, 28, p.acento);
        texto(lado ? "START" : "L1 · R1", cx, cy + 36, 11, p.tenue, CENTRO, 0, true);
    }
    std::vector<Pista> ps{{"SELECT", TR("Buscar"), 4}};
    if (!esCarpeta(e)) { ps.push_back({"Y", TR("Opciones"), 1}); ps.push_back({"X", TR("Favorito"), 3}); }
    if (dentroConsola(a)) ps.push_back({"B", TR("Volver"), 5});
    ps.push_back({"A", TR("Abrir"), 6});
    dibPistas(ps, dibEstado(a, 612, 458, p.texto, 13, true) - 6, 458, p.texto, p.pista, 110);
}

void wiiEntrada(App& a, Accion ac) {
    Categoria& c = cat::C[a.cat];
    int n = (int)c.ents.size();
    switch (ac) {
    case A_IZQ:    listaMover(a, -1); break;
    case A_DER:    listaMover(a, 1); break;
    case A_ARRIBA: if (c.sel >= WCOLS) listaMover(a, -WCOLS); break;
    case A_ABAJO:  if (n > 0 && c.sel / WCOLS < (n - 1) / WCOLS) listaMover(a, WCOLS); break;
    case A_L:      moverCategoria(a, -1); break;
    case A_R:      moverCategoria(a, 1); break;
    default:       accionComun(a, ac); break;
    }
}
