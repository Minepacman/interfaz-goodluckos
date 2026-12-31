// Piezas que comparten los dos estilos: caratulas, barra de estado, pistas de botones y acciones.
#include "base.h"
#include <unordered_map>

Entrada* App::actual() {
    if (cat < 0 || cat >= (int)cat::C.size()) return nullptr;
    Categoria& c = cat::C[cat];
    if (c.ents.empty()) return nullptr;
    c.sel = std::clamp(c.sel, 0, (int)c.ents.size() - 1);
    return &cat::E[c.ents[c.sel]];
}

int filaInicio(const Categoria& c) {
    int n = (int)c.ents.size();
    return n > FILA_MAX ? FILA_MAX + 1 : n;   // el ultimo mosaico es TR("Ver todo")
}

// Mosaico de una consola, o de un juego suyo sin caratula: el color del sistema y encima su ilustracion.
static void dibConsola(Entrada& e, float x, float y, float w, float h, float alfa, bool* cargando) {
    using namespace graf;
    Color c = e.color, arriba = mezcla(c, rgb(0xFFFFFF), .16f), abajo = mezcla(c, rgb(0x000000), .42f);
    degradado4(x, y, w, h, conAlfa(arriba, alfa), conAlfa(c, alfa), conAlfa(c, alfa), conAlfa(abajo, alfa));
    bool carpeta = e.interna == INT_CONSOLA;
    if (carpeta || w < 90) {
        bool rotulo = carpeta && w >= 90;
        float iw = std::min(w * .84f, (h - (rotulo ? 20 : 0)) * .86f * 4 / 3.f), ih = iw * .75f;
        float cy = y + h / 2 - (rotulo ? (w >= 130 ? 12 : 8) : 0);
        consola(e.consola, e.color, std::round(x + (w - iw) / 2), std::round(cy - ih / 2), iw, ih, alfa, cargando);
        if (rotulo) {
            int px = w >= 130 ? 15 : 11, hueco = (int)w - 16;
            const std::string& t = anchoTexto(e.visible, px, true) <= hueco ? e.visible : e.corto;
            texto(t, x + w / 2, y + h - (w >= 130 ? 30 : 19), px, rgb(0xFFFFFF, alfa), CENTRO, hueco, true);
        }
        return;
    }
    // Juego sin caratula: su nombre arriba y la consola, mas tenue, en la esquina de abajo.
    bool grande = w >= 130;
    float iw = grande ? std::min(w, h * 4 / 3.f) * .42f : 44;
    consola(e.consola, e.color, std::round(x + w - iw - (grande ? 8 : 4)), std::round(y + h - iw * .75f - (grande ? 6 : 3)), iw, iw * .75f, alfa * .6f, cargando);
    int px = w >= 170 ? 18 : grande ? 15 : 11, alto = altoTexto(px), hueco = (int)w - (grande ? 20 : 10);
    float ty = y + (grande ? 28 : 7);
    int lineas = grande ? (h >= 150 ? 3 : 2) : (h >= 100 ? 5 : 2);
    for (auto& l : envolver(e.visible, px, hueco, lineas, true)) { texto(l, x + w / 2, ty, px, rgb(0xFFFFFF, alfa), CENTRO, hueco, true); ty += alto; }
    if (grande && !e.corto.empty()) texto(e.corto, x + 10, y + 8, 12, rgb(0xFFFFFF, .78f * alfa), IZQ, (int)w - 20, true);
}

// Caratula de un juego. Si no tiene imagen (o esta rota) se genera una con su color y su nombre.
static void portada(Entrada& e, float x, float y, float w, float h, bool cubrir, float alfa, bool* cargandoArte) {
    using namespace graf;
    std::string ruta = cat::arteDe(e, w, h);
    if (ruta.empty() || arteFallo(ruta)) ruta = cat::iconoDe(e);
    else cubrir = true;                       // las propias ya vienen con la forma del hueco
    if (cargandoArte && ruta.empty() && cat::iconoPendiente(e)) *cargandoArte = true;      // aun no se sabe si tiene
    if (e.consola >= 0 && (ruta.empty() || arteFallo(ruta))) { dibConsola(e, x, y, w, h, alfa, cargandoArte); return; }
    const Arte* ar = arte(ruta);
    bool pendiente = !ar && !arteFallo(ruta);
    float fund = ar ? std::min(1.f, (ahora - ar->listo) / 160.f) : 0.f;
    if (cargandoArte && (pendiente || (ar && fund < 1))) *cargandoArte = true;

    Color c = e.color;
    bool entera = ar && !ar->alfa && cubrir && fund >= 1;
    if (!entera) {
        Color arriba = mezcla(c, rgb(0xFFFFFF), .16f), abajo = mezcla(c, rgb(0x000000), .42f);
        if (ar && !ar->alfa && !cubrir) { arriba = abajo = rgb(0x000000, .35f); c = arriba; }
        degradado4(x, y, w, h, conAlfa(arriba, alfa), conAlfa(c, alfa), conAlfa(c, alfa), conAlfa(abajo, alfa));
    }
    if (!ar && !pendiente) {
        float m = std::min(w, h);
        if (w >= 130) {
            icono(e.glifo, x + w - m * .30f, y + h - m * .28f, m * .56f, rgb(0xFFFFFF, .13f * alfa));
            int px = w >= 170 ? 18 : 15;
            auto lineas = envolver(e.visible, px, (int)w - 24, 3, true);
            int alto = altoTexto(px);
            float ty = y + h * .46f - lineas.size() * alto / 2.f;
            for (auto& l : lineas) { texto(l, x + w / 2, ty, px, rgb(0xFFFFFF, alfa), CENTRO, (int)w - 20, true); ty += alto; }
            if (!e.corto.empty()) texto(e.corto, x + 10, y + 8, 12, rgb(0xFFFFFF, .78f * alfa), IZQ, (int)w - 20, true);
        } else {
            icono(e.glifo, x + w / 2, y + h / 2, m * .56f, rgb(0xFFFFFF, .9f * alfa));
        }
    }
    if (ar) {
        if (ar->alfa) {
            // Logotipo suelto: centrado y con aire. Imagen grande con margenes transparentes: casi entera.
            bool logo = ar->logo();
            float cw = logo ? std::min(w, h) * .74f : w * .96f, ch = logo ? cw : h * .96f;
            float esc = std::min(std::min(cw / ar->w, ch / ar->h), 2.f);
            float dw = ar->w * esc, dh = ar->h * esc;
            dibArte(ar, x + (w - dw) / 2, y + (h - dh) / 2, dw, dh, false, alfa * fund);
        } else {
            dibArte(ar, x, y, w, h, cubrir, alfa * fund);
        }
    }
}

void dibPortada(Entrada& e, float x, float y, float w, float h, bool cubrir, float alfa, bool* cargandoArte) {
    portada(e, x, y, w, h, cubrir, alfa, cargandoArte);
    if (!e.reciente || w < 90) return;      // abierto hace poco: un reloj en la esquina de abajo
    graf::circulo(x + 15, y + h - 15, 10, rgb(0x000000, .55f * alfa));
    graf::icono(I_RELOJ, x + 15, y + h - 15, 14, rgb(0xFFFFFF, alfa));
}

void dibEspera(float cx, float cy, float r, Color c) {
    int paso = (int)(graf::ahora / 90) % 8;
    for (int i = 0; i < 8; ++i) {
        float an = i * 0.7853982f, k = ((i - paso + 7) % 8) / 7.f;
        graf::circulo(cx + r * std::cos(an), cy + r * std::sin(an), std::max(1.f, r * .24f), conAlfa(c, .15f + .85f * k));
    }
}

float dibEstado(const App& a, float xDer, float cy, Color c, int px, bool sinHora) {
    using namespace graf;
    float x = xDer;
    float ty = cy - altoTexto(px) / 2.f;
    if (a.bat >= 0) {
        float bx = x - 27, by = cy - 6.5f;
        rborde(bx, by, 24, 13, 3, 2, c);
        rect(bx + 24, cy - 3, 2.5f, 6, c);
        Color nivel = a.bat <= 15 && !a.cargando ? rgb(0xE5484D) : c;
        rrect(bx + 3.5f, by + 3.5f, std::max(2.f, 17 * a.bat / 100.f), 6, 1, nivel);
        x = bx - 7;
        x -= texto(std::to_string(a.bat) + "%", x, ty, px, c, DER);
        if (a.cargando) { icono(I_RAYO, x - 9, cy, 14, c); x -= 16; }
        x -= 14;
    }
    if (!a.hora.empty() && !sinHora) x -= texto(a.hora, x, ty, px, c, DER) + 12;
    if (!cat::errores.empty()) {      // la ultima lectura de la tarjeta fallo: que se vea en todas las pantallas
        circulo(x - 9, cy, 9, rgb(0xF0A52B));
        texto("!", x - 9, cy - altoTexto(13) / 2.f, 13, rgb(0x1A1A1A), CENTRO, 0, true);
        x -= 30;
    }
    if (cat::leyendo()) { dibEspera(x - 9, cy, 7, c); x -= 30; }      // se esta releyendo la tarjeta en segundo plano
    return x;
}

// Pista de boton alineada a la derecha: "(A) Abrir". Devuelve el borde izquierdo para encadenar.
float dibPista(float xDer, float cy, const char* boton, const std::string& txt, Color c, Color fondo) {
    using namespace graf;
    const int px = 14;
    float x = xDer - texto(txt, xDer, cy - altoTexto(px) / 2.f, px, c, DER);
    std::string b = boton;
    if (b.size() == 1) {
        circulo(x - 17, cy, 10, c);
        texto(b, x - 17, cy - altoTexto(12) / 2.f, 12, fondo, CENTRO, 0, true);
        return x - 17 - 10 - 16;
    }
    float bw = anchoTexto(b, 11, true) + 14;
    rrect(x - 7 - bw, cy - 9, bw, 18, 9, c);
    texto(b, x - 7 - bw / 2, cy - altoTexto(11) / 2.f, 11, fondo, CENTRO, 0, true);
    return x - 7 - bw - 16;
}

float dibPistas(std::vector<Pista> ps, float xDer, float cy, Color c, Color fondo, float xIzq) {
    auto total = [&]() {
        int t = -16;
        for (auto& p : ps) {
            std::string b = p.boton;
            t += graf::anchoTexto(p.texto, 14) + (b.size() == 1 ? 43 : graf::anchoTexto(b, 11, true) + 37);
        }
        return t;
    };
    while (ps.size() > 1 && total() > xDer - xIzq)
        ps.erase(std::min_element(ps.begin(), ps.end(), [](const Pista& l, const Pista& r) { return l.peso < r.peso; }));
    for (auto& p : ps) xDer = dibPista(xDer, cy, p.boton, p.texto, c, fondo);
    return xDer;
}

// En que puesto de la lista esta el cursor. Los recientes de una consola, que van delante, se cuentan aparte.
std::string posicion(const Categoria& c, const char* plantilla) {
    int n = (int)c.ents.size(), r = c.recientes;
    if (n == 0) return "";
    if (c.sel < r) return std::string(TR("Recientes")) + "  " + rellena(plantilla, {std::to_string(c.sel + 1), std::to_string(r)});
    return rellena(plantilla, {std::to_string(c.sel - r + 1), std::to_string(n - r)});
}

// Tecla dibujada como pastilla con borde ("SELECT", "L1"). x es el borde izquierdo.
void dibTecla(float x, float cy, const std::string& t, Color c, Color fondo, float* ancho) {
    using namespace graf;
    float w = std::max(24.f, (float)anchoTexto(t, 12, true) + 16);
    rrect(x, cy - 11, w, 22, 11, c);
    texto(t, x + w / 2, cy - altoTexto(12) / 2.f, 12, fondo, CENTRO, 0, true);
    if (ancho) *ancho = w;
}

// Pone en uso la lista recien leida y deja la categoria y el cursor donde estaban: se buscan por
// identificador y por juego, no por posicion, porque la lista puede haber crecido o encogido.
cat::Resultado ponerBiblioteca(App& a, cat::Lectura* l) {
    auto& C = cat::C;
    std::string catId = a.cat >= 0 && a.cat < (int)C.size() ? C[a.cat].id : std::string();
    int catPos = a.cat;
    std::unordered_map<std::string, std::pair<std::string, int>> cursores;
    for (auto& c : C) {
        std::string clave;
        if (!c.ents.empty()) clave = cat::E[c.ents[std::clamp(c.sel, 0, (int)c.ents.size() - 1)]].clave();
        cursores[c.id] = {clave, c.sel};
    }
    int antes = cat::totalJuegos();
    bool habiaFallo = !cat::errores.empty();
    cat::Resultado res = cat::poner(l);
    int avisarNivel = res.avisar;
    bool ok = res.bien;
    if (!res.puesta && ok) return res;      // nada habia cambiado
    if (!res.puesta) {               // no se pudo leer: sigue en uso la lista anterior, intacta
        if (avisarNivel == 1 || avisarNivel == 2) avisar(a, cat::completa ? TR("No se pudo leer la tarjeta. Se conserva la lista anterior") : TR("Biblioteca incompleta: no se pudo leer parte de la tarjeta"));
        a.sucio = true;
        return res;
    }
    estado::aplicarListas();
    estado::anotarBiblioteca(res.motivo);
    for (auto& c : C) {
        auto it = cursores.find(c.id);
        if (it == cursores.end()) { c.sel = 0; continue; }
        int n = (int)c.ents.size(), e = it->second.first.empty() ? -1 : cat::buscar(it->second.first);
        c.sel = std::clamp(it->second.second, 0, std::max(0, n - 1));
        if (e >= 0 && (n == 0 || c.ents[c.sel] != e))
            for (int k = n - 1; k >= 0; --k) if (c.ents[k] == e) { c.sel = k; break; }      // el de la lista, no su copia de recientes
    }
    int ci = cat::buscarCategoria(catId);
    bool eraConsola = catId.compare(0, 2, "c:") == 0;
    if (ci < 0 && eraConsola) ci = cat::buscarCategoria("consolas");      // la consola se quedo sin juegos
    if (ci < 0 && !eraConsola && catPos >= 0 && catPos < (int)C.size() && C[catPos].consola < 0) ci = catPos;
    a.cat = ci >= 0 ? ci : (int)cat::TODO;
    Categoria& c = C[a.cat];
    a.psCat = a.an[0] = (float)posNivel(a); a.psSel = (float)c.sel;
    if (c.ents.empty() || (eraConsola && !dentroConsola(a))) a.swRejilla = false;
    int m = filaInicio(c);
    bool enVerTodo = !a.swRejilla && a.swFila >= FILA_MAX;      // estaba sobre el mosaico TR("Ver todo")
    a.swFila = enVerTodo ? std::max(0, m - 1) : std::min(c.sel, std::max(0, m - 1));
    a.swRejObj = a.swRejScroll = -1;
    a.menuDe = -1;
    a.vistaSucia = true;
    capaCatalogoNuevo(a);
    a.sucio = true;
    int ahoraN = cat::totalJuegos();
    if (!ok) { if (avisarNivel == 1 || avisarNivel == 2) avisar(a, TR("Biblioteca incompleta: no se pudo leer parte de la tarjeta")); }
    else if (avisarNivel == 2 || (avisarNivel && (ahoraN != antes || habiaFallo))) {
        std::string t = rellena(TR("Biblioteca actualizada: {}"), {cuantosJuegos(ahoraN)});
        if (ahoraN != antes) t += " (" + std::string(ahoraN > antes ? "+" : "") + std::to_string(ahoraN - antes) + ")";
        avisar(a, t);
    }
    return res;
}

void avisar(App& a, const std::string& s) {
    a.aviso = s;
    a.avisoHasta = graf::ahora + 2200;
    a.sucio = true;
}

void irCategoria(App& a, int nueva) {
    nueva = std::clamp(nueva, 0, (int)cat::C.size() - 1);
    if (nueva == a.cat) return;
    a.cat = nueva;
    Categoria& c = cat::C[a.cat];
    c.sel = std::clamp(c.sel, 0, std::max(0, (int)c.ents.size() - 1));
    a.psSel = (float)c.sel;
    a.psLista = 0;
    a.swFila = std::min(c.sel, std::max(0, filaInicio(c) - 1));
    a.swObj = a.swScroll = 0;
    a.swFoco = 0;
    a.swRejObj = a.swRejScroll = -1;      // la rejilla recoloca el desplazamiento
}

void moverCategoria(App& a, int delta) {
    const std::vector<int>& v = nivel(a);
    if (!v.empty()) irCategoria(a, v[std::clamp(posNivel(a) + delta, 0, (int)v.size() - 1)]);
}

bool dentroConsola(const App& a) { return a.cat >= 0 && a.cat < (int)cat::C.size() && cat::C[a.cat].consola >= 0; }

const std::vector<int>& nivel(const App& a) {
    static std::vector<int> v[2];
    static unsigned para = 0;
    if (para != cat::gen) {
        v[0].clear(); v[1].clear();
        for (int i = 0; i < (int)cat::C.size(); ++i) v[cat::C[i].consola >= 0].push_back(i);
        para = cat::gen;
    }
    return v[dentroConsola(a)];
}

int posNivel(const App& a) {
    const std::vector<int>& v = nivel(a);
    for (size_t k = 0; k < v.size(); ++k) if (v[k] == a.cat) return (int)k;
    return 0;
}

bool esCarpeta(const Entrada* e) { return e && e->interna == INT_CONSOLA; }
bool sinCaratula(Entrada& e) { return e.consola >= 0 && e.arte.empty() && (e.interna == INT_CONSOLA || cat::iconoDe(e).empty()); }

// Entrar o salir de una consola: la barra de categorias cambia entera, asi que no se desliza; aparece.
static void cambiarNivel(App& a, int nueva) {
    irCategoria(a, nueva);
    a.psCat = a.an[0] = (float)posNivel(a);
    a.nivelT = 0;
    // En el estilo Switch una consola se ve siempre como rejilla; fuera, la fila de inicio.
    a.swRejilla = a.tema == T_SW && dentroConsola(a) && !cat::C[a.cat].ents.empty();
}

void entrarConsola(App& a, const Entrada& e) {
    int ci = cat::buscarCategoria(e.destino);
    if (ci < 0) return;
    a.vieneDe = cat::C[a.cat].id;
    cambiarNivel(a, ci);
}

bool salirConsola(App& a) {
    if (!dentroConsola(a)) return false;
    std::string id = cat::C[a.cat].id;
    int ci = cat::buscarCategoria(a.vieneDe == "todo" ? "todo" : "consolas");      // las dos tienen las carpetas
    if (ci < 0) return false;
    cambiarNivel(a, ci);
    Categoria& c = cat::C[ci];               // el cursor, sobre la consola de la que se sale
    for (size_t k = 0; k < c.ents.size(); ++k) if (cat::E[c.ents[k]].destino == id) c.sel = (int)k;
    a.psSel = (float)c.sel;
    a.swFila = std::min(c.sel, std::max(0, filaInicio(c) - 1));
    if (a.tema == T_SW && c.sel >= FILA_MAX) a.swRejilla = true;      // no cabe en la fila: la rejilla de consolas
    return true;
}

void alternarFavorito(App& a, Entrada* e) {
    if (!e) e = a.actual();
    if (!e || e->interna != INT_NO) return;
    std::string clave = e->clave();
    bool era = estado::esFavorito(clave);
    estado::alternarFavorito(clave);
    if (a.cat == cat::FAVORITOS) {
        Categoria& c = cat::C[a.cat];
        a.swFila = std::min(a.swFila, std::max(0, filaInicio(c) - 1));
    }
    avisar(a, era ? TR("Quitado de favoritos") : TR("Añadido a favoritos"));
}

void abrirOpciones(App& a) {
    Entrada* e = a.actual();
    a.menu.clear();
    a.menuSel = 0;
    if (!e || e->interna != INT_NO) {      // una consola o una lista vacia: solo queda buscar
        a.menuTitulo = TR("Opciones");
        a.menu = {{TR("Buscar un juego"), M_BUSCAR, I_LUPA}, {TR("Cancelar"), M_CANCELAR, I_FLECHA_IZQ}};
        capaAbrir(a, CAPA_MENU);
        return;
    }
    a.menuTitulo = e->visible;
    a.menu.push_back({estado::esFavorito(e->clave()) ? TR("Quitar de favoritos") : TR("Añadir a favoritos"), M_FAVORITO, I_ESTRELLA});
    a.menu.push_back({estado::leerArranque() == e->clave() ? TR("No abrir al encender") : TR("Abrir al encender la consola"), M_ARRANQUE, I_RAYO});
    a.menu.push_back({TR("Buscar un juego"), M_BUSCAR, I_LUPA});
    a.menu.push_back({TR("Cancelar"), M_CANCELAR, I_FLECHA_IZQ});
    capaAbrir(a, CAPA_MENU);
}

void abrirEnergia(App& a) {
    a.menuTitulo = TR("Energía");
    a.menu = {{TR("Apagar la consola"), M_APAGAR, I_ENCENDIDO}, {TR("Reiniciar"), M_REINICIAR, I_REINICIAR}, {TR("Cancelar"), M_CANCELAR, I_FLECHA_IZQ}};
    a.menuSel = 2;
    capaAbrir(a, CAPA_MENU);
}

void abrir(App& a, int idx) {
    if (idx < 0 || idx >= (int)cat::E.size()) return;
    Entrada& e = cat::E[idx];
    switch (e.interna) {
    case INT_CONSOLA:  entrarConsola(a, e); return;
    case INT_AJUSTES:  capaAbrir(a, CAPA_AJUSTES); return;
    case INT_APAGAR:
        a.menuTitulo = TR("¿Apagar la consola?");
        a.menu = {{TR("Apagar"), M_APAGAR, I_ENCENDIDO}, {TR("Cancelar"), M_CANCELAR, I_FLECHA_IZQ}};
        a.menuSel = 1; capaAbrir(a, CAPA_MENU); return;
    case INT_REINICIAR:
        a.menuTitulo = TR("¿Reiniciar la consola?");
        a.menu = {{TR("Reiniciar"), M_REINICIAR, I_REINICIAR}, {TR("Cancelar"), M_CANCELAR, I_FLECHA_IZQ}};
        a.menuSel = 1; capaAbrir(a, CAPA_MENU); return;
    default: break;
    }
    a.menuDe = idx;
    a.abriendo = e.visible;
    a.abriendoIcono = e.arte.empty() ? "" : e.arte + "/icono.png";
    a.abriendoDesde = 0;
    a.abriendoSigue = true;      // el bucle principal continua en abrirSigue
    a.sucio = true;
    sis::comprobar(e.ruta.empty() ? "" : sis::raiz(e.ruta));      // una ROM pudo borrarse: se mira antes, sin parar el dibujo
}

void abrirSigue(App& a) {
    a.abriendoSigue = false;
    Entrada& e = cat::E[a.menuDe];
    std::string clave = e.clave();
    estado::Posicion pos;
    const Categoria& c = cat::C[a.cat];
    pos.cat = c.id;
    pos.rejilla = a.swRejilla;
    pos.vieneDe = dentroConsola(a) ? a.vieneDe : "";
    pos.recientes = c.sel < c.recientes;
    if (a.capa == CAPA_BUSCAR) {           // al volver, la misma busqueda; debajo queda la lista en la que se estaba
        pos.buscando = true; pos.busca = a.busca; pos.hallado = clave;
        if (const Entrada* debajo = a.actual()) pos.clave = debajo->clave();
    } else pos.clave = clave;
    if (e.catOrig != "System" && e.catOrig != "Terminal") estado::anotarReciente(clave);
    estado::guardarPosicion(pos);
    sis::lanzar(e);           // el bucle principal pinta el aviso y espera la respuesta
}
