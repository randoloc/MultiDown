#pragma once

#include <QObject>
#include <QProcess>
#include <QStringList>

class QNetworkAccessManager;

// Motor del descargador, expuesto a QML como "descargador".
//
// No descarga por sí mismo: orquesta yt-dlp + FFmpeg como procesos externos
// (es el motor que soporta YouTube y cientos de sitios; reimplementarlo en
// C++ sería reinventar la rueda y romperse cada mes).
//
// Spotify: no se toca su DRM. Se leen los títulos públicos (canción vía
// oEmbed; playlist/álbum vía la página embed) y se descarga el audio
// equivalente desde YouTube con ytsearch, como hacen las herramientas
// tipo spotDL.
class Descargador : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool ocupado READ ocupado NOTIFY ocupadoCambio)
    Q_PROPERTY(double progreso READ progreso NOTIFY progresoCambio)
    Q_PROPERTY(double progresoTotal READ progresoTotal NOTIFY progresoCambio)
    Q_PROPERTY(bool esLista READ esLista NOTIFY listaCambio)
    Q_PROPERTY(int indiceActual READ indiceActual NOTIFY listaCambio)
    Q_PROPERTY(int totalItems READ totalItems NOTIFY listaCambio)
    Q_PROPERTY(QString tituloActual READ tituloActual NOTIFY tituloCambio)
    Q_PROPERTY(QString estado READ estado NOTIFY estadoCambio)

public:
    explicit Descargador(QObject *padre = nullptr);

    bool ocupado() const { return m_ocupado; }
    double progreso() const { return m_progreso; }
    double progresoTotal() const { return m_progresoTotal; }
    bool esLista() const { return m_esLista; }
    int indiceActual() const { return m_indiceActual; }
    int totalItems() const { return m_totalItems; }
    QString tituloActual() const { return m_tituloActual; }
    QString estado() const { return m_estado; }

    // Reconoce el enlace para que la UI lo muestre antes de descargar.
    // Devuelve texto listo para enseñar; el tipo va en clasificarTipo().
    Q_INVOKABLE QString clasificar(const QString &url) const;
    Q_INVOKABLE QString pegarPortapapeles() const;
    Q_INVOKABLE void abrirCarpeta(const QString &carpeta) const;

    // Permisos de macOS. Ojo: el «Acceso total al disco» NO se puede pedir
    // con un diálogo del sistema ni concedérselo la app a sí misma; Apple
    // obliga a que el usuario lo active en Ajustes. Lo máximo que puede
    // hacer la app es detectar que falta y abrir directamente ese panel.
    Q_INVOKABLE bool accesoTotalDisco() const;
    Q_INVOKABLE void abrirAjustesPermisos() const;

    // formato: "Audio MP3" | "Audio M4A" | "Video MP4"
    // calidad: "320 kbps" | "192 kbps" | "128 kbps" |
    //          "Mejor disponible" | "1080p" | "720p" | "480p" | "360p"
    // navegadorCookies: "Ninguna" | "Safari" | "Chrome" | "Firefox" |
    // "Brave" | "Edge". YouTube a veces exige sesión ("Sign in to confirm
    // you're not a bot"); con las cookies de tu navegador logueado pasa.
    Q_INVOKABLE void descargar(const QString &url, const QString &formato,
                               const QString &calidad, const QString &carpeta,
                               bool incrustarCaratula,
                               const QString &navegadorCookies);
    Q_INVOKABLE void cancelar();

signals:
    void ocupadoCambio();
    void progresoCambio();
    void listaCambio();
    void tituloCambio();
    void estadoCambio();
    void registro(const QString &linea);   // línea para el log de la UI
    void terminado(bool ok, const QString &mensaje);

private:
    enum class Tipo { Vacio, SpotifyCancion, SpotifyLista,
                      YoutubePlaylist, YoutubeVideo, Otro };

    Tipo clasificarTipo(const QString &url) const;
    QString localizarYtDlp() const;
    QStringList argumentosBase(const QString &formato, const QString &calidad,
                               const QString &carpeta, bool esPlaylist,
                               bool incrustarCaratula) const;
    void lanzarYtDlp(const QStringList &argumentos, const QString &descripcion);
    void siguienteDeLaCola();
    void terminar(bool ok, const QString &mensaje);
    void ponerEstado(const QString &texto);
    void ponerProgresoArchivo(double valor);
    void ponerTitulo(const QString &titulo);
    void ponerLista(bool esLista, int indice, int total);
    void ponerOcupado(bool valor);

    void leerCancionSpotify(const QString &url);
    void leerListaSpotify(const QString &url);

    QNetworkAccessManager *m_red = nullptr;
    QProcess *m_proceso = nullptr;

    bool m_ocupado = false;
    bool m_cancelado = false;
    double m_progreso = 0.0;       // archivo actual, 0-100
    double m_progresoTotal = 0.0;  // playlist completa, 0-100
    bool m_esLista = false;
    int m_indiceActual = 1;
    int m_totalItems = 1;
    QString m_tituloActual;
    QString m_estado = QStringLiteral("Listo.");

    // Ajustes de la descarga en curso y cola para playlists de Spotify.
    QString m_formato;
    QString m_calidad;
    QString m_carpeta;
    bool m_caratula = true;
    QString m_cookies;
    bool m_errorBotMostrado = false;
    QStringList m_colaTemas;      // "Artista - Título" pendientes
    int m_totalTemas = 0;
    int m_fallos = 0;
};
