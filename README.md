# ESP32 IoT Gateway: Mobile-to-Web Bridge via BLE & WiFi

Acest proiect demonstrează integrarea tehnologiilor *Internet of Things (IoT)* folosind modulul de dezvoltare ESP32. Sistemul acționează ca un gateway care permite unei aplicații mobile să interacționeze cu resurse web externe prin protocoale wireless hibride.

## Obiectivul Proiectului
Dezvoltarea unui sistem embedded capabil să realizeze o comunicare bidirecțională:
1. Local: Comunicare cu o aplicație mobilă prin *Bluetooth Low Energy (BLE)*.
2. Remote: Interogarea unui API extern prin *WiFi* utilizând protocolul *HTTP*.

## Funcționalități Principale
Sistemul procesează comenzi primite prin BLE și execută următoarele acțiuni:
*WiFi Scanning:* Detectează rețelele disponibile (SSID, RSSI, tip criptare) și transmite datele către telefon.
*Conectivitate Dinamică:* Permite conectarea la o rețea WiFi specificată de utilizator prin comenzi JSON.
*Integrare REST API:* Interoghează API-ul *TheMealDB* pentru a obține liste de rețete și detalii culinare.
*Procesare JSON:* Deserializarea datelor complexe de pe server și reambalarea lor în structuri simplificate pentru eficiența transmisiei BLE.

## Detalii Tehnice & Hardware
*Microcontroler:* ESP32 (SoC Tensilica Xtensa LX6, 240MHz).
*Protocoale de Comunicare:*
    *BLE:* Server local pentru primirea comenzilor de tip "action".
    *WiFi (STA Mode):* Conexiune la internet pentru accesarea serviciilor cloud.
    *HTTP:* Client GET pentru preluarea datelor în format text.
*Format Date:* JSON (folosit atât pentru comenzile primite, cât și pentru răspunsurile de la API).

## Biblioteci Utilizate
 `WiFi.h` - Gestionarea conexiunii la internet.
 `HTTPClient.h` - Realizarea cererilor către API-ul extern.
 `ArduinoJson.h` - Parsarea și generarea obiectelor JSON.
 `BLEDevice.h`, `BLEServer.h` - Implementarea stack-ului Bluetooth.

## Problem Solving: Debugging Hardware
În etapa de dezvoltare, a fost identificată o problemă critică de instabilitate a stack-ului BLE pe plăcuța inițială (erori de UUID). Prin testare iterativă și diagnosticare hardware, s-a stabilit că sursa problemei era un defect de fabricație al modulului, problema fiind remediată prin migrarea codului pe un modul funcțional.

## Structura Codului
Logica programului este evenimențială. Placa ESP32 se află în stare de așteptare, procesând asincron mesajele primite prin clasa `MyCallbacks`. Fiecare comandă declanșează un flux specific: *Scan -> Connect -> Fetch Data -> Notify App*.

---
*Proiect realizat în cadrul laboratorului de Informatică Aplicată, 2024-2025.*