# UCR3 – Status korrigieren – Teststand 1

**Stand:** 06.12.2026, Quellcodebasis v0.88.0 (5340e1a736bb28e00fe5d4ef4ebccb68fc29753e), Core 0.87.0, System 2.14.0, Remote 3.
**Status:** Implementiert im Quellcode; Design-Check und Git-Diff-Check bestanden. Qt-Tests und ARM64-Kompilierung stehen aus. Keine behauptete Hardwarefreigabe. Kein PR eingereicht.

## Bedienung
Fernsehen lange halten → Status korrigieren → „Aktivität ist aus“ oder „Aktivität ist an“ (vorhandene native Übersetzungen). Der Hinweis nennt die ausgewählte Aktivität und dass keine Gerätebefehle gesendet werden. Abbrechen sendet nichts. Der normale kurze Klick bleibt unverändert. Keine Änderung am Core, System oder den Integrationen.

## GitHub-Build (Windows, PowerShell)
1. Auf GitHub den offiziellen Fork anlegen: https://github.com/unfoldedcircle/remote-ui/fork (Konto daCream87; Repo remote-ui).
2. Im eigenen Fork GitHub Actions aktivieren. Git for Windows installieren, falls nicht vorhanden.
3. Das beiliegende Patchfile an einem bekannten Ort ablegen, beispielsweise in Downloads. Dann:

```powershell
git clone --recurse-submodules https://github.com/daCream87/remote-ui.git
cd remote-ui
git remote add upstream https://github.com/unfoldedcircle/remote-ui.git
git fetch upstream --tags
git switch -c feat/activity-state-correction v0.88.0
git submodule update --init --recursive
git apply --check "$env:USERPROFILE\Downloads\UCR3-Activity-State-v0.88.0-test1.patch"
git apply "$env:USERPROFILE\Downloads\UCR3-Activity-State-v0.88.0-test1.patch"
git add .
git commit -m "feat(activity): add manual state correction to activity context menu" -m "Co-authored-by: ChatGPT <chatgpt@openai.com>"
git push -u origin feat/activity-state-correction
```

4. Unter Actions → Activity state correction – UCR3 test build den Lauf öffnen. Der Qt-Testjob muss vor dem ARM64-Build erfolgreich sein. Unter Artifacts wird nach Erfolg ein ZIP angeboten, das das eigentliche installierbare TAR.GZ und dessen SHA256 enthält. ZIP entpacken, **nur die .tar.gz** hochladen. Kein PR, kein Upstream-Release.
5. Alternativ auf einem Linux-Rechner mit Docker: `make ucr2`, anschließend `python3 contrib/activity-state-test/package.py --binary binaries/linux-arm64/release/remote-ui --version 0.88.0-test.1 --out dist`. Die offizielle Toolchain ist unfoldedcircle/r2-toolchain-qt-5.15.19-static:latest. Die Upstream-Toolchain verwendet ein veränderliches latest-Tag; für bitgenaue Reproduktion müsste der tatsächlich genutzte Image-Digest festgehalten werden.

## Vor Installation
Backup im offiziellen Web-Konfigurator exportieren und sicher aufbewahren. PIN des Web-Konfigurators bereithalten. Ausschließlich passend zu System 2.14.0. Geräte-IP aus den Netzwerkeinstellungen ablesen, nicht die MAC-Adresse. Keine Werkseinstellungen laden.
**Herstellerhinweis:** Unfolded Circle unterstützt keine Custom-UI. Schäden durch modifizierte Software sind nicht von der Hersteller-Garantie gedeckt; gesetzliche Rechte bleiben bestehen. Die Bestätigung `void_warranty=yes` wird dauerhaft auf dem Gerät gespeichert und kann nicht zurückgenommen werden. Nur nach bewusster Zustimmung installieren. Die Originalversion kann wieder aktiviert werden, die Bestätigung wird dadurch nicht rückgängig gemacht.

## Installation (erst nach erfolgreichem Build)
In Windows PowerShell die eigene IP und den heruntergeladenen Dateinamen einsetzen:

```powershell
$ip = "IP-DER-REMOTE"
$archive = "C:\Users\DEINNAME\Downloads\UCR3-Activity-State-0.88.0-test.1.1-arm64.tar.gz"
Get-FileHash -Algorithm SHA256 $archive
curl.exe --location "http://${ip}/api/system/install/ui?void_warranty=yes" --form "file=@$archive" -u "web-configurator"
```

Hash mit der .sha256-Datei abgleichen. curl fragt den PIN ab. Nicht in Skript oder Verlauf eintragen. UI startet neu, Display vorübergehend dunkel. Bei wiederholten Startfehlern schaltet die Remote laut Hersteller automatisch auf die Werks-UI zurück. Während des Neustarts nicht die Stromversorgung unterbrechen. Keine Konfiguration wird durch diese UI-Installation bewusst gelöscht oder migriert.

## Rückkehr zur Original-UI (ohne Reset)
```powershell
curl.exe --request PUT "http://${ip}/api/system/install/ui?enable=false" -u "web-configurator"
```
PIN eingeben und UI-Neustart abwarten. Die originale UI bleibt erhalten. Nur wenn gewünscht und nach erfolgreicher Rückkehr zur offiziellen UI die Custom-UI entfernen:
```powershell
curl.exe --request DELETE "http://${ip}/api/system/install/ui" -u "web-configurator"
```
Keine Aktivitäten, Geräte, Profile oder Integrationen entfernen.

## Hardware-Testplan (alle Punkte offen)
| Nr. | Aktion | Soll-Ergebnis |
|---|---|---|
| 1 | Aktive Aktivität lange halten (Text/Kachel und Symbol) | Nur Kontextmenü; kein Start/Stopp |
| 2 | Inaktive Aktivität lange halten | Menü verfügbar, kein Start |
| 3 | Status korrigieren öffnen | Richtige Aktivität, Zustand, Hinweis, AN/AUS und Abbrechen |
| 4 | Fernsehen starten, TV mit Original-FB ausschalten, Aktivität auf AUS stellen | Remote zeigt AUS, andere Geräte bleiben unverändert |
| 5 | Inaktive Aktivität auf AN stellen | Status AN, Geräte bleiben aus |
| 6 | Core-Logs und Geräte beobachten | Nur set_entity_state, keine execute_entity_command/Start-/Stoppsequenz |
| 7 | Dialog abbrechen (Touch, Zurück, D-Pad) | Keine Änderung |
| 8 | Normaler kurzer Klick / normaler Start | Identisch zur Original-UI |
| 9 | Normales Stoppen | Identisch zur Original-UI |
| 10 | Mehrere aktive Aktivitäten | Nur ausgewählte Aktivität ändert sich |
| 11 | Aktivität in einer Gruppe | Korrektur funktioniert auch dort |
| 12 | Web-Konfigurator parallel öffnen | Korrigierter Zustand konsistent mit Remote |
| 13 | Standby, Aufwecken, Neustart | UI stabil; Statuskorrektur ist Laufzeitzustand des Core und kann bei Core-Neustart verloren gehen |
| 14 | DE/EN umschalten | Native, vollständige vorhandene Übersetzungen |
| 15 | Laufende/nicht verfügbare Aktivität, Core getrennt, API verweigert, mehrfach antippen | Hinweis, keine falsche lokale Änderung, keine doppelten Requests |
| 16 | Original-UI wieder aktivieren | Originalversion und bestehende Konfiguration vorhanden |

Zusätzlich prüfen: Nicht-Aktivitätskacheln, Umbenennen, Symbol ändern, Entfernen (nur Menü öffnen, nicht tatsächlich löschen), Hardwaretasten, sehr lange Aktivitätsnamen, verschiedene Profile (eingeschränkt: kein Editiermenü).

## Quellen
- https://github.com/unfoldedcircle/remote-ui/tree/v0.88.0
- https://github.com/unfoldedcircle/remote-ui/blob/v0.88.0/docs/cross-compile.md
- https://unfoldedcircle.github.io/core-api/
- https://github.com/unfoldedcircle/remote-ui/blob/v0.88.0/CONTRIBUTING.md

## Spätere PR-Freigabe
Erst nach Hardware-Test und ausdrücklicher Zustimmung. Fork-spezifische Workflow-/Installationsdateien aus dem Upstream-PR ausschließen; OpenSpec und echte Testergebnisse ergänzen. Beitrag KI-unterstützt.
