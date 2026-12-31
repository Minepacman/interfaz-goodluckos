// Estilo Steam: azul oscuro, menu lateral con las categorias, el juego elegido destacado a lo ancho
// y debajo un estante de portadas. Arriba y abajo cambian de categoria; izquierda y derecha, de juego.
#include "base.h"

using namespace graf;

constexpr float MENU_W = 150, HX = 166, HY = 16, HW = 458, HH = 204;       // menu y destacado
constexpr float EW = 104, EH = 138, EPASO = 116, EY = 262;                 // estante

Paleta steamPaleta(const App&) {
    Paleta p;
    p.fondo = rgb(0x171D25); p.panel = rgb(0xFFFFFF, .09f); p.texto = rgb(0xE4ECF3); p.tenue = rgb(0x8F9BA8);
    p.acento = rgb(0x66C0F4); p.resalte = rgb(0x1A9FFF); p.linea = rgb(0xFFFFFF, .18f); p.oscuro = true;
    p.selBorde = false; p.pista = rgb(0x171D25); p.menu = rgb(0x1F2A38);
    return p;
}

void steamFondo(App&) { degradadoV(0, 0, ANCHO, ALTO, rgb(0x1B2838), rgb(0x10151B)); }

void steamDibujar(App& a, bool vp) {
    auto& C = cat::C;
    Categoria& c = C[a.cat];
    int n = (int)c.ents.size();
    Paleta p = steamPaleta(a);
    float objetivo = (float)std::clamp(c.sel - 1, 0, std::max(0, n - 4));      // primera portada visible
    if ((int)a.an[2] != a.cat) { a.an[2] = (float)a.cat; a.an[1] = objetivo; }
    const std::vector<int>& V = nivel(a);
    int pos = posNivel(a);
    if (!vp) {
        a.animando |= acercar(a.an[0], (float)pos, a.dt, 14);
        a.animando |= acercar(a.an[1], objetivo, a.dt, 15);
    }
    float pc = vp ? (float)pos : a.an[0], des = vp ? objetivo : a.an[1];
    steamFondo(a);

    // Menu lateral.
    rect(0, 0, MENU_W, ALTO, rgb(0x121820));
    rect(MENU_W, 0, 1, ALTO, rgb(0x000000, .5f));
    for (int j = 0; j < (int)V.size(); ++j) {
        int i = V[j];
        float y = 216 + (j - pc) * 36;
        if (y < 14 || y > 424) continue;
        bool sel = i == a.cat;
        float borde = std::min({1.f, (y - 14) / 30.f, (424 - y) / 30.f});
        if (sel) { rect(0, y - 16, MENU_W, 32, rgb(0x1A9FFF, .28f)); rect(0, y - 16, 3, 32, p.acento); }
        if (C[i].consola >= 0) consola(C[i].consola, C[i].color, 8, std::round(y) - 11, 28, 21, borde * (sel ? 1.f : .75f));
        else icono(C[i].icono, 22, y, 17, conAlfa(sel ? rgb(0xFFFFFF) : p.tenue, borde));
        texto(C[i].corto, 40, y - altoTexto(14) / 2.f, 14, conAlfa(sel ? rgb(0xFFFFFF) : p.tenue, borde), IZQ, 104, sel);
    }
    rect(0, 438, MENU_W, 42, rgb(0x0D1218));
    dibEstado(a, 142, 459, conAlfa(p.texto, .9f), 13);

    // Juego destacado.
    Entrada* e = a.actual();
    rrect(HX, HY, HW, HH, 4, rgb(0x0E141B));
    if (e) {
        bool cargando = false;
        degradadoV(HX, HY, 190, HH, rgb(0x1F3247), rgb(0x0E141B));
        const Arte* ban = arte(cat::arteBanner(*e));
        if (ban) {                               // banner propio a todo lo ancho, oscurecido bajo el texto
            dibArte(ban, HX, HY, HW, HH, true, 1);
            Color o = rgb(0x0E141B);
            degradado4(HX, HY, 190, HH, conAlfa(o, .93f), conAlfa(o, .80f), conAlfa(o, .93f), conAlfa(o, .80f));
            degradado4(HX + 190, HY, 130, HH, conAlfa(o, .80f), conAlfa(o, 0), conAlfa(o, .80f), conAlfa(o, 0));
        } else {
            dibPortada(*e, HX + 190, HY, HW - 190, HH, true, 1, &cargando);
        }
        if (cargando && !vp) a.animando = true;
        if (!e->corto.empty()) texto(e->corto, HX + 18, HY + 18, 12, p.acento, IZQ, 156, true);
        float ty = HY + 38;
        for (auto& l : envolver(e->visible, 19, 156, 3, true)) { texto(l, HX + 18, ty, 19, rgb(0xFFFFFF), IZQ, 156, true); ty += 24; }
        for (auto& l : envolver(e->desc, 12, 156, 2)) { texto(l, HX + 18, ty + 2, 12, conAlfa(p.texto, .7f), IZQ, 156); ty += 16; }
        const char* jugar = esCarpeta(e) ? TR("ABRIR") : TR("JUGAR");
        float bw = std::max(104.f, (float)anchoTexto(jugar, 15, true) + 28);
        rrect(HX + 18, HY + HH - 46, bw, 32, 3, rgb(0x5BA32B));
        texto(jugar, HX + 18 + bw / 2, HY + HH - 32 - altoTexto(15) / 2.f, 15, rgb(0xFFFFFF), CENTRO, 0, true);
        if (estado::esFavorito(e->clave())) icono(I_ESTRELLA, HX + 146, HY + HH - 32, 18, rgb(0xFFD25A));
    } else {
        icono(c.icono, HX + HW / 2, HY + 84, 52, conAlfa(p.tenue, .6f));
        texto(vacioMsg(a), HX + HW / 2, HY + 126, 16, p.tenue, CENTRO);
    }

    // Estante.
    float tx = HX + texto(c.nombre, HX, 232, 14, p.texto, IZQ, 300, true);
    if (n > 0) texto(posicion(c), tx + 10, 233, 13, p.tenue);
    SDL_Rect clip{(int)HX - 8, (int)EY - 10, ANCHO - (int)HX + 8, (int)EH + 20};
    SDL_RenderSetClipRect(R, &clip);
    for (int i = std::max(0, (int)des - 1); i < n && i < (int)des + 6; ++i) {
        float x = HX + (i - des) * EPASO;
        if (x > ANCHO || x + EW < HX - 8) continue;
        Entrada& en = cat::E[c.ents[i]];
        bool sel = i == c.sel;
        bool cargando = false;
        dibPortada(en, x, EY, EW, EH, true, sel ? 1.f : .72f, &cargando);
        if (cargando && !vp) a.animando = true;
        if (sel) { halo(x - 3, EY - 3, EW + 6, EH + 6, 3, 7, conAlfa(p.acento, .45f)); rborde(x - 4, EY - 4, EW + 8, EH + 8, 4, 3, p.acento); }
    }
    SDL_RenderSetClipRect(R, nullptr);
    pistasComunes(a, 620, 446, conAlfa(p.texto, .9f), p.pista, HX);
}

void steamEntrada(App& a, Accion ac) {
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
