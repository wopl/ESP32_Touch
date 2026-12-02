# MOBOTIX T24 -- WLAN-Innenstation auf Basis Waveshare ESP32-S3-Touch-LCD-4B

**Ursprünglicher Planungsstand:** 29.11.2026\
**Fortschritt aktualisiert:** 01.12.2026

## Aktueller Projektstand

- Die ESP32-Firmware nutzt WLAN, das Waveshare-Display und LVGL. Das
  Home-Menü bietet Wetter, Uhr, Night und CAM; eine Wischgeste nach rechts
  führt zurück zum Menü.
- Wetterdaten kommen von der DWD-Station Köln/Bonn; Raumtemperaturen können
  über FHEM abgerufen werden. Zwei Wetterdesigns laden RGB565-Rohbilder
  aus Nextcloud und verwenden lokale Fallback-Bilder.
- Zeit und Datum werden per NTP mit der Zeitzone Europe/Berlin angezeigt.
  Es gibt Railroad- und Aviator-Uhren sowie eine Nachttischuhr mit manuell
  einstellbarer Helligkeit.
- CAM ruft JPEG-Einzelbilder der Q24 oder T24 ab; per Tippen wird die Kamera
  gewechselt. Beide konfigurierten Kamera-Endpunkte lieferten bei einem
  Host-Test JPEG-Bilder. Die T24-Anzeige und der Kamerawechsel auf dem Gerät
  sind noch nicht unabhängig visuell bestätigt.
- Klingelerkennung, SIP-Gespräche, bidirektionales Audio, Türöffner sowie
  automatischer Nachtmodus und Aufwecken bei Klingeln sind nicht implementiert.
- Die Firmware wurde gebaut und auf das Gerät geflasht. Die wiederhergestellte
  Wetter-BIN-Ladefunktion und der Wechsel beider Wetterdesigns benötigen
  noch eine visuelle Prüfung auf dem Gerät.

Die folgenden Abschnitte halten die ursprünglichen Ziele und Planungen fest.
Sie beschreiben nicht durchgehend den aktuellen Implementierungsstand. Eine
aktuelle Bedienbeschreibung steht im [Benutzerhandbuch](../user/ESP32TOUCH_USER_GUIDE.md).

## 1. Projektziel

Entwicklung einer eigenständigen Innenstation für eine vorhandene
**MOBOTIX T24** auf Basis des **Waveshare ESP32-S3-Touch-LCD-4B**.

Das Waveshare-Gerät kommuniziert direkt über WLAN mit der T24. Die
Anwendung läuft vollständig auf dem ESP32-S3.

### Feste Rahmenbedingungen

-   Kein zusätzlicher Linux-Rechner, Raspberry Pi oder separater
    Vermittlungsserver.
-   WLAN als Netzwerkverbindung.
-   Eigene Firmware und eigene Touch-Bedienoberfläche.
-   Originale Waveshare-Firmware und Demo-Anwendungen sollen bei Bedarf
    wiederherstellbar bleiben.
-   Vor dem ersten Flashen den Sicherungs- und Wiederherstellungsweg der
    Original-Firmware prüfen.

## 2. Zielhardware

### Waveshare ESP32-S3-Touch-LCD-4B

-   ESP32-S3
-   Touchdisplay mit 480 × 480 Pixeln
-   WLAN
-   integriertes Mikrofon und Lautsprecher
-   Erweiterungsanschluss / GPIOs
-   weitere Peripherie gemäß Waveshare-Dokumentation

Die genaue Belegung des Erweiterungsanschlusses sowie Display-,
Backlight- und Audioansteuerung sind anhand des offiziellen Schaltplans
zu verifizieren.

### Türstation

-   Vorhandene MOBOTIX T24
-   Netzwerkkommunikation mit dem Waveshare-Gerät über WLAN
-   Vorhandene T24-Konfiguration möglichst unverändert weiterverwenden

## 3. Funktionale Anforderungen

### 3.1 Hauptbildschirm

Eigene Startoberfläche mit: - großer Uhrzeitanzeige - Datum und
Wochentag - Wetteranzeige - Zugriff auf die MOBOTIX-Türkommunikation -
Einstellungen - Nachtmodus bzw. Anzeigeeinstellungen

Gestaltung und Anordnung werden später festgelegt.

### 3.2 Uhrzeit und Datum

-   Uhrzeit über NTP beziehen.
-   Datum und Wochentag anzeigen.
-   Zeitzone `Europe/Berlin` und Sommer-/Winterzeit berücksichtigen.
-   Optional vorhandene RTC zur Überbrückung von WLAN-Ausfällen nutzen;
    Hardwareunterstützung prüfen.

### 3.3 Wetter

-   Wetterdaten über WLAN von einem Wetterdienst abrufen.
-   Aktuelle Wetterdaten auf dem Hauptbildschirm anzeigen.
-   Wettervorhersage optional später ergänzen.
-   Open-Meteo ist ein möglicher Datenanbieter.
-   Standort und gewünschte Wetterdaten sind noch festzulegen.

### 3.4 MOBOTIX-Türkommunikation

Das Waveshare-Gerät soll als zusätzliche Innenstation für die T24
dienen.

Gewünschte Funktionen: - Klingelereignis erkennen. - Bei Klingeln
automatisch von der Startoberfläche zur Türkommunikation wechseln. -
Livebild der T24 anzeigen. - Gespräch annehmen und beenden. -
Gegensprechen über integriertes Mikrofon und Lautsprecher. - Türöffner
über eine Touch-Schaltfläche betätigen.

Zu untersuchende Schnittstellen und Verfahren: - Video-Stream der T24
und geeigneter Zugriffsweg. - SIP für Anrufaufbau und
Gesprächssteuerung. - RTP und unterstützte Audiocodecs, beispielsweise
G.711 A-law/μ-law, sofern mit der konkreten T24-Konfiguration
kompatibel. - DTMF bzw. das von der T24 vorgesehene Verfahren zur
Türöffnersteuerung. - Verfahren zur Erkennung eines Klingelereignisses.

**Noch nicht nachgewiesen:** Das Zusammenspiel dieser Funktionen mit der
konkreten T24-Firmware. Vor der Implementierung müssen Firmwarestand,
aktivierte Dienste und tatsächliche Schnittstellen geprüft werden.

### 3.5 Nachtmodus und Display

Gewünschtes Verhalten: - Zeitgesteuerter Nachtmodus. - Nachts
Displayhelligkeit reduzieren oder Display vollständig abdunkeln. - Bei
Berührung Display wieder aktivieren. - Bei Klingeln Display unabhängig
vom Nachtmodus aktivieren und die Türkommunikation anzeigen.

Noch offen: - Vollständig schwarzes Display oder schwach sichtbare
Uhrzeitanzeige. - Beginn und Ende des Nachtmodus. - Helligkeitsstufen
und Aufwachverhalten.

Die Entscheidung dazu wird später getroffen.

## 4. Technische Leitplanken

-   Eigene Firmware für den ESP32-S3.
-   Bevorzugte Umsetzung in C/C++.
-   LVGL als mögliche GUI-Bibliothek.
-   WLAN als Netzwerkverbindung.
-   Video, SIP/Telefonie, Audio, Zeit/Wetter und GUI modular
    implementieren.
-   Kein externer Linux-Rechner und kein separater Server als notwendige
    Laufzeitkomponente.

### Vorgesehene Softwaremodule

``` text
Firmware
├── System
│   ├── WLAN / Netzwerk
│   ├── NTP / Zeitverwaltung
│   └── Gerätekonfiguration
├── Benutzeroberfläche
│   ├── Hauptbildschirm
│   ├── Wetteranzeige
│   ├── Türkommunikation
│   └── Einstellungen
├── Display
│   ├── Displaytreiber
│   ├── Touch
│   └── Backlight / Nachtmodus
├── MOBOTIX
│   ├── Videoempfang und -darstellung
│   ├── Klingelereignisse
│   ├── SIP-Signalisierung
│   ├── RTP-Audio
│   └── Türöffnersteuerung
└── Dienste
    ├── Wetterdaten
    └── Zeit / Datum
```

Die Modulaufteilung ist ein Architekturvorschlag. Die konkrete
Bibliotheks- und Protokollauswahl erfolgt nach Prüfung der
T24-Schnittstellen und der Ressourcen des ESP32-S3.

## 5. Entwicklungsreihenfolge

1.  **Hardware-Grundlagen**
    -   Waveshare-Dokumentation und Schaltplan prüfen.
    -   Display, Touch, WLAN und Audio testen.
    -   Original-Firmware und Wiederherstellungsweg sichern.
2.  **Grundgerüst der eigenen Firmware**
    -   Entwicklungsumgebung einrichten.
    -   Display und Touch initialisieren.
    -   LVGL-Oberfläche aufbauen.
    -   WLAN-Verbindung herstellen.
3.  **Uhrzeit und Wetter**
    -   NTP und Zeitzone einrichten.
    -   Datum und Uhrzeit darstellen.
    -   Wetterdaten abrufen und anzeigen.
4.  **Nachtmodus**
    -   Backlight-Steuerung testen.
    -   Zeitsteuerung und Aufwecken durch Touch implementieren.
    -   Aufwecken durch Klingelereignis vorsehen.
5.  **MOBOTIX-Video**
    -   Videozugriff der T24 ermitteln.
    -   Stream zunächst unabhängig von der GUI testen.
    -   Geeigneten Stream sowie praktikable Auflösung und Bildrate
        bestimmen.
    -   Bild auf dem Waveshare darstellen.
6.  **Klingelereignis und SIP**
    -   T24-Konfiguration und SIP-Fähigkeiten prüfen.
    -   Klingelereignis erkennen.
    -   SIP-Anruf annehmen und beenden.
    -   Audio in beide Richtungen testen.
7.  **Türöffner**
    -   Unterstütztes Steuerverfahren ermitteln.
    -   Türöffner-Funktion integrieren.
    -   Bedienung und Berechtigungen absichern.
8.  **Gesamtintegration**
    -   Automatischer Wechsel zwischen Startbildschirm und Türkamera.
    -   Audio-, Video- und Touch-Bedienung zusammenführen.
    -   WLAN-Ausfall und Wiederverbindung behandeln.
    -   Langzeittest durchführen.

## 6. Noch benötigte Informationen / offene Punkte

-   Exakte Firmwareversion der MOBOTIX T24.
-   Ist SIP auf der T24 aktiviert und wie ist es konfiguriert?
-   Welche SIP-Konten bzw. Endgeräte sind bereits eingerichtet?
-   Welche Video-Streams und Netzwerkzugriffe bietet die konkrete
    T24-Konfiguration?
-   Wie wird das Klingelereignis derzeit signalisiert bzw. an andere
    Geräte gemeldet?
-   Welches Verfahren ist für die Türöffnersteuerung konfiguriert?
-   Ist die T24 im gleichen lokalen Netzwerk wie das Waveshare-Gerät
    erreichbar?
-   Welcher Wetterstandort soll verwendet werden?

## 7. Abnahmekriterien

-   Waveshare startet selbstständig und verbindet sich per WLAN.
-   Startoberfläche zeigt Uhrzeit, Datum und Wetter.
-   Nachtmodus funktioniert gemäß späterer Festlegung.
-   Klingelereignis der T24 wird erkannt.
-   Livebild der T24 erscheint auf dem Display.
-   Gegensprechen ist in beide Richtungen möglich.
-   Türöffner kann über die Oberfläche nach dem vorgesehenen
    T24-Verfahren betätigt werden.
-   Kein zusätzlicher Linux-Rechner oder separater Vermittlungsserver
    ist erforderlich.

## 8. Dokumentation und Referenzen

-   Waveshare-Dokumentation:
    https://docs.waveshare.com/ESP32-S3-Touch-LCD-4B
-   Waveshare-GitHub:
    https://github.com/waveshareteam/ESP32-S3-Touch-LCD-4B
-   MOBOTIX T24: Handbücher und Firmware-Dokumentation passend zur
    installierten Version
-   ESP-IDF: https://docs.espressif.com/projects/esp-idf/
-   LVGL: https://docs.lvgl.io/
-   Open-Meteo (möglicher Wetterdatenanbieter): https://open-meteo.com/

------------------------------------------------------------------------

**Planungshinweis:** Dieses Dokument beschreibt Anforderungen und eine
mögliche Architektur. Insbesondere die direkte Kombination aus
MOBOTIX-T24-Video, SIP, RTP-Audio, Klingelerkennung und Türöffner auf
dem ESP32-S3 ist noch ein Entwicklungsziel. Die Machbarkeit muss mit der
vorhandenen T24-Firmware praktisch bestätigt werden.
