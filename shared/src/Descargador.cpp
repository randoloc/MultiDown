#include "Descargador.h"

#include <QClipboard>
#include <QCoreApplication>
#include <functional>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>
#include <QUrlQuery>
#include <QVersionNumber>
#include <algorithm>

namespace {
// Rutas donde suele vivir yt-dlp en un Mac: Homebrew Intel, Homebrew ARM,
// pip --user y el PATH normal. La app lanzada desde Finder no hereda el
// PATH de la terminal, por eso se busca a mano.
QStringList rutasHerramienta(const QString &nombre)
{
    const QString juntoAlEjecutable =
        QCoreApplication::applicationDirPath() + QStringLiteral("/tools/")
        + nombre;
    const QString enMacBundle =
        QCoreApplication::applicationDirPath()
        + QStringLiteral("/../Resources/tools/") + nombre;
    return {juntoAlEjecutable, enMacBundle};
}

const QStringList kRutasYtDlp = {
    QStringLiteral("/usr/local/bin/yt-dlp"),
    QStringLiteral("/opt/homebrew/bin/yt-dlp"),
    QDir::homePath() + QStringLiteral("/Library/Python/3.12/bin/yt-dlp"),
    QDir::homePath() + QStringLiteral("/Library/Python/3.11/bin/yt-dlp"),
    QDir::homePath() + QStringLiteral("/Library/Python/3.10/bin/yt-dlp"),
    QDir::homePath() + QStringLiteral("/.local/bin/yt-dlp"),
};

const QRegularExpression kPatronSpotify(
    QStringLiteral(R"(open\.spotify\.com/(?:intl-[a-z]{2}/)?(track|playlist|album)/([A-Za-z0-9]+))"));

QString nombreSeguro(QString texto)
{
    texto.replace(QRegularExpression(QStringLiteral(R"([\\/:*?"<>|])")),
                  QStringLiteral("-"));
    return texto.trimmed().left(80);
}
} // namespace

Descargador::Descargador(QObject *padre)
    : QObject(padre)
    , m_red(new QNetworkAccessManager(this))
{
}

// ------------------------------------------------------------- clasificación
Descargador::Tipo Descargador::clasificarTipo(const QString &url) const
{
    const QString u = url.trimmed();
    if (u.isEmpty())
        return Tipo::Vacio;
    const auto m = kPatronSpotify.match(u);
    if (m.hasMatch())
        return m.captured(1) == QLatin1String("track") ? Tipo::SpotifyCancion
                                                       : Tipo::SpotifyLista;
    if (u.contains(QLatin1String("youtube.com"), Qt::CaseInsensitive)
        || u.contains(QLatin1String("youtu.be"), Qt::CaseInsensitive)) {
        // Llaves a propósito: con paréntesis, MSVC y Clang lo leen como
        // declaración de función (most vexing parse) y no compila.
        const QUrlQuery consulta{QUrl(u)};
        return consulta.hasQueryItem(QStringLiteral("list"))
            ? Tipo::YoutubePlaylist : Tipo::YoutubeVideo;
    }
    return Tipo::Otro;
}

QString Descargador::clasificar(const QString &url) const
{
    switch (clasificarTipo(url)) {
    case Tipo::Vacio:
        return QStringLiteral("Pega un enlace para empezar.");
    case Tipo::SpotifyCancion:
        return QStringLiteral("🎵 Spotify · canción suelta → se descargará en audio.");
    case Tipo::SpotifyLista:
        return QStringLiteral("🎧 Spotify · playlist/álbum completo → todas las canciones.");
    case Tipo::YoutubePlaylist:
        return QStringLiteral("▶️ YouTube · playlist completa → todos los temas.");
    case Tipo::YoutubeVideo:
        return QStringLiteral("▶️ YouTube · video/canción suelta.");
    case Tipo::Otro:
        return url.trimmed().startsWith(QLatin1String("http"))
            ? QStringLiteral("🌐 Enlace de otro sitio compatible (Vimeo, SoundCloud, etc.).")
            : QStringLiteral("Eso no parece un enlace. Pega una URL completa.");
    }
    return {};
}

QString Descargador::pegarPortapapeles() const
{
    return QGuiApplication::clipboard()->text().trimmed();
}

void Descargador::abrirCarpeta(const QString &carpeta) const
{
    QDir().mkpath(carpeta);
    QDesktopServices::openUrl(QUrl::fromLocalFile(carpeta));
}

bool Descargador::accesoTotalDisco() const
{
#ifndef Q_OS_MACOS
    return true;  // el Acceso total al disco es un permiso de macOS
#endif
    // La prueba real: ¿puede este proceso leer las cookies de Safari?
    // Si macOS lo bloquea, falta el Acceso total al disco para la app que
    // lanzó el proceso (Qt Creator si ejecutas desde ahí, o la propia .app).
    QFile cookiesSafari(QDir::homePath()
        + QStringLiteral("/Library/Containers/com.apple.Safari/Data/"
                         "Library/Cookies/Cookies.binarycookies"));
    return cookiesSafari.open(QIODevice::ReadOnly);
}

void Descargador::abrirAjustesPermisos() const
{
    // Abre directamente el panel «Acceso total al disco» de macOS.
    QDesktopServices::openUrl(QUrl(QStringLiteral(
        "x-apple.systempreferences:com.apple.preference.security"
        "?Privacy_AllFiles")));
}

// ------------------------------------------------------------------- estado
void Descargador::ponerOcupado(bool valor)
{
    if (m_ocupado != valor) { m_ocupado = valor; emit ocupadoCambio(); }
}
void Descargador::ponerProgresoArchivo(double valor)
{
    m_progreso = qBound(0.0, valor, 100.0);
    // Total de la playlist: temas completos + fracción del actual.
    // En descarga suelta, total y archivo coinciden.
    if (m_esLista && m_totalItems > 0)
        m_progresoTotal = qBound(0.0,
            ((m_indiceActual - 1) + m_progreso / 100.0) * 100.0 / m_totalItems,
            100.0);
    else
        m_progresoTotal = m_progreso;
    emit progresoCambio();
}

void Descargador::ponerTitulo(const QString &titulo)
{
    if (m_tituloActual != titulo) {
        m_tituloActual = titulo;
        emit tituloCambio();
    }
}

void Descargador::ponerLista(bool esLista, int indice, int total)
{
    m_esLista = esLista;
    m_indiceActual = qMax(1, indice);
    m_totalItems = qMax(0, total);
    emit listaCambio();
    ponerProgresoArchivo(m_progreso);
}
void Descargador::ponerEstado(const QString &texto)
{
    if (m_estado != texto) { m_estado = texto; emit estadoCambio(); }
}

void Descargador::terminar(bool ok, const QString &mensaje)
{
    ponerOcupado(false);
    if (ok)
        m_progresoTotal = 100.0;
        ponerProgresoArchivo(100.0);
        m_progresoTotal = 100.0;
        emit progresoCambio();
    ponerEstado(mensaje);
    emit registro((ok ? QStringLiteral("✔ ") : QStringLiteral("✘ ")) + mensaje);
    emit terminado(ok, mensaje);
}

// -------------------------------------------------------------------- motor
namespace {
QString localizarNode()
{
#ifdef Q_OS_WIN
    QStringList candidatas = rutasHerramienta(QStringLiteral("node.exe"));
#else
    QStringList candidatas = rutasHerramienta(QStringLiteral("node"));
#endif
    candidatas += {
        QStringLiteral("/usr/local/bin/node"),
        QStringLiteral("/opt/homebrew/bin/node"),
        QDir::homePath() + QStringLiteral("/.volta/bin/node"),
        QDir::homePath() + QStringLiteral("/.local/bin/node"),
    };
    // nvm guarda cada versión en su carpeta: ~/.nvm/versions/node/vXX/bin
    const QDir nvm(QDir::homePath()
                   + QStringLiteral("/.nvm/versions/node"));
    QStringList versiones =
        nvm.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    // La más nueva primero: yt-dlp exige Node >= 22 y descarta el 20 como
    // si no existiera; coger la primera alfabética era coger la vieja.
    std::sort(versiones.begin(), versiones.end(),
              [](const QString &a, const QString &b) {
                  return QVersionNumber::fromString(a.mid(1))
                       > QVersionNumber::fromString(b.mid(1));
              });
    QStringList deNvm;
    for (const QString &version : versiones)
        deNvm << nvm.filePath(version + QStringLiteral("/bin/node"));
    candidatas = deNvm + candidatas;
    for (const QString &ruta : candidatas) {
        if (QFileInfo(ruta).isExecutable())
            return ruta;
    }
    return QStandardPaths::findExecutable(QStringLiteral("node"));
}
} // namespace

namespace {
QString localizarFfmpeg()
{
#ifdef Q_OS_WIN
    QStringList candidatas = rutasHerramienta(QStringLiteral("ffmpeg.exe"));
#else
    QStringList candidatas = rutasHerramienta(QStringLiteral("ffmpeg"));
#endif
    candidatas += {
        QStringLiteral("/usr/local/bin/ffmpeg"),
        QStringLiteral("/opt/homebrew/bin/ffmpeg"),
        QDir::homePath() + QStringLiteral("/.local/bin/ffmpeg"),
    };
    for (const QString &ruta : candidatas) {
        if (QFileInfo(ruta).isExecutable())
            return ruta;
    }
    return QStandardPaths::findExecutable(QStringLiteral("ffmpeg"));
}
} // namespace

QString Descargador::localizarYtDlp() const
{
#ifdef Q_OS_WIN
    const QStringList empaquetadas = rutasHerramienta(
        QStringLiteral("yt-dlp.exe"));
#else
    const QStringList empaquetadas = rutasHerramienta(
        QStringLiteral("yt-dlp"));
#endif
    for (const QString &ruta : empaquetadas + kRutasYtDlp) {
        if (QFileInfo(ruta).isExecutable())
            return ruta;
    }
#ifdef Q_OS_WIN
    return QStandardPaths::findExecutable(QStringLiteral("yt-dlp.exe"));
#else
    return QStandardPaths::findExecutable(QStringLiteral("yt-dlp"));
#endif
}

QStringList Descargador::argumentosBase(const QString &formato,
                                        const QString &calidad,
                                        const QString &carpeta,
                                        bool esPlaylist,
                                        bool incrustarCaratula) const
{
    const QString plantilla = esPlaylist
        ? QStringLiteral("%(playlist_title)s/%(playlist_index)02d - %(title).160s.%(ext)s")
        : QStringLiteral("%(title).180s [%(id)s].%(ext)s");

    QStringList args = {
        QStringLiteral("--newline"),
        QStringLiteral("--progress"),
        QStringLiteral("-o"), QDir(carpeta).filePath(plantilla),
        QStringLiteral("--download-archive"),
        QDir(carpeta).filePath(QStringLiteral(".descargados.txt")),
        QStringLiteral("--add-metadata"),
        // Sin esto, una conexión lenta deja yt-dlp esperando en silencio.
        QStringLiteral("--socket-timeout"), QStringLiteral("30"),
        QStringLiteral("--retries"), QStringLiteral("3"),
        QStringLiteral("--extractor-retries"), QStringLiteral("2"),
        // YouTube estrangula las descargas largas de una pieza; pedirlas
        // en trozos de 1 MiB es el remedio clásico de yt-dlp.
        QStringLiteral("--http-chunk-size"), QStringLiteral("1M"),
        QStringLiteral("--concurrent-fragments"), QStringLiteral("4"),
        QStringLiteral("--remote-components"), QStringLiteral("ejs:github"),
    };
    const QString node = localizarNode();
    if (!node.isEmpty())
        args << QStringLiteral("--js-runtimes")
             << QStringLiteral("node:") + node;
    const QString ffmpeg = localizarFfmpeg();
    if (!ffmpeg.isEmpty())
        args << QStringLiteral("--ffmpeg-location")
             << QFileInfo(ffmpeg).absolutePath();
    if (incrustarCaratula)
        args << QStringLiteral("--embed-thumbnail");
    if (m_cookies.startsWith(QLatin1String("file:"))) {
        // Cookies exportadas a un fichero cookies.txt (formato Netscape):
        // la vía que no depende de permisos de macOS ni del navegador.
        args << QStringLiteral("--cookies") << m_cookies.mid(5);
    } else if (!m_cookies.isEmpty() && m_cookies != QLatin1String("Ninguna")) {
        args << QStringLiteral("--cookies-from-browser")
             << m_cookies.toLower();
    }
    if (esPlaylist)
        args << QStringLiteral("--ignore-errors");
    else
        args << QStringLiteral("--no-playlist");

    if (formato == QLatin1String("Video MP4")) {
        QString selector;
        if (calidad == QLatin1String("Mejor disponible")) {
            selector = QStringLiteral("bv*[ext=mp4]+ba[ext=m4a]/b[ext=mp4]/bv*+ba/b");
        } else {
            const QString alto = QString(calidad).remove(QLatin1Char('p'));
            selector = QStringLiteral("bv*[ext=mp4][height<=%1]+ba[ext=m4a]/"
                                      "b[ext=mp4][height<=%1]/bv*[height<=%1]+ba/b")
                           .arg(alto);
        }
        args << QStringLiteral("-f") << selector
             << QStringLiteral("--merge-output-format") << QStringLiteral("mp4");
    } else {
        const QString codec = formato == QLatin1String("Audio M4A")
            ? QStringLiteral("m4a") : QStringLiteral("mp3");
        const QString kbps = calidad.split(QLatin1Char(' ')).first();
        // Audio https directo (m4a) antes que DASH fragmentado: menos
        // conexiones, menos sitios donde quedarse colgado.
        args << QStringLiteral("-f")
             << QStringLiteral("ba[ext=m4a][protocol=https]/"
                               "ba[protocol=https]/ba/b")
             << QStringLiteral("-x")
             << QStringLiteral("--audio-format") << codec
             << QStringLiteral("--audio-quality") << kbps + QStringLiteral("K");
    }
    return args;
}

void Descargador::descargar(const QString &url, const QString &formato,
                            const QString &calidad, const QString &carpeta,
                            bool incrustarCaratula,
                            const QString &navegadorCookies)
{
    if (m_ocupado)
        return;
    const Tipo tipo = clasificarTipo(url);
    if (tipo == Tipo::Vacio) {
        terminar(false, QStringLiteral("Pega primero un enlace."));
        return;
    }
    if (localizarYtDlp().isEmpty()) {
        terminar(false, QStringLiteral(
            "No encuentro yt-dlp. Instálalo con:  brew install yt-dlp ffmpeg"
            "  (o ejecuta instalar-dependencias.command del proyecto)."));
        return;
    }

    m_cancelado = false;
    m_formato = formato;
    m_calidad = calidad;
    m_carpeta = carpeta;
    m_caratula = incrustarCaratula;
    m_cookies = navegadorCookies;
    m_errorBotMostrado = false;
    if (m_cookies == QLatin1String("Safari")) {
        // Safari guarda las cookies tras el permiso «Acceso total al disco».
        // Si no se pueden leer, mejor descargar sin cookies (a veces YouTube
        // deja) que fallar de entrada con «Operation not permitted».
        QFile cookiesSafari(QDir::homePath()
            + QStringLiteral("/Library/Containers/com.apple.Safari/Data/"
                             "Library/Cookies/Cookies.binarycookies"));
        if (!cookiesSafari.open(QIODevice::ReadOnly)) {
            m_cookies = QStringLiteral("Ninguna");
            emit registro(QStringLiteral(
                "⚠ Sin acceso a las cookies de Safari: se intentará sin "
                "ellas. Revisa el aviso de permisos o elige otro navegador."));
        }
    }
    m_colaTemas.clear();
    m_totalTemas = 0;
    m_fallos = 0;
    QDir().mkpath(carpeta);
    ponerOcupado(true);
    ponerTitulo(QString());
    ponerLista(tipo == Tipo::YoutubePlaylist || tipo == Tipo::SpotifyLista,
               1, (tipo == Tipo::YoutubePlaylist
                   || tipo == Tipo::SpotifyLista) ? 0 : 1);
    ponerProgresoArchivo(0.0);
    m_progresoTotal = 0.0;
    emit progresoCambio();
    ponerEstado(tipo == Tipo::YoutubePlaylist
                    || tipo == Tipo::SpotifyLista
                    ? QStringLiteral("Leyendo la playlist…")
                    : QStringLiteral("Preparando…"));

    switch (tipo) {
    case Tipo::SpotifyCancion:
        leerCancionSpotify(url.trimmed());
        break;
    case Tipo::SpotifyLista:
        leerListaSpotify(url.trimmed());
        break;
    default: {
        const bool esPlaylist = tipo == Tipo::YoutubePlaylist;
        QStringList args = argumentosBase(formato, calidad, carpeta,
                                          esPlaylist, incrustarCaratula);
        if (url.contains(QLatin1String("list=RD"))) {
            // Mix/radio de YouTube: se genera sin fin. Tope de 50 temas.
            args << QStringLiteral("--playlist-end") << QStringLiteral("50");
            emit registro(QStringLiteral(
                "Mix de YouTube: se descargarán los primeros 50 temas."));
        }
        args << url.trimmed();
        lanzarYtDlp(args, QString());
        break;
    }
    }
}

void Descargador::cancelar()
{
    m_cancelado = true;
    m_colaTemas.clear();
    if (m_proceso && m_proceso->state() != QProcess::NotRunning)
        m_proceso->kill();
    ponerEstado(QStringLiteral("Cancelando…"));
}

void Descargador::lanzarYtDlp(const QStringList &argumentos,
                              const QString &descripcion)
{
    if (!descripcion.isEmpty())
        ponerEstado(descripcion);
    m_proceso = new QProcess(this);
    // PATH ampliado para que yt-dlp encuentre ffmpeg aunque la app se
    // lance desde Finder (que no hereda el PATH de la terminal).
    QProcessEnvironment entorno = QProcessEnvironment::systemEnvironment();
    entorno.insert(QStringLiteral("PATH"),
                   QStringLiteral("/usr/local/bin:/opt/homebrew/bin:")
                       + entorno.value(QStringLiteral("PATH")));
    m_proceso->setProcessEnvironment(entorno);
    m_proceso->setProcessChannelMode(QProcess::MergedChannels);

    connect(m_proceso, &QProcess::readyReadStandardOutput, this, [this] {
        // Registro limpio para el usuario: solo temas, avance y errores
        // explicados. Nada de líneas internas de yt-dlp.
        static const QRegularExpression patronProgreso(
            QStringLiteral(R"(^\[download\]\s+([0-9]+(?:\.[0-9]+)?)%.*?(?:at\s+(\S+))?(?:\s+ETA\s+(\S+))?)"));
        static const QRegularExpression patronItem(
            QStringLiteral(R"(Downloading item (\d+) of (\d+))"));
        while (m_proceso->canReadLine()) {
            const QString linea =
                QString::fromUtf8(m_proceso->readLine()).trimmed();
            const auto progreso = patronProgreso.match(linea);
            const auto item = patronItem.match(linea);
            if (item.hasMatch() && m_esLista) {
                // Playlist de YouTube: índice y total para la barra global.
                // (yt-dlp también dice "item 1 of 1" en descargas sueltas;
                // esas no deben activar la barra de playlist.)
                ponerLista(true, item.captured(1).toInt(),
                           item.captured(2).toInt());
                ponerProgresoArchivo(0.0);
                ponerEstado(QStringLiteral("Tema %1 de %2")
                                .arg(m_indiceActual).arg(m_totalItems));
            } else if (progreso.hasMatch()) {
                const double pct = progreso.captured(1).toDouble();
                ponerProgresoArchivo(pct);
                QStringList partes;
                if (m_esLista && m_totalItems > 0)
                    partes << QStringLiteral("Tema %1 de %2")
                                  .arg(m_indiceActual).arg(m_totalItems);
                partes << QStringLiteral("%1%").arg(int(pct));
                if (!progreso.captured(2).isEmpty())
                    partes << progreso.captured(2);
                if (!progreso.captured(3).isEmpty())
                    partes << QStringLiteral("ETA ") + progreso.captured(3);
                ponerEstado(partes.join(QStringLiteral(" · ")));
            } else if (linea.startsWith(
                           QLatin1String("[download] Destination: "))) {
                QString nombre = QFileInfo(linea.mid(24).trimmed())
                                     .completeBaseName();
                nombre.remove(QRegularExpression(
                    QStringLiteral(R"(\s*\[[A-Za-z0-9_-]{6,}\]$)")));
                nombre.remove(QRegularExpression(
                    QStringLiteral(R"(^\d{1,3}\s*-\s*)")));
                ponerTitulo(nombre);
                emit registro(QStringLiteral("↓ ") + nombre);
            } else if (linea.contains(
                           QLatin1String("has already been downloaded"))) {
                emit registro(QStringLiteral(
                    "• Ya estaba descargado, se omite."));
                ponerProgresoArchivo(100.0);
            } else if (linea.startsWith(QLatin1String("[ExtractAudio]"))
                       || linea.startsWith(QLatin1String("[Merger]"))
                       || linea.startsWith(QLatin1String("[VideoConvertor]"))) {
                ponerEstado(QStringLiteral("Convirtiendo…"));
            } else if (linea.startsWith(QLatin1String("ERROR"))) {
                if (m_errorBotMostrado)
                    continue;
                m_errorBotMostrado = true;
                if (linea.contains(QLatin1String("Cookies.binarycookies"))
                    || linea.contains(QLatin1String("Operation not permitted")))
                    emit registro(QStringLiteral(
                        "⚠ macOS bloqueó las cookies de Safari. Concede "
                        "«Acceso total al disco» a la app que lanza MultiDown "
                        "o elige otro navegador."));
                else if (linea.contains(QLatin1String("not a bot"))
                         || linea.contains(QLatin1String("429")))
                    emit registro(QStringLiteral(
                        "⚠ YouTube está limitando esta conexión. Espera unos "
                        "minutos y reintenta con las cookies de tu navegador "
                        "con sesión iniciada."));
                else if (linea.contains(QLatin1String("ffmpeg not found")))
                    emit registro(QStringLiteral(
                        "⚠ Falta FFmpeg: el audio quedó sin convertir. "
                        "Instálalo y vuelve a descargar."));
                else if (linea.contains(
                             QLatin1String("Requested format is not available")))
                    emit registro(QStringLiteral(
                        "⚠ YouTube no ofreció ese formato. Actualiza yt-dlp "
                        "(yt-dlp -U) y comprueba que Node sea 22 o superior."));
                else
                    emit registro(QStringLiteral("⚠ ")
                                  + linea.mid(7).left(180));
            }
            // Todo lo demás (extracción, warnings internos) no se muestra.
        }
    });

    connect(m_proceso, &QProcess::finished, this,
            [this](int codigo, QProcess::ExitStatus estadoSalida) {
        m_proceso->deleteLater();
        m_proceso = nullptr;
        if (m_cancelado) {
            terminar(false, QStringLiteral("Descarga cancelada."));
            return;
        }
        const bool ok = estadoSalida == QProcess::NormalExit && codigo == 0;
        if (!m_colaTemas.isEmpty() || m_totalTemas > 0) {
            if (!ok)
                ++m_fallos;
            if (!m_colaTemas.isEmpty()) {
                siguienteDeLaCola();
                return;
            }
            m_totalTemas = 0;
            terminar(m_fallos == 0,
                     m_fallos == 0
                         ? QStringLiteral("Descarga completada · ") + m_carpeta
                         : QStringLiteral("Terminó con %1 canción(es) sin descargar.")
                               .arg(m_fallos));
            return;
        }
        terminar(ok, ok ? QStringLiteral("Descarga completada · ") + m_carpeta
                        : QStringLiteral("No se pudo completar la descarga. "
                                         "Revisa el aviso anterior."));
    });

    m_proceso->start(localizarYtDlp(), argumentos);
}

void Descargador::siguienteDeLaCola()
{
    if (m_colaTemas.isEmpty())
        return;
    const QString tema = m_colaTemas.takeFirst();
    const int indice = m_totalTemas - int(m_colaTemas.size());
    ponerLista(true, indice, m_totalTemas);
    ponerTitulo(tema);
    ponerProgresoArchivo(0.0);
    QStringList args = argumentosBase(QStringLiteral("Audio MP3"), m_calidad,
                                      m_carpeta, false, m_caratula);
    args << QStringLiteral("ytsearch1:") + tema + QStringLiteral(" audio");
    lanzarYtDlp(args, QStringLiteral("Tema %1 de %2")
                          .arg(indice).arg(m_totalTemas));
}

// ------------------------------------------------------------------ Spotify
void Descargador::leerCancionSpotify(const QString &url)
{
    QNetworkRequest peticion(QUrl(
        QStringLiteral("https://open.spotify.com/oembed?url=")
        + QString::fromUtf8(QUrl::toPercentEncoding(url))));
    peticion.setHeader(QNetworkRequest::UserAgentHeader,
                       QStringLiteral("Mozilla/5.0"));
    QNetworkReply *respuesta = m_red->get(peticion);
    connect(respuesta, &QNetworkReply::finished, this, [this, respuesta] {
        respuesta->deleteLater();
        const QJsonObject datos =
            QJsonDocument::fromJson(respuesta->readAll()).object();
        const QString titulo = datos.value(QStringLiteral("title")).toString().trimmed();
        if (titulo.isEmpty()) {
            terminar(false, QStringLiteral(
                "No pude leer el título de esa canción de Spotify."));
            return;
        }
        ponerTitulo(titulo);
        QStringList args = argumentosBase(QStringLiteral("Audio MP3"), m_calidad,
                                          m_carpeta, false, m_caratula);
        args << QStringLiteral("ytsearch1:") + titulo + QStringLiteral(" audio");
        lanzarYtDlp(args, QString());
    });
}

void Descargador::leerListaSpotify(const QString &url)
{
    const auto m = kPatronSpotify.match(url);
    const QUrl embed(QStringLiteral("https://open.spotify.com/embed/%1/%2")
                         .arg(m.captured(1), m.captured(2)));
    QNetworkRequest peticion(embed);
    peticion.setHeader(QNetworkRequest::UserAgentHeader,
                       QStringLiteral("Mozilla/5.0"));
    QNetworkReply *respuesta = m_red->get(peticion);
    connect(respuesta, &QNetworkReply::finished, this, [this, respuesta] {
        respuesta->deleteLater();
        const QString html = QString::fromUtf8(respuesta->readAll());
        const QRegularExpression patronJson(
            QStringLiteral(R"(<script id="__NEXT_DATA__" type="application/json">(.*?)</script>)"),
            QRegularExpression::DotMatchesEverythingOption);
        const auto bloque = patronJson.match(html);
        QString nombre;
        QStringList temas;
        if (bloque.hasMatch()) {
            const QJsonDocument doc =
                QJsonDocument::fromJson(bloque.captured(1).toUtf8());
            // Recorrido recursivo buscando "trackList" y el nombre de la lista.
            std::function<void(const QJsonValue &)> recorrer =
                [&](const QJsonValue &nodo) {
                if (nodo.isObject()) {
                    const QJsonObject obj = nodo.toObject();
                    if (obj.contains(QStringLiteral("trackList"))) {
                        for (const QJsonValue &v
                             : obj.value(QStringLiteral("trackList")).toArray()) {
                            const QJsonObject tema = v.toObject();
                            const QString titulo =
                                tema.value(QStringLiteral("title")).toString().trimmed();
                            const QString artista =
                                tema.value(QStringLiteral("subtitle")).toString().trimmed();
                            if (!titulo.isEmpty())
                                temas << (artista.isEmpty()
                                              ? titulo
                                              : artista + QStringLiteral(" - ") + titulo);
                        }
                    }
                    const QString tipo = obj.value(QStringLiteral("type")).toString();
                    if (nombre.isEmpty()
                        && (tipo == QLatin1String("playlist")
                            || tipo == QLatin1String("album")))
                        nombre = obj.value(QStringLiteral("name")).toString();
                    for (const QString &clave : obj.keys())
                        recorrer(obj.value(clave));
                } else if (nodo.isArray()) {
                    for (const QJsonValue &v : nodo.toArray())
                        recorrer(v);
                }
            };
            recorrer(doc.isObject() ? QJsonValue(doc.object())
                                    : QJsonValue(doc.array()));
        }
        if (temas.isEmpty()) {
            terminar(false, QStringLiteral(
                "No pude leer esa playlist de Spotify (¿es pública?). "
                "Prueba con el enlace de compartir."));
            return;
        }
        if (nombre.isEmpty())
            nombre = QStringLiteral("Playlist de Spotify");
        m_carpeta = QDir(m_carpeta).filePath(nombreSeguro(nombre));
        QDir().mkpath(m_carpeta);
        m_colaTemas = temas;
        m_totalTemas = int(temas.size());
        ponerLista(true, 1, m_totalTemas);
        emit registro(QStringLiteral("Playlist «%1» · %2 temas")
                          .arg(nombre).arg(m_totalTemas));
        siguienteDeLaCola();
    });
}
