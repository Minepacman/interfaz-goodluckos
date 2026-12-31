// Vigilante: si el bucle principal deja de dar senales, anota donde se quedo y cierra la interfaz,
// para que appd la vuelva a abrir. Cuenta sus propias vueltas y no el reloj: el boton de encendido
// pausa todo el grupo de procesos, y esa pausa no es un congelamiento.
#include "base.h"
#include <atomic>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <fstream>
#include <sstream>
#include <sys/klog.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>

namespace vigia {

static std::atomic<const char*> punto{"arranque"};
static std::atomic<unsigned> latidos{0}, pulsos{0};
constexpr Uint32 TIRON_MS = 400;               // una vuelta del bucle mas larga que esto se nota y queda anotada
static std::atomic<bool> fin{false};
static std::atomic<int> estilo{-1};
static std::thread hilo;

static std::string leer(const std::string& ruta) {
    std::ifstream in(ruta);
    std::stringstream ss;
    ss << in.rdbuf();
    std::string s = ss.str();
    while (!s.empty() && (s.back() == '\n' || s.back() == '\0')) s.pop_back();
    return s;
}

static std::string informe(int seg) {
    std::string t = "=== v" INTERFAZ_VERSION " congelado " + std::to_string(seg) + " s en: " + punto.load() + "\n";
    t += "encendida hace " + leer("/proc/uptime") + " | estilo " + std::to_string(estilo.load()) + "\n";
    if (DIR* d = opendir("/proc/self/task")) {
        while (dirent* e = readdir(d)) {
            if (e->d_name[0] == '.') continue;
            std::string b = std::string("/proc/self/task/") + e->d_name + "/", st = leer(b + "stat");
            size_t p = st.rfind(')');
            t += std::string("hilo ") + e->d_name + " " + leer(b + "comm") + " estado " + (p != std::string::npos && p + 2 < st.size() ? st.substr(p + 2, 1) : "?") +
                 " espera " + leer(b + "wchan") + " llamada " + leer(b + "syscall") + "\n";
        }
        closedir(d);
    }
    std::istringstream mem(leer("/proc/meminfo"));
    for (std::string l; std::getline(mem, l);)
        if (l.compare(0, 12, "MemAvailable") == 0 || l.compare(0, 8, "SwapFree") == 0) t += l + "\n";
    std::vector<char> k(16384);
    int n = klogctl(3, k.data(), (int)k.size());      // lo ultimo que dijo el nucleo
    if (n > 0) { int desde = std::max(0, n - 3000); t += "--- nucleo\n" + std::string(k.data() + desde, (size_t)(n - desde)) + "\n"; }
    return t;
}

static void anotar(const std::string& ruta, const std::string& t, bool sincroniza) {
    struct stat st;
    if (stat(ruta.c_str(), &st) == 0 && st.st_size > 65536) rename(ruta.c_str(), (ruta + ".anterior").c_str());
    int fd = open(ruta.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0) return;
    if (write(fd, t.data(), t.size()) < 0) {}
    if (sincroniza) fsync(fd);
    close(fd);
}

static std::string rutaRegistro() { return sis::raiz("/home/player/.config/interfaz/congelado.log"); }

// toggle-screen.sh retiene el mando con evsieve mientras la pantalla esta apagada. Con la interfaz en marcha
// no deberia haber ninguno: si queda uno suelto, los botones no llegan a nadie.
static bool mandoRetenido() {
    DIR* d = opendir("/proc");
    if (!d) return false;
    bool hay = false;
    while (dirent* e = readdir(d))
        if (e->d_name[0] >= '1' && e->d_name[0] <= '9' && leer(std::string("/proc/") + e->d_name + "/comm") == "evsieve") { hay = true; break; }
    closedir(d);
    return hay;
}

// Las paradas cortas no cierran nada, pero quedan en .config/interfaz/tirones.log: que se hacia y cuanto duro.
// Apuntarlo en una tarjeta atascada tambien tarda: eso no se apunta, o cada linea traeria otra.
static const char ANOTANDO[] = "anotar un tiron";
void anotarTiron(const char* donde, const char* que, int ms) {
    if (que == ANOTANDO) return;
    static std::atomic<int> cuantos{0};
    if (++cuantos > 40) return;                // por sesion
    std::string t = "v" INTERFAZ_VERSION " encendida hace " + leer("/proc/uptime") + " | estilo " + std::to_string(estilo.load()) + " | " + donde + ": " + que + ", " + std::to_string(ms) + " ms\n";
    fprintf(stderr, "TIRON %s", t.c_str());
    fondo::pedir(fondo::TARJETA, ANOTANDO, [t] { anotar(sis::raiz("/home/player/.config/interfaz/tirones.log"), t, false); });
}

// Reparto del tiempo de cada vuelta. Solo lo toca el hilo principal.
static Uint32 enDesde = 0, vueltaDesde = 0, peorMs = 0;
static unsigned pulsosAntes = 0;
static const char* peorPunto = "";

void en(const char* que) {
    Uint32 t = SDL_GetTicks();
    if (t - enDesde > peorMs) { peorMs = t - enDesde; peorPunto = punto.load(); }
    enDesde = t;
    punto = que;
}

void latir(int tema) {
    en("entrada");
    Uint32 t = enDesde;
    unsigned p = pulsos.load();
    // Si el vigilante tampoco avanzo, no fue un tiron: el boton de encendido tenia parado todo el programa.
    if (vueltaDesde && t - vueltaDesde > TIRON_MS && (p - pulsosAntes) * 100 + 200 >= (t - vueltaDesde) / 2) anotarTiron("al dibujar", peorPunto, (int)(t - vueltaDesde));
    vueltaDesde = t; pulsosAntes = p; peorMs = 0;
    ++latidos;
    estilo = tema;
}

static void vigilar(int limite) {
    unsigned visto = latidos.load();
    int quieto = 0, vueltas = 0, retenido = 0;
    bool avisada = false;
    while (!fin) {
        for (int i = 0; i < 10 && !fin; ++i) { usleep(100000); ++pulsos; }
        if (fin) return;
        if (const char* q = avisada ? nullptr : fondo::atascada(30)) {      // la tarjeta no contesta: a la memoria, que ella no puede
            avisada = true;
            const char* tmp = SDL_getenv("INTERFAZ_TMP");
            anotar(std::string(tmp ? tmp : "/dev/shm") + "/interfaz_atascada", std::string("tarea atascada: ") + q + "\n" + informe(0), false);
        }
        if (++vueltas % 5 == 0) {
            if (!mandoRetenido()) retenido = 0;
            else if (++retenido == 2) anotar(rutaRegistro(), "=== v" INTERFAZ_VERSION " botones bloqueados: quedo un evsieve suelto con la pantalla encendida (boton de encendido). encendida hace " + leer("/proc/uptime") + "\n", true);
        }
        unsigned ahora = latidos.load();
        if (ahora != visto) { visto = ahora; quieto = 0; continue; }
        if (++quieto < limite) continue;
        std::string t = informe(quieto);
        const char* tmp = SDL_getenv("INTERFAZ_TMP");
        anotar(std::string(tmp ? tmp : "/dev/shm") + "/interfaz_congelada", t, false);
        // Si lo atascado es la tarjeta, escribir en ella tambien se atascaria: en otro hilo y con tiempo limite.
        static std::atomic<bool> hecho{false};
        std::thread([t] { anotar(rutaRegistro(), t, true); hecho = true; }).detach();
        for (int i = 0; i < 30 && !hecho; ++i) usleep(100000);
        kill(getpid(), SIGKILL);
        return;
    }
}

void iniciar() {
    int limite = 12;
    if (const char* v = SDL_getenv("INTERFAZ_VIGIA")) limite = atoi(v);
    if (limite > 0) hilo = std::thread(vigilar, limite);
}
void terminar() { fin = true; if (hilo.joinable()) hilo.join(); }

}  // namespace vigia
