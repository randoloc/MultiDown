import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Dialogs
import QtCore

// MultiDown v1.4 — interfaz oscura, limpia y directa.
// Un enlace, opciones claras y progreso sin ruido: archivo actual y,
// en playlists, también el total de la lista.
ApplicationWindow {
    id: ventana
    visible: true
    width: 820
    height: 720
    minimumWidth: 700
    minimumHeight: 620
    title: "MultiDown v1.4"
    color: fondo

    readonly property color fondo: "#0e0e13"
    readonly property color tarjeta: "#17171f"
    readonly property color tarjeta2: "#20202b"
    readonly property color borde: "#2b2b38"
    readonly property color texto: "#f4f4f8"
    readonly property color textoSuave: "#9b9bb0"
    readonly property color acento: "#7c5cff"
    readonly property color verde: "#1ed760"
    readonly property color entrada: "#111119"

    Settings {
        id: ajustes
        property string carpeta: StandardPaths.writableLocation(StandardPaths.DownloadLocation) + "/MultiDown"
        property string formato: "Audio MP3"
        property string calidad: "320 kbps"
        property bool caratula: true
        property string cookies: "Safari"
        property string rutaCookies: ""
    }

    function calidadesPara(formato) {
        return formato === "Video MP4"
            ? ["Mejor disponible", "1080p", "720p", "480p", "360p"]
            : ["320 kbps", "192 kbps", "128 kbps"]
    }
    function aplicarFormato(formato) {
        ajustes.formato = formato
        comboCalidad.model = calidadesPara(formato)
        var i = comboCalidad.model.indexOf(ajustes.calidad)
        comboCalidad.currentIndex = i >= 0 ? i : 0
    }

    // ---------------------------------------------------------- componentes
    component Tarjeta: Rectangle {
        default property alias contenido: columna.data
        Layout.fillWidth: true
        color: ventana.tarjeta
        border.color: ventana.borde
        border.width: 1
        radius: 16
        implicitHeight: columna.implicitHeight + 32
        ColumnLayout {
            id: columna
            anchors.fill: parent
            anchors.margins: 18
            spacing: 12
        }
    }

    component Boton: Button {
        id: boton
        property bool principal: false
        property bool seleccionado: false
        font.pixelSize: principal ? 14 : 13
        font.bold: principal || seleccionado
        leftPadding: principal ? 28 : 16
        rightPadding: principal ? 28 : 16
        topPadding: principal ? 12 : 9
        bottomPadding: principal ? 12 : 9
        contentItem: Text {
            text: boton.text
            font: boton.font
            color: !boton.enabled ? "#5c5c6e"
                   : boton.principal ? "#0b0b10"
                   : boton.seleccionado ? "white" : ventana.texto
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: 11
            color: !boton.enabled ? "#15151d"
                   : boton.principal ? (boton.hovered ? "#25e56a" : ventana.verde)
                   : boton.seleccionado ? ventana.acento
                   : boton.hovered ? "#2a2a38" : ventana.tarjeta2
            border.color: boton.principal || boton.seleccionado
                          ? "transparent" : ventana.borde
            border.width: 1
            Behavior on color { ColorAnimation { duration: 120 } }
        }
    }

    component Campo: TextField {
        color: ventana.texto
        placeholderTextColor: "#5c5c6e"
        font.pixelSize: 14
        leftPadding: 13
        rightPadding: 13
        topPadding: 11
        bottomPadding: 11
        selectionColor: ventana.acento
        background: Rectangle {
            color: ventana.entrada
            radius: 11
            border.width: 1
            border.color: parent.activeFocus ? ventana.acento : ventana.borde
        }
    }

    component Combo: ComboBox {
        id: combo
        font.pixelSize: 13
        implicitWidth: 180
        contentItem: Text {
            text: combo.displayText
            font: combo.font
            color: ventana.texto
            leftPadding: 11
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
        background: Rectangle {
            color: ventana.tarjeta2
            radius: 10
            border.width: 1
            border.color: combo.activeFocus ? ventana.acento : ventana.borde
        }
        popup.background: Rectangle {
            color: ventana.tarjeta2
            radius: 10
            border.color: ventana.borde
            border.width: 1
        }
        delegate: ItemDelegate {
            width: combo.width
            contentItem: Text {
                text: modelData
                color: ventana.texto
                font.pixelSize: 13
                verticalAlignment: Text.AlignVCenter
            }
            background: Rectangle {
                color: highlighted ? ventana.acento : "transparent"
                radius: 7
            }
            highlighted: combo.highlightedIndex === index
        }
    }

    component Etiqueta: Label {
        color: ventana.textoSuave
        font.pixelSize: 12
        font.bold: true
        font.capitalization: Font.AllUppercase
    }

    component BarraProgreso: ColumnLayout {
        property string titulo
        property double valor: 0
        property color colorBarra: ventana.acento
        spacing: 6
        RowLayout {
            Label {
                text: titulo
                color: ventana.textoSuave
                font.pixelSize: 12
            }
            Item { Layout.fillWidth: true }
            Label {
                text: Math.round(valor) + " %"
                color: ventana.texto
                font.pixelSize: 12
                font.bold: true
            }
        }
        ProgressBar {
            Layout.fillWidth: true
            from: 0
            to: 100
            value: valor
            background: Rectangle {
                implicitHeight: 9
                radius: 5
                color: ventana.tarjeta2
            }
            contentItem: Item {
                Rectangle {
                    width: parent.width * Math.min(1, Math.max(0, valor / 100))
                    height: parent.height
                    radius: 5
                    color: colorBarra
                    Behavior on width { NumberAnimation { duration: 180 } }
                }
            }
        }
    }

    // -------------------------------------------------------------- diseño
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 14

        // Cabecera
        RowLayout {
            spacing: 14
            Rectangle {
                width: 46
                height: 46
                radius: 13
                color: ventana.acento
                Label {
                    anchors.centerIn: parent
                    text: "↓"
                    color: "white"
                    font.pixelSize: 26
                    font.bold: true
                }
            }
            ColumnLayout {
                spacing: 1
                RowLayout {
                    spacing: 9
                    Label {
                        text: "MultiDown"
                        color: ventana.texto
                        font.pixelSize: 27
                        font.bold: true
                    }
                    Rectangle {
                        radius: 7
                        color: ventana.tarjeta2
                        border.color: ventana.borde
                        implicitWidth: textoVersion.implicitWidth + 14
                        implicitHeight: textoVersion.implicitHeight + 6
                        Label {
                            id: textoVersion
                            anchors.centerIn: parent
                            text: "v1.4"
                            color: ventana.textoSuave
                            font.pixelSize: 11
                            font.bold: true
                        }
                    }
                }
                Label {
                    text: "Música y vídeo de YouTube, Spotify y más"
                    color: ventana.textoSuave
                    font.pixelSize: 12
                }
            }
            Item { Layout.fillWidth: true }
            Boton {
                text: "Abrir carpeta"
                onClicked: descargador.abrirCarpeta(campoCarpeta.text)
            }
        }

        // Aviso de permisos (solo si falta; macOS no permite pedirlo con
        // un diálogo, así que se lleva al usuario al panel exacto)
        Rectangle {
            id: avisoPermisos
            Layout.fillWidth: true
            visible: !descargador.accesoTotalDisco() && !descartado
            property bool descartado: false
            color: "#2a2118"
            border.color: "#8a6d3b"
            border.width: 1
            radius: 16
            implicitHeight: columnaPermisos.implicitHeight + 32
            ColumnLayout {
                id: columnaPermisos
                anchors.fill: parent
                anchors.margins: 18
                spacing: 8
                Label {
                    text: "Falta un permiso de macOS"
                    color: "#f5c66b"
                    font.pixelSize: 14
                    font.bold: true
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    color: ventana.texto
                    font.pixelSize: 12
                    text: "Para usar las cookies de Safari, macOS exige «Acceso "
                        + "total al disco» para la app que lanza MultiDown "
                        + "(Qt Creator si compilas desde ahí, o MultiDown.app). "
                        + "Con Chrome o Firefox no hace falta."
                }
                RowLayout {
                    spacing: 10
                    Boton {
                        text: "Abrir Acceso total al disco"
                        principal: true
                        onClicked: descargador.abrirAjustesPermisos()
                    }
                    Boton {
                        text: "Ya lo concedí"
                        onClicked: avisoPermisos.visible =
                            !descargador.accesoTotalDisco()
                    }
                    Boton {
                        text: "Ahora no"
                        onClicked: avisoPermisos.descartado = true
                    }
                }
            }
            Timer {
                interval: 3000
                repeat: true
                running: avisoPermisos.visible
                onTriggered: if (descargador.accesoTotalDisco())
                                 avisoPermisos.visible = false
            }
        }

        // Enlace
        Tarjeta {
            Etiqueta { text: "Enlace" }
            RowLayout {
                spacing: 10
                Campo {
                    id: campoUrl
                    Layout.fillWidth: true
                    placeholderText: "Pega un enlace de canción, vídeo o playlist…"
                    onTextChanged: etiquetaDeteccion.text =
                        descargador.clasificar(text)
                    onAccepted: botonDescargar.clicked()
                }
                Boton {
                    text: "Pegar"
                    onClicked: campoUrl.text = descargador.pegarPortapapeles()
                }
                Boton {
                    text: "Limpiar"
                    enabled: campoUrl.text.length > 0 && !descargador.ocupado
                    onClicked: campoUrl.text = ""
                }
            }
            Label {
                id: etiquetaDeteccion
                text: "Pega un enlace para empezar."
                color: ventana.verde
                font.pixelSize: 12
            }
        }

        // Opciones
        Tarjeta {
            RowLayout {
                spacing: 22
                ColumnLayout {
                    spacing: 8
                    Etiqueta { text: "Formato" }
                    RowLayout {
                        spacing: 0
                        Repeater {
                            model: ["Audio MP3", "Audio M4A", "Video MP4"]
                            Boton {
                                text: modelData
                                seleccionado: ajustes.formato === modelData
                                onClicked: ventana.aplicarFormato(modelData)
                            }
                        }
                    }
                }
                ColumnLayout {
                    spacing: 8
                    Etiqueta { text: "Calidad" }
                    Combo {
                        id: comboCalidad
                        model: ventana.calidadesPara(ajustes.formato)
                        onCurrentTextChanged: ajustes.calidad = currentText
                    }
                }
                ColumnLayout {
                    spacing: 8
                    Etiqueta { text: "Carátula" }
                    CheckBox {
                        id: checkCaratula
                        text: "Incrustar carátula y metadatos"
                        checked: ajustes.caratula
                        onCheckedChanged: ajustes.caratula = checked
                        font.pixelSize: 13
                        contentItem: Text {
                            text: checkCaratula.text
                            font: checkCaratula.font
                            color: ventana.texto
                            leftPadding: checkCaratula.indicator.width + 8
                            verticalAlignment: Text.AlignVCenter
                        }
                        indicator: Rectangle {
                            implicitWidth: 18
                            implicitHeight: 18
                            radius: 6
                            color: checkCaratula.checked
                                   ? ventana.acento : ventana.entrada
                            border.color: checkCaratula.checked
                                          ? ventana.acento : ventana.borde
                            border.width: 1
                            Text {
                                anchors.centerIn: parent
                                text: "✓"
                                color: "white"
                                font.pixelSize: 12
                                visible: checkCaratula.checked
                            }
                        }
                    }
                }
                Item { Layout.fillWidth: true }
            }

            RowLayout {
                spacing: 10
                ColumnLayout {
                    spacing: 8
                    Etiqueta { text: "Acceso a YouTube (cookies)" }
                    Combo {
                        id: comboCookies
                        model: ["Ninguna", "Safari", "Chrome", "Firefox",
                                "Brave", "Edge", "Fichero cookies.txt"]
                        currentIndex: Math.max(0, model.indexOf(ajustes.cookies))
                        onCurrentTextChanged: ajustes.cookies = currentText
                    }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Etiqueta { text: "Carpeta de descarga" }
                    RowLayout {
                        spacing: 10
                        Campo {
                            id: campoCarpeta
                            Layout.fillWidth: true
                            text: ajustes.carpeta
                            font.pixelSize: 13
                            onTextChanged: ajustes.carpeta = text
                        }
                        Boton {
                            text: "Elegir…"
                            onClicked: dialogoCarpeta.open()
                        }
                    }
                }
            }

            RowLayout {
                visible: comboCookies.currentText === "Fichero cookies.txt"
                spacing: 10
                Campo {
                    id: campoCookies
                    Layout.fillWidth: true
                    placeholderText: "Ruta de tu cookies.txt exportado de YouTube"
                    text: ajustes.rutaCookies
                    font.pixelSize: 13
                    onTextChanged: ajustes.rutaCookies = text
                }
                Boton {
                    text: "Elegir…"
                    onClicked: dialogoCookies.open()
                }
            }
        }

        // Acción + progreso
        Tarjeta {
            RowLayout {
                spacing: 10
                Boton {
                    id: botonDescargar
                    text: descargador.ocupado ? "Descargando…" : "↓  Descargar"
                    principal: true
                    enabled: !descargador.ocupado
                    onClicked: {
                        if (campoUrl.text.trim() === "") {
                            etiquetaDeteccion.text = "Pega primero un enlace."
                            campoUrl.forceActiveFocus()
                            return
                        }
                        registro.clear()
                        descargador.descargar(
                            campoUrl.text, ajustes.formato,
                            comboCalidad.currentText, campoCarpeta.text,
                            checkCaratula.checked,
                            comboCookies.currentText === "Fichero cookies.txt"
                                ? "file:" + campoCookies.text
                                : comboCookies.currentText)
                    }
                }
                Boton {
                    text: "Cancelar"
                    enabled: descargador.ocupado
                    onClicked: descargador.cancelar()
                }
                Item { Layout.fillWidth: true }
                Label {
                    text: descargador.estado
                    color: ventana.textoSuave
                    font.pixelSize: 12
                    elide: Text.ElideRight
                    Layout.maximumWidth: 340
                }
            }

            Label {
                Layout.fillWidth: true
                visible: descargador.tituloActual.length > 0
                text: descargador.tituloActual
                color: ventana.texto
                font.pixelSize: 13
                font.bold: true
                elide: Text.ElideRight
            }

            BarraProgreso {
                Layout.fillWidth: true
                titulo: descargador.esLista ? "Archivo actual" : "Descarga"
                valor: descargador.progreso
                colorBarra: ventana.acento
            }
            BarraProgreso {
                Layout.fillWidth: true
                visible: descargador.esLista
                titulo: descargador.totalItems > 0
                    ? "Playlist completa · tema " + descargador.indiceActual
                      + " de " + descargador.totalItems
                    : "Playlist completa"
                valor: descargador.progresoTotal
                colorBarra: ventana.verde
            }
        }

        // Actividad (solo lo importante)
        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            background: Rectangle {
                color: ventana.tarjeta
                radius: 16
                border.color: ventana.borde
                border.width: 1
            }
            TextArea {
                id: registro
                readOnly: true
                wrapMode: TextArea.Wrap
                color: ventana.textoSuave
                font.pixelSize: 12
                placeholderText: "La actividad de tus descargas aparecerá aquí."
                placeholderTextColor: "#5c5c6e"
                background: null
                padding: 16
            }
        }
    }

    FileDialog {
        id: dialogoCookies
        title: "Fichero cookies.txt"
        nameFilters: ["Cookies (*.txt)", "Todos (*)"]
        onAccepted: campoCookies.text =
            decodeURIComponent(selectedFile.toString().replace("file://", ""))
    }

    FolderDialog {
        id: dialogoCarpeta
        title: "Carpeta de descarga"
        onAccepted: campoCarpeta.text =
            decodeURIComponent(selectedFolder.toString().replace("file://", ""))
    }

    Connections {
        target: descargador
        function onRegistro(linea) {
            registro.append(linea)
        }
    }

    Component.onCompleted: {
        ventana.aplicarFormato(ajustes.formato)
        campoUrl.forceActiveFocus()
    }
}
