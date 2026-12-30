// Tabla de estilos y piezas que comparten.
#include "base.h"

static Paleta psPaleta(const App&) {
    Paleta p;
    Color t = psTinte(estado::aj.psColor);
    p.fondo = mezcla(t, rgb(0x000000), .78f);
    p.panel = rgb(0xFFFFFF, .13f);
    p.texto = rgb(0xFFFFFF);
    p.tenue = rgb(0xFFFFFF, .62f);
    p.acento = mezcla(t, rgb(0xFFFFFF), .62f);
    p.resalte = mezcla(t, rgb(0xFFFFFF), .75f);
    p.linea = rgb(0xFFFFFF, .22f);
    p.oscuro = true;
    p.pista = mezcla(t, rgb(0), .7f);
    p.menu = mezcla(t, rgb(0x0B0E14), .8f);
    return p;
}
static void psFondoCapa(App& a) { psFondo(a, false); }

static Paleta swPaleta(const App&) {
    Paleta p;
    if (estado::aj.swOscuro) {
        p.fondo = rgb(0x2B2B2E); p.panel = rgb(0x45454A); p.texto = rgb(0xFFFFFF); p.tenue = rgb(0xB6B6BC);
        p.acento = rgb(0x35E3CB); p.resalte = rgb(0x1FD8E6); p.linea = rgb(0xFFFFFF, .55f); p.oscuro = true;
    } else {
        p.fondo = rgb(0xEBEBEB); p.panel = rgb(0xFFFFFF); p.texto = rgb(0x2D2D2D); p.tenue = rgb(0x6A6A70);
        p.acento = rgb(0x0A7FB5); p.resalte = rgb(0x14BDEB); p.linea = rgb(0x2D2D2D, .55f); p.oscuro = false;
    }
    p.selBorde = true; p.pista = p.fondo; p.menu = p.fondo;
    return p;
}
static void swFondoCapa(App& a) { graf::rect(0, 0, ANCHO, ALTO, swPaleta(a).fondo); }

static void psD(App& a, bool vp) { psDibujar(a, vp); }
static void swD(App& a, bool vp) { swDibujar(a, vp); }

const TemaDef kTemas[N_TEMAS] = {
    {"ps", "Estilo PlayStation", "Barra de categorías, lista vertical y fondo de ondas", psD, psEntrada, psPaleta, psFondoCapa, "Saltar 10 juegos", "Lados: categoría. Arriba y abajo: juego"},
    {"sw", "Estilo Switch", "Mosaicos grandes, botones redondos, tema claro u oscuro", swD, swEntrada, swPaleta, swFondoCapa, "Categoría anterior / siguiente", "Moverse por mosaicos y botones"},
    {"x360", "Estilo Xbox 360", "Paneles que se deslizan con tarjetas en fila", x360Dibujar, x360Entrada, x360Paleta, x360Fondo, "Saltar 10 juegos", "Arriba y abajo: sección. Lados: tarjeta"},
    {"xbox", "Estilo Xbox clásica", "Verde oscuro, esfera luminosa y lista en curva", xboxDibujar, xboxEntrada, xboxPaleta, xboxFondo, "Saltar 10 juegos", "Lados: sección. Arriba y abajo: juego"},
    {"series", "Estilo Xbox Series", "El juego elegido de fondo, fila de juegos y tarjetas de categorías", seriesDibujar, seriesEntrada, seriesPaleta, seriesFondo, "Categoría anterior / siguiente", "Lados: juego. Abajo: categorías. Arriba: accesos"},
    {"ds", "Estilo Nintendo DS", "Dos pantallas: detalles arriba, elección abajo", dsDibujar, dsEntrada, dsPaleta, dsFondo, "Categoría anterior / siguiente", "Moverse por la rejilla de abajo"},
    {"wii", "Estilo Wii", "Rejilla clara de canales por páginas y barra con reloj", wiiDibujar, wiiEntrada, wiiPaleta, wiiFondo, "Categoría anterior / siguiente", "Moverse por los canales; pasa de página sola"},
    {"steam", "Estilo Steam", "Azul oscuro, juego destacado, estante y menú lateral", steamDibujar, steamEntrada, steamPaleta, steamFondo, "Saltar 10 juegos", "Arriba y abajo: categoría. Lados: juego"},
};

int temaDe(const std::string& id) {
    for (int i = 0; i < N_TEMAS; ++i) if (id == kTemas[i].id) return i;
    return -1;
}

Paleta paleta(const App& a) { return kTemas[std::clamp(a.tema, 0, N_TEMAS - 1)].paleta(a); }

void temaPoner(App& a, int tema) {
    a.tema = std::clamp(tema, 0, N_TEMAS - 1);
    a.foco = 0;
    for (float& v : a.an) v = 0;
    Categoria& c = cat::C[a.cat];
    a.psCat = (float)a.cat; a.psSel = (float)c.sel; a.psLista = 1;
    a.swFoco = 0; a.swRejilla = false;
    a.swFila = std::min(c.sel, std::max(0, filaInicio(c) - 1));
    a.swObj = a.swScroll = 0; a.swRejObj = a.swRejScroll = -1;
    a.an[0] = (float)a.cat; a.an[1] = (float)c.sel;
    a.sucio = true;
}

void listaMover(App& a, int d) {
    Categoria& c = cat::C[a.cat];
    int n = (int)c.ents.size();
    if (n > 0) c.sel = std::clamp(c.sel + d, 0, n - 1);
}

void accionComun(App& a, Accion ac) {
    Categoria& c = cat::C[a.cat];
    switch (ac) {
    case A_OK:      if (!c.ents.empty()) abrir(a, c.ents[std::clamp(c.sel, 0, (int)c.ents.size() - 1)]); break;
    case A_FAV:     alternarFavorito(a); break;
    case A_OPC:     abrirOpciones(a); break;
    case A_AJUSTES: capaAbrir(a, CAPA_AJUSTES); break;
    default: break;
    }
}

float pistasComunes(const App&, float xDer, float cy, Color c, Color fondo, bool volver) {
    float x = xDer;
    x = dibPista(x, cy, "START", TR("Ajustes"), c, fondo);
    x = dibPista(x, cy, "Y", TR("Opciones"), c, fondo);
    x = dibPista(x, cy, "X", TR("Favorito"), c, fondo);
    if (volver) x = dibPista(x, cy, "B", TR("Volver"), c, fondo);
    return dibPista(x, cy, "A", TR("Abrir"), c, fondo);
}

std::string fondoDe(Entrada* e) { return !e ? std::string() : !e->arte.empty() ? cat::arteBanner(*e) : cat::iconoDe(*e); }

// Al cambiar de juego sale la imagen anterior, y entra la nueva tras una pausa.
void fondoSeguir(App& a) {
    using namespace graf;
    std::string quiere = fondoDe(a.actual());
    if (quiere != a.fondoQuiere) { a.fondoQuiere = quiere; a.fondoDesde = ahora; }
    if (a.fondoRuta != a.fondoQuiere) {
        if (acercar(a.fondoAlfa, 0, a.dt, 12)) a.animando = true;
        else { a.animando = true; if (ahora - a.fondoDesde > 260) a.fondoRuta = a.fondoQuiere; }
    } else if (!a.fondoRuta.empty()) {
        const Arte* f = arte(a.fondoRuta);
        if (f) a.animando |= acercar(a.fondoAlfa, 1, a.dt, 4);
    }
}

const char* vacioMsg(const App& a) {
    return a.cat == cat::RECIENTES ? TR("Lo último que abras aparecerá aquí")
         : a.cat == cat::FAVORITOS ? TR("Marca juegos con X para tenerlos aquí") : TR("No hay nada en esta categoría");
}
