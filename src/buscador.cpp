// Buscador por nombre: un teclado en pantalla y los resultados al vuelo mientras se escribe.
// Los nombres se normalizan una sola vez por catalogo (minusculas, sin acentos ni signos) y quedan seguidos
// en un unico texto; cada pulsacion recorre ese texto, sin tocar la tarjeta. Solo se dibujan las cinco filas
// a la vista, y solo de ellas se pide la portada.
#include "base.h"
#include <cstdio>
#include <cstring>
#include <string_view>

using namespace graf;

namespace busca {

struct Dato { Uint32 ini; Uint16 largo; int e; };
static std::string nombres;              // todos los nombres normalizados, uno detras de otro
static std::vector<Dato> datos;          // en orden alfabetico
static std::vector<Uint16> catDe;        // de cada entrada, su categoria
static unsigned para = 0;

// Letra sin acento de U+00C0 a U+017F. Las que valen por dos letras van aparte.
static const char kLatin[] =
    "aaaaaa*ceeeeiiiidnooooo ouuuuy**aaaaaa*ceeeeiiiidnooooo ouuuuy*y"
    "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiiiiijjkkkllllllllllnnnnnnnnnoooooo**rrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs";
static_assert(sizeof kLatin == 0x180 - 0xC0 + 1, "una letra por cada codigo");

static void anexa(Uint32 cp, std::string& out) {
    auto espacio = [&]() { if (!out.empty() && out.back() != ' ') out += ' '; };
    if (cp >= 0xFF01 && cp <= 0xFF5E) cp -= 0xFEE0;                       // letras de ancho completo
    if (cp < 0x80) {
        if (cp >= 'A' && cp <= 'Z') out += (char)(cp + 32);
        else if ((cp >= 'a' && cp <= 'z') || (cp >= '0' && cp <= '9')) out += (char)cp;
        else if (cp != '\'') espacio();                                   // "Yoshi's" se busca como "yoshis"
        return;
    }
    if (cp >= 0x300 && cp <= 0x36F) return;                               // acento suelto (nombres copiados desde un Mac)
    if (cp == 0x2019 || cp == 0x2BC) return;
    if (cp < 0xC0 || cp == 0xD7 || cp == 0xF7 || (cp >= 0x2000 && cp <= 0x206F) || (cp >= 0x3000 && cp <= 0x3003)) { espacio(); return; }
    switch (cp) {
    case 0xC6: case 0xE6: out += "ae"; return;
    case 0xDE: case 0xFE: out += "th"; return;
    case 0xDF: out += "ss"; return;
    case 0x152: case 0x153: out += "oe"; return;
    default: break;
    }
    if (cp < 0x180) { out += kLatin[cp - 0xC0]; return; }
    if (cp >= 0x400 && cp <= 0x40F) cp += 0x50; else if (cp >= 0x410 && cp <= 0x42F) cp += 0x20;
    if (cp == 0x451) cp = 0x435; else if (cp == 0x439) cp = 0x438;        // ruso: sin distinguir la e y la i con marca
    if (cp < 0x800) { out += (char)(0xC0 | cp >> 6); out += (char)(0x80 | (cp & 63)); }
    else if (cp < 0x10000) { out += (char)(0xE0 | cp >> 12); out += (char)(0x80 | (cp >> 6 & 63)); out += (char)(0x80 | (cp & 63)); }
    else { out += (char)(0xF0 | cp >> 18); out += (char)(0x80 | (cp >> 12 & 63)); out += (char)(0x80 | (cp >> 6 & 63)); out += (char)(0x80 | (cp & 63)); }
}

std::string normaliza(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size();) {
        unsigned char c = (unsigned char)s[i];
        size_t n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 0;
        if (n == 0 || i + n > s.size()) { ++i; continue; }
        Uint32 cp = n == 1 ? c : c & (0xFF >> (n + 1));
        for (size_t k = 1; k < n; ++k) cp = cp << 6 | ((unsigned char)s[i + k] & 0x3F);
        i += n;
        anexa(cp, out);
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

void preparar() {
    if (para == cat::gen) return;
    para = cat::gen;
    Uint32 t0 = SDL_GetTicks();
    nombres.clear(); datos.clear();
    catDe.assign(cat::E.size(), 0);
    std::vector<int> quienes;
    quienes.reserve(cat::E.size());
    for (size_t ci = cat::TODO + 1; ci < cat::C.size(); ++ci) {
        const Categoria& c = cat::C[ci];
        if (c.id == "consolas" || c.id == "sistema") continue;
        for (size_t k = (size_t)c.recientes; k < c.ents.size(); ++k) { catDe[c.ents[k]] = (Uint16)ci; quienes.push_back(c.ents[k]); }
    }
    datos.reserve(quienes.size());
    nombres.reserve(quienes.size() * 28);
    for (int e : quienes) {
        std::string n = normaliza(cat::E[e].visible);
        if (n.empty()) n = normaliza(cat::E[e].nombre);
        if (n.size() > 400) n.resize(400);
        datos.push_back({(Uint32)nombres.size(), (Uint16)n.size(), e});
        nombres += n;
    }
    auto de = [](const Dato& d) { return std::string_view(nombres.data() + d.ini, d.largo); };
    std::stable_sort(datos.begin(), datos.end(), [&](const Dato& l, const Dato& r) { return de(l) < de(r); });
    // Un juego que sale en dos consolas (el mismo fichero) aparece una vez: sus copias han quedado cerca.
    std::vector<Dato> unicos;
    unicos.reserve(datos.size());
    for (auto& d : datos) {
        bool ya = false;
        const std::string& ruta = cat::E[d.e].ruta;
        for (size_t k = unicos.size(); !ya && !ruta.empty() && k-- > 0 && de(unicos[k]) == de(d);) ya = cat::E[unicos[k].e].ruta == ruta;
        if (!ya) unicos.push_back(d);
    }
    datos.swap(unicos);
    fprintf(stderr, "BUSCADOR indice de %d nombres en %u ms (%d KB)\n", (int)datos.size(), SDL_GetTicks() - t0,
            (int)((nombres.capacity() + datos.capacity() * sizeof(Dato) + catDe.capacity() * 2) / 1024));
}

// El texto q (sin espacios) aparece en p, saltando los espacios del nombre: "megaman" encuentra "mega man".
static bool casa(const char* p, const char* fin, const char* q, const char* finQ) {
    while (q < finQ) {
        if (p == fin) return false;
        if (*p == ' ') { ++p; continue; }
        if (*p++ != *q++) return false;
    }
    return true;
}

void consultar(const std::string& texto, std::vector<int>& salida) {
    salida.clear();
    preparar();
    std::string q = normaliza(texto), junta;
    std::vector<std::string> palabras;
    for (size_t i = 0; i < q.size();) {
        size_t f = std::min(q.find(' ', i), q.size());
        if (f > i) { palabras.push_back(q.substr(i, f - i)); junta += palabras.back(); }
        i = f + 1;
    }
    if (junta.empty()) return;
    const char *a = junta.data(), *b = a + junta.size();
    // 0 el nombre empieza asi; 1 una palabra empieza asi; 2 estan todas las palabras, en otro orden; 3 dentro
    // de una palabra. Con una sola letra, esto ultimo saldria en casi todo y no ayuda.
    std::vector<int> grupo[4];
    for (auto& d : datos) {
        const char *p = nombres.data() + d.ini, *fin = p + d.largo;
        int g = 4;
        bool inicio = true;
        for (const char* k = p; k < fin; ++k) {
            if (*k == ' ') { inicio = true; continue; }
            if (*k == *a && (inicio || (g == 4 && junta.size() > 1)) && casa(k, fin, a, b)) {
                if (inicio) { g = k == p ? 0 : 1; break; }
                g = 3;
            }
            inicio = false;
        }
        if (g > 2 && palabras.size() > 1) {
            bool todas = true;
            for (auto& w : palabras) {
                bool hay = false;
                for (const char* k = p; !hay && k + w.size() <= fin; ++k) hay = (k == p || k[-1] == ' ') && !std::memcmp(k, w.data(), w.size());
                if (!hay) { todas = false; break; }
            }
            if (todas) g = 2;
        }
        if (g < 4) grupo[g].push_back(d.e);
    }
    salida.reserve(grupo[0].size() + grupo[1].size() + grupo[2].size() + grupo[3].size());
    for (auto& g : grupo) salida.insert(salida.end(), g.begin(), g.end());
}

std::string sistemaDe(int e) { return e >= 0 && e < (int)catDe.size() && catDe[e] < cat::C.size() ? cat::C[catDe[e]].nombre : ""; }

}  // namespace busca

// -------------------------------------------------------------- pantalla ---
constexpr int FILAS = 5, COLS = 10, TECLADO = 4;
constexpr float FY = 62, FH = 42;                            // resultados
constexpr float KX = 33, KY = 286, KW = 52, KH = 32, KPX = 58, KPY = 36;   // teclado
constexpr size_t LARGO_MAX = 40;

// La ultima fila: siete letras, el espacio (dos huecos) y borrar.
static std::string tecla(int f, int c) {
    static const char* const kFilas[TECLADO] = {"1234567890", "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
    if (f == 2 && c == 9) return estado::aj.idioma == 2 ? "Ç" : estado::aj.idioma <= 0 ? "Ñ" : "-";
    if (f == 3 && c >= 7) return c == 9 ? "borrar" : " ";
    return std::string(1, kFilas[f][c]);
}

static void consultar(App& a) {
    Uint64 t0 = SDL_GetPerformanceCounter();
    busca::consultar(a.busca, a.hallados);
    a.busGen = cat::gen;
    if (a.guion) fprintf(stderr, "TECLA '%s' hallados=%d us=%d\n", a.busca.c_str(), (int)a.hallados.size(),
                         (int)((SDL_GetPerformanceCounter() - t0) * 1000000 / SDL_GetPerformanceFrequency()));
    if (a.hallados.empty()) a.busLista = false;
}

static void cambiado(App& a) {
    a.busSel = a.busPrimera = 0;
    a.busToque = ahora;
    consultar(a);
}

void buscaAbrir(App& a) {
    a.busca.clear(); a.hallados.clear();
    a.busSel = a.busPrimera = 0;
    a.busFila = 1; a.busCol = 0;
    a.busLista = false;
    busca::preparar();
    a.busGen = cat::gen;
    a.capa = CAPA_BUSCAR;
    a.sucio = true;
}

void buscaPoner(App& a, const std::string& texto, const std::string& elegido) {
    buscaAbrir(a);
    a.busca = texto;
    consultar(a);
    int e = cat::buscar(elegido);
    for (size_t k = 0; k < a.hallados.size(); ++k) if (a.hallados[k] == e) a.busSel = (int)k;
    a.busLista = !a.hallados.empty();
}

void buscaRepasar(App& a) {
    std::string elegido = a.busSel < (int)a.hallados.size() && a.busGen == cat::gen ? cat::E[a.hallados[a.busSel]].clave() : "";
    int antes = a.busSel;
    consultar(a);
    int e = elegido.empty() ? -1 : cat::buscar(elegido);
    a.busSel = std::clamp(antes, 0, std::max(0, (int)a.hallados.size() - 1));
    for (size_t k = 0; e >= 0 && k < a.hallados.size(); ++k) if (a.hallados[k] == e) a.busSel = (int)k;
}

void buscaTeclear(App& a, const std::string& letra) {
    if (a.busca.size() + letra.size() > LARGO_MAX) return;
    if (letra == " " && (a.busca.empty() || a.busca.back() == ' ')) return;
    a.busca += letra;
    cambiado(a);
}

static void borrar(App& a) {
    while (!a.busca.empty() && ((unsigned char)a.busca.back() & 0xC0) == 0x80) a.busca.pop_back();
    if (!a.busca.empty()) a.busca.pop_back();
    cambiado(a);
}

void buscaEntrada(App& a, Accion ac) {
    int n = (int)a.hallados.size();
    a.busToque = ahora;
    if (a.busLista) {
        int paso = a.repeticion > 30 ? 5 : a.repeticion > 14 ? 2 : 1;
        auto mover = [&](int d) { a.busSel = std::clamp(a.busSel + d, 0, std::max(0, n - 1)); };
        switch (ac) {
        case A_ARRIBA: mover(-paso); break;
        case A_ABAJO:  if (a.busSel == n - 1 && a.repeticion == 0) a.busLista = false; else mover(paso); break;
        case A_L:      mover(-FILAS); break;
        case A_R:      mover(FILAS); break;
        case A_OK:     if (n > 0) abrir(a, a.hallados[std::clamp(a.busSel, 0, n - 1)]); break;
        case A_FAV:    if (n > 0) alternarFavorito(a, &cat::E[a.hallados[std::clamp(a.busSel, 0, n - 1)]]); break;
        case A_ATRAS: case A_OPC: a.busLista = false; break;
        default: break;
        }
        return;
    }
    auto aLista = [&]() { if (n > 0) a.busLista = true; };
    auto ancha = [&]() { if (a.busFila == 3 && a.busCol == 8) a.busCol = 7; };      // el espacio ocupa dos huecos
    switch (ac) {
    case A_IZQ:    ancha(); a.busCol = (a.busCol + COLS - 1) % COLS; ancha(); break;
    case A_DER:    a.busCol = a.busFila == 3 && (a.busCol == 7 || a.busCol == 8) ? 9 : (a.busCol + 1) % COLS; break;
    case A_ARRIBA: if (a.busFila > 0) --a.busFila; else if (a.repeticion == 0) aLista(); break;
    case A_ABAJO:  if (a.busFila < TECLADO - 1) ++a.busFila; break;
    case A_OK: {
        std::string t = tecla(a.busFila, a.busCol);
        if (t == "borrar") borrar(a); else buscaTeclear(a, t);
        break;
    }
    case A_ATRAS:
        if (!a.busca.empty()) borrar(a);
        else if (a.repeticion == 0) a.capa = CAPA_NO;      // mantener B borra todo, pero no se sale de golpe
        break;
    case A_OPC:    buscaTeclear(a, " "); break;
    case A_FAV:    if (!a.busca.empty()) { a.busca.clear(); cambiado(a); } break;
    case A_L: case A_R: case A_AJUSTES: aLista(); break;
    default: break;
    }
}

// "Super Nintendo  ·  (USA, Europe)": la coletilla del fichero distingue dos versiones del mismo juego.
static std::string pieDe(int i) {
    const Entrada& e = cat::E[i];
    std::string s = busca::sistemaDe(i);
    size_t p = e.ruta.empty() ? std::string::npos : e.nombre.find_first_of("([", 1);
    if (p == std::string::npos) return s;
    std::string cola = e.nombre.substr(p);
    for (unsigned char c : cola) if (c < 0x20 || c >= 0x7F) return s;
    return s + "  ·  " + cola;
}

static void fila(App& a, const Paleta& p, int i, float y, bool sel, bool& listada) {
    Entrada& e = cat::E[i];
    const float X = 24, W = 584;
    if (sel) {
        if (!p.selBorde) { rrect(X, y + 1, W, FH - 2, 8, rgb(0xFFFFFF, .15f)); rrect(X, y + 8, 4, FH - 16, 2, p.acento); }
        else { rrect(X, y + 1, W, FH - 2, 6, p.panel); rborde(X - 1, y, W + 2, FH, 7, 3, p.resalte); }
    }
    bool cargando = false;
    // Saber que portadas hay en una carpeta grande cuesta: se espera a que se deje de escribir, y de una en una.
    if (!cat::iconoBarato(e) && (listada || ahora - a.busToque < 250)) {
        Entrada t = e;
        t.iconoResuelto = true;
        dibPortada(t, 38, y + 4, 45, 34, false, 1);
        cargando = true;
    } else {
        listada |= !cat::iconoBarato(e);
        dibPortada(e, 38, y + 4, 45, 34, false, 1, &cargando);
    }
    if (cargando) a.animando = true;
    bool fav = estado::esFavorito(e.clave());
    texto(e.visible, 96, y + 3, 17, p.texto, IZQ, fav ? 470 : 500, sel);
    texto(pieDe(i), 96, y + 23, 12, p.tenue, IZQ, 470);
    if (fav) icono(I_ESTRELLA, 588, y + FH / 2, 16, p.oscuro ? rgb(0xFFD25A) : rgb(0xE09A1C));
}

void buscaDibujar(App& a) {
    Paleta p = paleta(a);
    kTemas[a.tema].fondo(a);
    if (a.busGen != cat::gen) buscaRepasar(a);
    int n = (int)a.hallados.size();
    a.busSel = std::clamp(a.busSel, 0, std::max(0, n - 1));

    // Lo escrito.
    float fin = dibEstado(a, 612, 32, p.texto, 15) - 4, w = fin - 24;
    rrect(24, 12, w, 40, 10, p.panel);
    rborde(24, 12, w, 40, 10, 2, a.busLista ? p.linea : p.resalte);
    icono(I_LUPA, 46, 32, 20, p.acento);
    std::string cuenta = a.busca.empty() ? "" : std::to_string(n);
    float hueco = w - 60 - (cuenta.empty() ? 0 : texto(cuenta, 24 + w - 14, 32 - altoTexto(14) / 2.f, 14, p.tenue, DER) + 22);
    if (a.busca.empty()) {
        rect(66, 21, 2, 22, p.acento);
        texto(TR("Escribe un nombre"), 74, 32 - altoTexto(18) / 2.f, 18, p.tenue, IZQ, (int)hueco - 8);
    } else {
        std::string t = a.busca;                 // si no cabe, se ve el final
        while (anchoTexto(t, 20) > hueco) { size_t k = 1; while (k < t.size() && ((unsigned char)t[k] & 0xC0) == 0x80) ++k; t.erase(0, k); }
        float tw = (float)texto(t, 66, 32 - altoTexto(20) / 2.f, 20, p.texto);
        if (t.back() == ' ') tw = (float)anchoTexto(t, 20);
        if (!a.busLista) rect(66 + tw + 2, 21, 2, 22, p.acento);
    }

    // Resultados.
    if (a.busSel < a.busPrimera) a.busPrimera = a.busSel;
    if (a.busSel >= a.busPrimera + FILAS) a.busPrimera = a.busSel - FILAS + 1;
    a.busPrimera = std::clamp(a.busPrimera, 0, std::max(0, n - FILAS));
    if (n == 0) {
        bool vacio = a.busca.empty();
        icono(I_LUPA, ANCHO / 2, 138, 46, conAlfa(p.tenue, .6f));
        texto(vacio ? TR("Busca en todos tus juegos y apps") : TR("No hay ningún juego con ese nombre"), ANCHO / 2, 174, 18, p.tenue, CENTRO, 580);
        if (vacio) texto(cuantosJuegos(cat::totalJuegos()), ANCHO / 2, 202, 14, p.tenue, CENTRO);
    }
    bool listada = false;
    for (int k = 0; k < FILAS && a.busPrimera + k < n; ++k)
        fila(a, p, a.hallados[a.busPrimera + k], FY + k * FH, a.busLista && a.busPrimera + k == a.busSel, listada);
    if (n > FILAS) {
        float alto = FILAS * FH - 8, th = std::max(20.f, alto * FILAS / n), ty = FY + 4 + (alto - th) * a.busPrimera / (float)(n - FILAS);
        rrect(618, FY + 4, 4, alto, 2, conAlfa(p.texto, .12f));
        rrect(618, ty, 4, th, 2, conAlfa(p.texto, .5f));
    }
    rect(24, 278, ANCHO - 48, 1, conAlfa(p.linea, .5f));

    // Teclado: primero todas las teclas y despues todas las letras, que asi van en menos tandas a la GPU.
    float at = a.busLista ? .45f : 1.f;
    for (int pasada = 0; pasada < 2; ++pasada)
        for (int f = 0; f < TECLADO; ++f)
            for (int c = 0; c < COLS; ++c) {
                if (f == 3 && c == 8) continue;
                bool espacio = f == 3 && c == 7;
                float x = KX + c * KPX, y = KY + f * KPY, w2 = espacio ? KW + KPX : KW;
                bool sel = !a.busLista && f == a.busFila && (c == a.busCol || (espacio && a.busCol == 8));
                if (pasada == 0) {
                    if (sel) halo(x - 1, y - 1, w2 + 2, KH + 2, 8, 6, conAlfa(p.resalte, .5f));
                    rrect(x, y, w2, KH, 7, sel ? p.acento : conAlfa(p.panel, at));
                    continue;
                }
                Color ct = sel ? p.pista : conAlfa(p.texto, at);
                std::string t = tecla(f, c);
                if (t == "borrar") icono(I_BORRAR, x + w2 / 2, y + KH / 2, 22, ct);
                else if (espacio) texto(TR("Espacio"), x + w2 / 2, y + KH / 2 - altoTexto(13) / 2.f, 13, ct, CENTRO, (int)w2 - 8);
                else texto(t, x + w2 / 2, y + KH / 2 - altoTexto(18) / 2.f, 18, ct, CENTRO, 0, sel);
            }

    rect(24, 434, ANCHO - 48, 1, conAlfa(p.linea, .5f));
    std::vector<Pista> ps{{"SELECT", TR("Salir"), 3}};
    if (a.busLista) {
        ps.push_back({"X", TR("Favorito"), 2});
        ps.push_back({"B", TR("Teclado"), 5});
        ps.push_back({"A", TR("Abrir"), 6});
    } else {
        if (n > 0) ps.push_back({"R1", TR("Resultados"), 4});
        else ps[0].peso = 1;
        if (!a.busca.empty()) ps.push_back({"Y", TR("Espacio"), 2});
        ps.push_back({"B", a.busca.empty() ? TR("Volver") : TR("Borrar"), 5});
        ps.push_back({"A", TR("Escribir"), 6});
    }
    dibPistas(ps, 612, 456, p.texto, p.pista, 24);
}
