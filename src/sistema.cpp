// Trato con el sistema: bateria, hora, brillo, volumen, apagado y lanzamiento de juegos.
// Se usan los mismos mecanismos que ya trae goodluckOS (appctl, doas, amixer, sysfs).
#include "base.h"
#include <cstdio>
#include <cerrno>
#include <cstring>
#include <ctime>
#include <dirent.h>
#include <fstream>
#include <unistd.h>

namespace sis {

std::string raiz(const std::string& ruta) {
    static const char* r = SDL_getenv("INTERFAZ_RAIZ");
    return r && *r ? std::string(r) + ruta : ruta;
}

static bool leerEntero(const std::string& ruta, int* v) {
    std::ifstream in(ruta);
    return (bool)(in >> *v);
}

static std::atomic<int> batActual{-1}, volActual{-1}, volQuiere{-1};
static std::atomic<bool> batCarga{false}, batPedida{false}, volPedido{false}, hayNovedad{false};
static std::atomic<Apertura> comoVa{AP_NADA};

static int leerBateria(bool* cargando) {
    *cargando = false;
    std::string base = raiz("/sys/class/power_supply");
    DIR* d = opendir(base.c_str());
    if (!d) return -1;
    int nivel = -1;
    while (dirent* e = readdir(d)) {
        if (e->d_name[0] == '.') continue;
        std::string dir = base + "/" + e->d_name;
        std::ifstream tipo(dir + "/type");
        std::string t;
        if (!(tipo >> t) || t != "Battery") continue;
        int cap;
        if (!leerEntero(dir + "/capacity", &cap)) continue;
        nivel = std::clamp(cap, 0, 100);
        std::ifstream est(dir + "/status");
        std::string s;
        if (est >> s) *cargando = s == "Charging" || s == "Full";
        break;
    }
    closedir(d);
    return nivel;
}

void pedirBateria() {
    if (batPedida.exchange(true)) return;
    fondo::pedir(fondo::SISTEMA, "leer la bateria", [] {
        bool carga = false;
        int n = leerBateria(&carga);
        if (batActual.exchange(n) != n) hayNovedad = true;
        if (batCarga.exchange(carga) != carga) hayNovedad = true;
        batPedida = false;
    });
}
int bateria(bool* cargando) { *cargando = batCarga; return batActual; }
bool novedad() { return hayNovedad.exchange(false); }

std::string hora() {
    time_t t = time(nullptr);
    struct tm tmv;
    localtime_r(&t, &tmv);
    if (tmv.tm_year + 1900 < 2024) return "";      // reloj sin poner en hora: mejor no mostrarlo
    char b[8];
    snprintf(b, sizeof b, "%02d:%02d", tmv.tm_hour, tmv.tm_min);
    return b;
}

static std::string dirBrillo() {
    if (const char* e = SDL_getenv("INTERFAZ_BRILLO")) return e;
    std::string base = "/sys/class/backlight";
    std::string hallado;
    if (DIR* d = opendir(base.c_str())) {
        while (dirent* e = readdir(d))
            if (e->d_name[0] != '.') { hallado = base + "/" + e->d_name; break; }
        closedir(d);
    }
    return hallado;
}

bool brillo(int* valor, int* max) {
    std::string d = dirBrillo();
    if (d.empty()) return false;
    return leerEntero(d + "/brightness", valor) && leerEntero(d + "/max_brightness", max) && *max > 0;
}

void ponerBrillo(int valor) {
    std::string d = dirBrillo();
    if (d.empty()) return;
    std::ofstream out(d + "/brightness");
    out << valor << "\n";
}

// Igual que volstep.sh, la orden de las teclas de volumen: control "Headphone" de la tarjeta 0.
static int leerVolumen() {
    FILE* p = popen("amixer -c 0 sget Headphone 2>/dev/null", "r");
    if (!p) return -1;
    char linea[256];
    int v = -1;
    while (fgets(linea, sizeof linea, p)) {
        const char* c = strchr(linea, '[');
        int n;
        if (v < 0 && c && sscanf(c, "[%d%%]", &n) == 1) v = std::clamp(n, 0, 100);
    }
    pclose(p);
    return v;
}

static void escribirVolumen(int v) {
    char orden[128];
    v = std::clamp(v, 0, 100);
    if (v == 0) snprintf(orden, sizeof orden, "amixer -q -c 0 sset Headphone 0%% mute >/dev/null 2>&1");
    else snprintf(orden, sizeof orden, "amixer -q -c 0 sset Headphone %d%% unmute >/dev/null 2>&1", v);
    if (system(orden) != 0) SDL_Log("interfaz: amixer no pudo cambiar el volumen");
}

int volumen() { return volActual; }

void pedirVolumen() {
    fondo::pedir(fondo::SISTEMA, "leer el volumen (amixer)", [] {
        int v = leerVolumen();
        if (volPedido) return;               // mientras tanto se cambio desde el menu: vale lo ultimo elegido
        if (volActual.exchange(v) != v) hayNovedad = true;
    });
}

// Con la cruceta mantenida llegan muchos cambios seguidos: se aplica solo el ultimo.
void ponerVolumen(int v) {
    volActual = volQuiere = std::clamp(v, 0, 100);
    if (volPedido.exchange(true)) return;
    fondo::pedir(fondo::SISTEMA, "cambiar el volumen (amixer)", [] { volPedido = false; escribirVolumen(volQuiere); });
}

bool comoApp() { return SDL_getenv("INTERFAZ_APP") != nullptr; }

static std::string comillas(const std::string& s) {
    std::string out = "'";
    for (char c : s) { if (c == '\'') out += "'\\''"; else out += c; }
    return out + "'";
}

// Pide a appd que abra el juego, exactamente como Puppy. appd mata a continuacion al lanzador
// para dejarle toda la memoria al juego, y lo vuelve a arrancar cuando el juego termina.
static bool pedirApp(const std::string& orden) { return system(orden.c_str()) == 0; }

Apertura apertura() { return comoVa; }

void comprobar(const std::string& ruta) {
    comoVa = ruta.empty() ? AP_EXISTE : AP_ESPERA;
    if (ruta.empty()) return;
    fondo::pedir(fondo::SISTEMA, "comprobar que el juego sigue en la tarjeta", [ruta] {
        comoVa = access(ruta.c_str(), F_OK) != 0 && (errno == ENOENT || errno == ENOTDIR) ? AP_FALTA : AP_EXISTE;
    });
}

void lanzar(const Entrada& e) {
    const char* lanzador = SDL_getenv("INTERFAZ_LANZADOR");
    std::string orden = std::string(lanzador ? lanzador : "doas appctl launch-application") + " " + comillas(cat::ordenDe(e));
    if (e.terminal) orden += " 1";
    comoVa = AP_ESPERA;
    fondo::pedir(fondo::SISTEMA, "pedir a appd que abra el juego", [orden] {
        fondo::esperar(fondo::TARJETA, 4000);      // que recientes.txt llegue a la tarjeta antes de que appd cierre el menu
        sonido::soltar();                          // el juego necesita el dispositivo de sonido libre
        comoVa = pedirApp(orden) ? AP_ABIERTO : AP_FALLO;
    });
}

static void energia(const char* que, const std::string& orden) {
    fondo::pedir(fondo::SISTEMA, que, [=] {
        fondo::esperar(fondo::TARJETA, 5000);
        if (system(orden.c_str()) != 0) SDL_Log("interfaz: no se pudo: %s", que);
    });
}

void apagar() {
    const char* o = SDL_getenv("INTERFAZ_APAGAR");
    energia("apagar", o ? o : "doas /sbin/poweroff");
}

void reiniciar() {
    const char* o = SDL_getenv("INTERFAZ_REINICIAR");
    energia("reiniciar", o ? o : "doas /sbin/reboot");
}

}  // namespace sis
