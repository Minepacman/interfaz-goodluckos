// Sonidos del menu. Todos se generan aqui por codigo (tonos cortos con envolvente): no hay ficheros
// de audio. Cada estilo tiene su juego de cuatro: mover, aceptar, volver y abrir.
//
// El dispositivo de sonido no se toca desde el bucle principal. Un hilo lo abre cuando hay algo que
// sonar, lo cierra tras 1,5 s de silencio (asi no queda despierto con la consola en reposo) y lo
// suelta de inmediato antes de abrir un juego. Si no se puede abrir, el menu sigue igual, mudo.
#include "base.h"
#include <condition_variable>
#include <mutex>
#include <thread>

namespace sonido {

constexpr int HZ = 22050;
constexpr Uint32 SILENCIO_MS = 1500, REINTENTO_MS = 30000;

// Una nota: va de f0 a f1 en `ms`, con la onda indicada. Dos notas seguidas hacen un sonido.
struct Nota { float f0, f1; int ms; int onda; float vol; };     // onda: 0 seno, 1 triangulo, 2 seno con armonicos
struct Sonido { Nota a, b; };

static const Sonido kJuegos[N_TEMAS][N_EV] = {
    // mover                                   aceptar                                         volver                                        abrir
    /* ps    */ {{{880, 880, 28, 0, .55f}, {}}, {{660, 660, 45, 0, .6f}, {990, 990, 80, 0, .6f}}, {{520, 390, 70, 0, .55f}, {}}, {{440, 660, 90, 0, .6f}, {880, 880, 150, 0, .5f}}},
    /* sw    */ {{{1320, 1320, 18, 1, .5f}, {}}, {{1050, 1050, 30, 1, .55f}, {1570, 1570, 60, 1, .55f}}, {{780, 620, 50, 1, .5f}, {}}, {{780, 780, 40, 1, .5f}, {1180, 1570, 120, 1, .55f}}},
    /* x360  */ {{{520, 600, 34, 0, .55f}, {}}, {{420, 620, 70, 0, .6f}, {840, 840, 70, 0, .45f}}, {{600, 380, 80, 0, .55f}, {}}, {{300, 900, 160, 0, .55f}, {900, 900, 90, 0, .4f}}},
    /* xbox  */ {{{180, 150, 40, 2, .6f}, {}}, {{140, 260, 90, 2, .6f}, {390, 390, 70, 2, .45f}}, {{260, 120, 100, 2, .55f}, {}}, {{110, 330, 200, 2, .6f}, {}}},
    /* series*/ {{{740, 700, 22, 0, .5f}, {}}, {{587, 587, 45, 0, .55f}, {880, 880, 75, 0, .5f}}, {{587, 440, 65, 0, .5f}, {}}, {{392, 587, 90, 0, .55f}, {784, 1175, 140, 0, .45f}}},
    /* ds    */ {{{1568, 1568, 16, 1, .5f}, {}}, {{1319, 1319, 40, 1, .55f}, {1760, 1760, 70, 1, .55f}}, {{1175, 880, 60, 1, .5f}, {}}, {{1047, 1047, 50, 1, .5f}, {1568, 2093, 110, 1, .55f}}},
    /* wii   */ {{{1047, 1100, 30, 0, .5f}, {}}, {{784, 784, 60, 0, .55f}, {1175, 1175, 110, 0, .55f}}, {{880, 660, 90, 0, .5f}, {}}, {{659, 659, 70, 0, .5f}, {988, 1319, 170, 0, .55f}}},
    /* steam */ {{{300, 280, 26, 2, .45f}, {}}, {{360, 360, 40, 2, .5f}, {540, 540, 60, 2, .45f}}, {{320, 220, 60, 2, .45f}, {}}, {{220, 440, 140, 2, .5f}, {}}},
};

static void sintetiza(const Nota& n, float ganancia, std::vector<Sint16>& out) {
    if (n.ms <= 0) return;
    int total = HZ * n.ms / 1000, ataque = HZ * 4 / 1000, cola = HZ * 14 / 1000;
    double fase = 0;
    for (int i = 0; i < total + cola; ++i) {
        float t = std::min(1.f, i / (float)total);
        float f = n.f0 * std::pow(n.f1 / n.f0, t);
        fase += f / HZ;
        float x = (float)(fase - std::floor(fase)), v;
        if (n.onda == 1) v = 4 * std::fabs(x - .5f) - 1;
        else {
            v = std::sin(6.2831853f * x);
            if (n.onda == 2) v = .7f * v + .2f * std::sin(12.566371f * x) + .1f * std::sin(18.849556f * x);
        }
        float env = i < ataque ? i / (float)ataque : i < total ? 1 - .55f * t : .45f * (1 - (i - total) / (float)cola);
        out.push_back((Sint16)std::lround(32767 * std::clamp(v * env * n.vol * ganancia, -1.f, 1.f)));
    }
}

static std::mutex m;
static std::condition_variable cv, cvHecho;
static std::thread hilo;
static bool arrancado = false, salir = false, pideSoltar = false, abierto = false;
static int pendTema = -1, pendEv = -1, pendNivel = 0;
static const bool verboso = SDL_getenv("INTERFAZ_SONIDO_LOG") != nullptr;

static void trabajar() {
    SDL_AudioDeviceID dev = 0;
    Uint32 ultimo = 0, fallo = 0;
    bool subsistema = false;
    std::unique_lock<std::mutex> l(m);
    for (;;) {
        cv.wait_for(l, std::chrono::milliseconds(dev ? 300 : 60000), [] { return salir || pideSoltar || pendEv >= 0; });
        if (salir || pideSoltar || (dev && (Sint32)(SDL_GetTicks() - ultimo) > (Sint32)SILENCIO_MS && SDL_GetQueuedAudioSize(dev) == 0)) {
            if (dev) {
                l.unlock();
                // Antes de abrir un juego se deja acabar el sonido en curso (son decimas de segundo).
                Uint32 tope = SDL_GetTicks() + 450;
                while (!salir && (Sint32)(SDL_GetTicks() - ultimo) < 40 && (Sint32)(SDL_GetTicks() - tope) < 0) SDL_Delay(10);
                SDL_CloseAudioDevice(dev);
                l.lock();
                dev = 0;
                if (verboso) fprintf(stderr, "SONIDO dispositivo cerrado (%s)\n", salir ? "salida" : pideSoltar ? "se abre un juego" : "silencio");
            }
            abierto = false;
            if (pideSoltar) { pideSoltar = false; pendEv = -1; cvHecho.notify_all(); }
            if (salir) break;
            continue;
        }
        if (pendEv < 0) continue;
        int tema = pendTema, ev = pendEv, nivel = pendNivel;
        pendEv = -1;
        if (!dev) {
            if (fallo && SDL_GetTicks() - fallo < REINTENTO_MS) continue;       // no insistir si no hay sonido
            l.unlock();
            if (!subsistema) subsistema = SDL_InitSubSystem(SDL_INIT_AUDIO) == 0;
            SDL_AudioSpec quiero{}, tengo{};
            quiero.freq = HZ; quiero.format = AUDIO_S16SYS; quiero.channels = 1; quiero.samples = 512;
            SDL_AudioDeviceID d = subsistema ? SDL_OpenAudioDevice(nullptr, 0, &quiero, &tengo, 0) : 0;
            l.lock();
            if (!d) {
                fallo = SDL_GetTicks() | 1;
                if (verboso) fprintf(stderr, "SONIDO no se pudo abrir: %s\n", SDL_GetError());
                continue;
            }
            dev = d; fallo = 0; abierto = true;
            SDL_PauseAudioDevice(dev, 0);
            if (verboso) fprintf(stderr, "SONIDO dispositivo abierto\n");
        }
        std::vector<Sint16> pcm;
        const Sonido& s = kJuegos[std::clamp(tema, 0, N_TEMAS - 1)][ev];
        float g = nivel >= 2 ? .30f : .14f;
        sintetiza(s.a, g, pcm);
        sintetiza(s.b, g, pcm);
        SDL_ClearQueuedAudio(dev);          // un sonido nuevo corta al anterior: nunca se acumulan
        SDL_QueueAudio(dev, pcm.data(), (Uint32)(pcm.size() * sizeof(Sint16)));
        ultimo = SDL_GetTicks() + (Uint32)(pcm.size() * 1000 / HZ);
        if (verboso) fprintf(stderr, "SONIDO tema=%d ev=%d muestras=%d\n", tema, ev, (int)pcm.size());
    }
}

int nivel(int tema) {
    int n = estado::aj.sonido;
    if (n < 0) return tema == T_PS || tema == T_SW ? 0 : 1;      // los dos estilos de siempre nacen callados
    return std::clamp(n, 0, 2);
}

void tocar(int tema, Ev e) {
    int n = nivel(tema);
    if (n == 0) return;
    std::lock_guard<std::mutex> l(m);
    if (salir) return;
    if (!arrancado) { arrancado = true; hilo = std::thread(trabajar); }
    pendTema = tema; pendEv = (int)e; pendNivel = n;
    cv.notify_all();
}

void soltar() {
    std::unique_lock<std::mutex> l(m);
    if (!arrancado) return;
    pideSoltar = true;
    cv.notify_all();
    cvHecho.wait_for(l, std::chrono::milliseconds(1500), [] { return !pideSoltar; });
}

void terminar() {
    {
        std::lock_guard<std::mutex> l(m);
        if (!arrancado) return;
        salir = true;
        cv.notify_all();
    }
    hilo.join();
}

}  // namespace sonido
