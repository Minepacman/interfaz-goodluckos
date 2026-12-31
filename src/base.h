// Interfaz: lanzador de juegos con varios estilos para goodluckOS.
// Declaraciones compartidas por todos los modulos.
#pragma once
#include <SDL2/SDL.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <initializer_list>
#include <string>
#include <vector>

constexpr int ANCHO = 640;
constexpr int ALTO  = 480;
#define INTERFAZ_VERSION "1.5"

// ---------------------------------------------------------------- color ---
struct Color { Uint8 r = 255, g = 255, b = 255, a = 255; };

inline Color rgb(Uint32 hex, float alfa = 1.f) {
    return { (Uint8)(hex >> 16), (Uint8)(hex >> 8), (Uint8)hex, (Uint8)std::lround(255 * std::clamp(alfa, 0.f, 1.f)) };
}
inline Color conAlfa(Color c, float alfa) {
    c.a = (Uint8)std::lround(c.a * std::clamp(alfa, 0.f, 1.f));
    return c;
}
inline Color mezcla(Color a, Color b, float t) {
    t = std::clamp(t, 0.f, 1.f);
    return { (Uint8)(a.r + (b.r - a.r) * t), (Uint8)(a.g + (b.g - a.g) * t),
             (Uint8)(a.b + (b.b - a.b) * t), (Uint8)(a.a + (b.a - a.a) * t) };
}
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }

// -------------------------------------------------------------- dibujo ---
enum Icono {
    I_RELOJ, I_ESTRELLA, I_MANDO, I_PORTATIL, I_CARTUCHO, I_DISCO, I_ARCADE, I_REJILLA,
    I_ENGRANAJE, I_ENCENDIDO, I_REINICIAR, I_INTERFAZ, I_SOL, I_ALTAVOZ, I_INFO,
    I_FLECHA_IZQ, I_FLECHA_DER, I_TERMINAL, I_MONITOR, I_TODOS, I_MARCA, I_RAYO, I_NUM_ICONOS
};
enum Alin { IZQ, CENTRO, DER };

struct Arte {
    SDL_Texture* tex = nullptr;
    int w = 0, h = 0;
    bool alfa = false;      // tiene zonas transparentes (logotipo suelto)
    Uint32 listo = 0;       // instante en que termino de cargarse (para el fundido)
    bool logo() const { return alfa && w < 200 && h < 190; }      // suelto y pequeno; una caratula cuadrada queda en 192 x 192
};

namespace graf {
extern SDL_Renderer* R;
extern Uint32 ahora;        // reloj de la interfaz en ms (lo fija el bucle principal)
extern int llamadas;        // ordenes de dibujo enviadas en el cuadro en curso (para medir)

bool iniciar(SDL_Renderer* r);
void cerrar();
void finCuadro();

void rect(float x, float y, float w, float h, Color c);
void degradadoV(float x, float y, float w, float h, Color arriba, Color abajo);
void degradado4(float x, float y, float w, float h, Color ai, Color ad, Color bi, Color bd);
void rrect(float x, float y, float w, float h, float r, Color c);
void rborde(float x, float y, float w, float h, float r, int grosor, Color c);
void halo(float x, float y, float w, float h, float r, int ext, Color c);
void circulo(float cx, float cy, float r, Color c);
void anillo(float cx, float cy, float r, int grosor, Color c);
void icono(Icono i, float cx, float cy, float tam, Color c);

int  anchoTexto(const std::string& s, int px, bool negrita = false);
int  altoTexto(int px);
// Dibuja una linea; y es el borde superior. Con maxW recorta y pone puntos suspensivos.
int  texto(const std::string& s, float x, float y, int px, Color c, Alin a = IZQ, int maxW = 0, bool negrita = false);
std::vector<std::string> envolver(const std::string& s, int px, int maxW, int maxLineas, bool negrita = false);

// Caratulas: se decodifican en hilos aparte. Devuelve nullptr mientras no este lista.
const Arte* arte(const std::string& ruta);
bool arteFallo(const std::string& ruta);
int  artePendiente();
bool bombearArte();          // sube a la GPU lo ya decodificado; true si hubo novedades
void dibArte(const Arte* a, float x, float y, float w, float h, bool cubrir, float alfa);
}

// ------------------------------------------------------------ catalogo ---
enum Interna { INT_NO = 0, INT_AJUSTES, INT_APAGAR, INT_REINICIAR };

struct Entrada {
    std::string nombre;      // nombre tal cual (clave, igual que en Puppy)
    std::string visible;     // nombre que se muestra
    std::string desc;
    std::string cmd;         // orden completa, o plantilla si viene de un [ARCHIVE]
    std::string ruta;        // fichero de la ROM (solo [ARCHIVE])
    std::string icono;
    std::string catOrig;     // categoria original del .puppy
    int archivo = -1;        // indice del [ARCHIVE] del que sale, o -1
    bool iconoResuelto = false;
    std::string arte;        // carpeta con sus imagenes propias (portada, banner...), o vacio
    bool terminal = false;
    Color color;
    Icono glifo = I_MANDO;
    std::string corto;       // etiqueta corta del sistema ("SNES")
    Interna interna = INT_NO;
    std::string clave() const { return catOrig + "\t" + nombre; }
};

struct Categoria {
    std::string id, nombre, corto;
    Icono icono = I_REJILLA;
    Color color;
    std::vector<int> ents;   // indices en el vector global de entradas
    int sel = 0;
};

namespace cat {
extern std::vector<Entrada> E;
extern std::vector<Categoria> C;
enum { RECIENTES = 0, FAVORITOS = 1, TODO = 2 };   // siempre existen, aunque esten vacias
extern unsigned gen;                         // numero de catalogo: cambia cada vez que se relee
extern std::vector<std::string> errores;     // lecturas fallidas del ultimo intento
extern bool completa;                        // el catalogo en uso se leyo entero
extern Uint64 firmaCargada;                  // huella de las carpetas cuando se leyo el catalogo en uso
extern int ultimaCargaMs;
bool cargar(const char* motivo);             // false: alguna lectura fallo (si habia catalogo, se conserva)
Uint64 firma();                              // huella actual de las carpetas (solo stat, barata)
int totalJuegos();
std::string resumen();
const std::string& iconoDe(Entrada& e);
std::string arteDe(const Entrada& e, float w, float h);   // imagen propia mas parecida a ese hueco, o ""
std::string arteBanner(const Entrada& e);
std::string ordenDe(const Entrada& e);
int buscar(const std::string& clave);
int buscarCategoria(const std::string& id);
}

// -------------------------------------------------------------- estado ---
struct Ajustes {
    std::string interfaz;    // "", "ps", "sw" o "puppy"
    bool swOscuro = false;
    int psColor = 0;
    bool animado = true;
    bool inicioRecientes = false;   // al encender: false abre la Biblioteca completa, true los Recientes
    int sonido = -1;                // -1 segun el estilo (los dos primeros, callados), 0 no, 1 bajo, 2 medio
    int idioma = -1;                // indice en kIdiomas; -1 si todavia no se eligio
    bool verFps = false;            // medidor de cuadros por segundo en una esquina
};

namespace estado {
extern Ajustes aj;
extern std::vector<std::string> recientes, favoritos;
extern bool falloGuardar;
void cargar();
bool guardarAjustes();
bool guardarListas();
bool esFavorito(const std::string& clave);
void alternarFavorito(const std::string& clave);
void anotarReciente(const std::string& clave);
void aplicarListas();        // vuelca recientes y favoritos a sus categorias
void anotarBiblioteca(const char* motivo);   // deja constancia en biblioteca.log si la lista cambio
void guardarPosicion(const std::string& catId, const std::string& clave, bool rejilla);
bool leerPosicion(std::string& catId, std::string& clave, bool& rejilla);
std::string leerArranque();  // clave del juego que arranca al encender (como en Puppy)
void ponerArranque(const Entrada* e);
}

// ------------------------------------------------------------- idiomas ---
struct Idioma { const char* id; const char* nombre; const char* elige; };
constexpr int N_IDIOMAS = 6;
extern const Idioma kIdiomas[N_IDIOMAS];
int idiomaDe(const std::string& id);         // -1 si no existe
const char* TR(const char* es);               // el texto en el idioma elegido (la clave es el espanol)
std::string rellena(const char* plantilla, std::initializer_list<std::string> valores);   // "{}" por cada valor
std::string cuantosJuegos(int n);

// ------------------------------------------------------------- sistema ---
namespace sis {
std::string raiz(const std::string& ruta);   // antepone INTERFAZ_RAIZ en las pruebas
int  bateria(bool* cargando);
std::string hora();
bool brillo(int* valor, int* max);
void ponerBrillo(int valor);
int  volumen();
void ponerVolumen(int v);
bool lanzar(const Entrada& e);
void apagar();
void reiniciar();
}

// ------------------------------------------------------------ vigilante ---
namespace vigia {
extern std::atomic<const char*> punto;       // que esta haciendo el bucle principal
void iniciar();
void latir(int tema);                        // una vez por vuelta del bucle
void terminar();
struct Paso { const char* antes; explicit Paso(const char* p) : antes(punto.exchange(p)) {} ~Paso() { punto = antes; } };
}

// ------------------------------------------------------------------ app ---
enum Accion { A_NADA, A_ARRIBA, A_ABAJO, A_IZQ, A_DER, A_OK, A_ATRAS, A_FAV, A_OPC, A_AJUSTES, A_L, A_R, A_SELECTOR };
enum Capa { CAPA_NO, CAPA_AJUSTES, CAPA_SELECTOR, CAPA_MENU, CAPA_CONTROLES, CAPA_IDIOMA };

struct OpcionMenu { std::string texto; int id; Icono icono; };

struct App {
    int tema = 0;                 // indice en kTemas
    int cat = 0;
    Capa capa = CAPA_NO;
    bool salir = false;
    int codigoSalida = 0;

    float dt = 0;                 // segundos del cuadro
    float tAmbiente = 0;          // tiempo de las animaciones de fondo
    bool animando = false;        // algun valor sigue moviendose: pedir otro cuadro
    bool sucio = true;
    int repeticion = 0;           // cuantas veces seguidas se repitio la direccion mantenida
    bool guion = false;           // modo de pruebas con entrada guionizada
    bool verFps = false; int fps = 0, llamadasCuadro = 0;   // medidor opcional (Ajustes > Mostrar FPS)

    // Estilo PlayStation
    float psCat = 0, psSel = 0, psLista = 1;
    std::string fondoRuta, fondoQuiere; float fondoAlfa = 0; Uint32 fondoDesde = 0;

    // Estilo Switch
    int swFoco = 0, swBoton = 0, swFila = 0;
    bool swRejilla = false;
    float swScroll = 0, swObj = 0, swRejScroll = 0, swRejObj = 0;

    // Estilos nuevos: cada uno usa estos valores a su manera (se ponen a cero al cambiar de estilo)
    int foco = 0;                 // zona con el foco (0 la principal)
    float an[4] = {0, 0, 0, 0};   // posiciones animadas

    // Capas
    int ajSel = 0; float ajScroll = 0;
    int idSel = 0;
    int selSel = 0; bool selObligado = false; float selScroll = 0;
    SDL_Texture* vista[9] = {}; bool vistaLista[9] = {}; bool vistaSucia = false; Uint32 vistaHecha = 0;
    std::string menuTitulo; std::vector<OpcionMenu> menu; int menuSel = 0; int menuDe = -1;
    float capaAlfa = 0;

    std::string aviso; Uint32 avisoHasta = 0;
    std::string abriendoIcono;
    std::string abriendo; Uint32 abriendoDesde = 0;

    int bat = -1; bool cargando = false; std::string hora;

    Entrada* actual();            // entrada seleccionada en la categoria actual
};

struct Paleta {
    Color fondo, panel, texto, tenue, acento, resalte, linea;
    bool oscuro;
    bool selBorde = false;        // la fila elegida se marca con un borde (si no, con una barra translucida)
    Color pista, menu;            // color de la letra dentro de las pistas de boton; fondo de los menus
};

// Un estilo: como se llama, como se pinta y como responde al mando.
enum { T_PS, T_SW, T_360, T_XBOX, T_SERIES, T_DS, T_WII, T_STEAM, N_TEMAS };
struct TemaDef {
    const char* id;               // lo que se guarda en ajustes.ini
    const char* nombre;
    const char* desc;
    void (*dibujar)(App&, bool vistaPrevia);
    void (*entrada)(App&, Accion);
    Paleta (*paleta)(const App&);
    void (*fondo)(App&);          // fondo de Ajustes y Controles
    const char* lr;               // que hacen L1 y R1 en este estilo (pagina de controles)
    const char* cruceta;          // y la cruceta
};
extern const TemaDef kTemas[N_TEMAS];
int temaDe(const std::string& id);          // -1 si no existe
void temaPoner(App& a, int tema);           // cambia de estilo y recoloca lo que haga falta

namespace sonido {
enum Ev { MOVER, ACEPTAR, ATRAS, ABRIR, N_EV };
void tocar(int tema, Ev e);       // no bloquea: el dispositivo se abre y se cierra en otro hilo
void soltar();                    // deja acabar lo que suena y suelta el dispositivo (antes de abrir un juego)
void terminar();                  // al salir del programa
int nivel(int tema);              // 0 no, 1 bajo, 2 medio, ya resuelto el "segun el estilo"
}

inline bool acercar(float& v, float objetivo, float dt, float vel = 14.f) {
    float d = objetivo - v;
    if (std::fabs(d) < 0.002f * std::max(1.f, std::fabs(objetivo)) + 0.01f) { v = objetivo; return false; }
    v += d * (1.f - std::exp(-vel * dt));
    return true;
}

// comun.cpp
Paleta paleta(const App& a);
void dibPortada(Entrada& e, float x, float y, float w, float h, bool cubrir, float alfa, bool* cargandoArte = nullptr);
float dibEstado(const App& a, float xDer, float cy, Color c, int px = 15, bool sinHora = false);   // reloj y bateria; devuelve x izquierda
float dibPista(float xDer, float cy, const char* boton, const std::string& texto, Color c, Color fondo);
void avisar(App& a, const std::string& s);
void abrir(App& a, int indiceEntrada);
void moverCategoria(App& a, int delta);
void abrirOpciones(App& a);
void abrirEnergia(App& a);
void alternarFavorito(App& a);
// Relee la tarjeta conservando categoria y cursor. forzar: aunque la huella no haya cambiado.
// avisar: 0 nunca, 1 si cambio algo o fallo, 2 siempre, 3 solo si cambio. Devuelve true si se releyo bien.
bool revisarBiblioteca(App& a, const char* motivo, bool forzar, int avisar);
void dibTecla(float x, float cy, const std::string& t, Color c, Color fondo, float* ancho = nullptr);
#define COMBO_SELECTOR "SELECT + X"
int filaInicio(const Categoria& c);   // mosaicos de la fila de inicio del estilo Switch
constexpr int FILA_MAX = 12;
enum { M_CANCELAR = 0, M_FAVORITO, M_ARRANQUE, M_APAGAR, M_REINICIAR };

// temas
void psDibujar(App& a, bool vistaPrevia = false);
void psEntrada(App& a, Accion ac);
void psFondo(App& a, bool conArte);
void swDibujar(App& a, bool vistaPrevia = false);
void swEntrada(App& a, Accion ac);
#define TEMA(x) void x##Dibujar(App& a, bool vistaPrevia); void x##Entrada(App& a, Accion ac); Paleta x##Paleta(const App& a); void x##Fondo(App& a);
TEMA(x360) TEMA(xbox) TEMA(series) TEMA(ds) TEMA(wii) TEMA(steam)
#undef TEMA
// Piezas que comparten los estilos nuevos (temas.cpp)
void listaMover(App& a, int d);                       // mueve el cursor de la categoria actual
void accionComun(App& a, Accion ac);                  // A, X, Y y START, iguales en todos
float pistasComunes(const App& a, float xDer, float cy, Color c, Color fondo, bool volver = false);
const char* vacioMsg(const App& a);
std::string fondoDe(Entrada* e);                      // imagen de un juego para llenar la pantalla
void fondoSeguir(App& a);                             // lleva a.fondoRuta y a.fondoAlfa hacia la del elegido
Color psTinte(int i);
const char* psNombreColor(int i);
constexpr int PS_COLORES = 8;

// capas.cpp
void capaAbrir(App& a, Capa c);
void capaDibujar(App& a);
void capaEntrada(App& a, Accion ac);
void capaLiberar(App& a);
void capaCatalogoNuevo(App& a);       // el catalogo se releyo: los indices guardados ya no valen
