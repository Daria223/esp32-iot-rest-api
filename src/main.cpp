#include <WiFi.h>             
#include <HTTPClient.h>       
#include <BLEDevice.h>       
#include <BLEUtils.h>
#include <BLEServer.h>
#include <ArduinoJson.h>     
#include <BLE2902.h>          

// ================== Nume si parola wifi de rezerva ====================
const char* DEFAULT_WIFI_SSID = "S24Ultra";
const char* DEFAULT_WIFI_PASS = "daria2005";

// ================== Bluetooth UUIDs ===========================
#define SERVICE_UUID        "5ffa98be-c31c-4fb5-9448-b0e5a08e58df"
#define CHARACTERISTIC_UUID "f7357625-1010-4af8-b96f-ac752e15a77d"

// Pointer catre caracteristica BLE folosita pentru a transmite si a primi mesajul
BLECharacteristic* pCharacteristic;

// Folosit ca sa identifice ce dispozitiv trimite mesajul
String storedTeamId = "A51";

// ================== Scaneaza retelele WiFi ===========================
void handleGetNetworks(BLECharacteristic* characteristic) {
  Serial.println("[handleGetNetworks] START");

  WiFi.mode(WIFI_STA);     // STA = station mode
  WiFi.disconnect();       // Se decontecteaza de la orice alta retea WiFi
  delay(500);              // Asteapta jumatate de secunda

  int n = WiFi.scanNetworks();    // Scaneaza retelele WiFi disponibile
  Serial.printf("[handleGetNetworks] Found %d networks\n", n);

  for (int i = 0; i < n; i++) {
    DynamicJsonDocument result(256);     // Creeaza un mesaj JSON
    result["ssid"] = WiFi.SSID(i);       // Numele retelei WiFi
    result["strength"] = WiFi.RSSI(i);   // Puterea semnalului
    result["encryption"] = WiFi.encryptionType(i);  // Tipul de incriptie al retelei
    result["teamId"] = storedTeamId;

    String out;
    serializeJson(result, out);         // Converteste mesajul JSON la text
    Serial.println("[handleGetNetworks] Sending network JSON: " + out);
    characteristic->setValue(out.c_str());
    characteristic->notify();          // Trimite textul prin BLE
    delay(150);                        
  }

  Serial.println("[handleGetNetworks] DONE");
}

// ================== BLUETOOTH MESSAGE HANDLER ======================
// Clasa care gestionează ce se întâmplă când aplicația trimite date prin Bluetooth
class MyCallbacks : public BLECharacteristicCallbacks { 
  // Funcția care se apelează automat când se scrie un mesaj pe caracteristica BLE
  void onWrite(BLECharacteristic* pChar) override {
    Serial.println("[onWrite] Data received"); // Mesaj de depanare: am primit date prin BLE


    // Preluăm valoarea brută primită de la aplicație (sub formă de string standard C++)
    std::string value = pChar->getValue();   

    // Afișăm în consolă mesajul brut primit pentru verificare
    Serial.println("[onWrite] Raw input: " + String(value.c_str()));

     // Pregătim un document JSON în care vom pune datele primite
    StaticJsonDocument<1024> doc;

    // Încercăm să deserializăm textul JSON primit (îl transformăm din text într-o structură de date JSON)
    DeserializationError err = deserializeJson(doc, value);

    // Dacă s-a produs o eroare la deserializare, afișăm eroare și ieșim din funcție
    if (err) {
      Serial.println("[onWrite] JSON parse error");
      return;
    }

    // Verificăm ce acțiune a cerut aplicația (de ex: "getNetworks", "connect", "getData" etc.)
    String action = doc["action"] | "";    // Dacă nu există "action", se va pune șirul gol ""
    Serial.println("[onWrite] Action: " + action);// Afișăm acțiunea cerută pentru verificare


    // Dacă JSON-ul primit conține un câmp numit "teamId", îl salvăm global
    if (doc.containsKey("teamId")) {
      storedTeamId = doc["teamId"].as<String>();  // Salvăm ID-ul echipei
      Serial.println("[onWrite] teamId set to: " + storedTeamId);// Afișăm cine a trimis cererea
    }

   // === PASUL 1: Dacă aplicația a cerut lista rețelelor WiFi ===
    if (action == "getNetworks") {
      handleGetNetworks(pChar); // Apelează funcția care scanează rețelele și le trimite prin BLE
    }

   // === PASUL 2: Conectare la o rețea WiFi ===
    else if (action == "connect") {
      // Extrage SSID-ul (numele rețelei) din mesajul JSON primit
      String ssid = doc["ssid"] | "";

       // Extrage parola din mesajul JSON primit
      String pass = doc["password"] | "";

       // Afișăm în consolă că încercăm să ne conectăm la rețeaua indicată
      Serial.println("[onWrite] Trying to connect to: " + ssid);

      
      // Începem procesul de conectare la WiFi folosind SSID-ul și parola primite
      WiFi.begin(ssid.c_str(), pass.c_str());

       // Inițializăm un contor pentru a nu rămâne blocați dacă nu se conectează
      int tries = 0;

       // Așteptăm ca WiFi-ul să se conecteze sau să treacă 20 de încercări (10 secunde total)
      while (WiFi.status() != WL_CONNECTED && tries < 20) {
        delay(500); // Așteptăm jumătate de secundă între încercări
        Serial.print(".");// Afișăm un punct ca progres
        tries++;// Creștem contorul de încercări
      }

      Serial.println();// Linie nouă în consolă
      bool connected = WiFi.status() == WL_CONNECTED;  // Verificăm dacă suntem conectați

       // Afișăm în consolă rezultatul: conectat sau eșec
      Serial.println(connected ? "[onWrite] WiFi connected!" : "[onWrite] WiFi connection FAILED!");

      // Creăm un răspuns JSON pentru aplicație
      DynamicJsonDocument resp(256);
      resp["ssid"] = ssid;// Punem în răspuns SSID-ul la care am încercat conectarea
      resp["connected"] = connected;// Punem în răspuns dacă am reușit conectarea sau nu
      resp["teamId"] = storedTeamId; // Adăugăm și teamId-ul ca să știe aplicația cine a trimis

      // Convertim JSON-ul într-un șir de caractere
      String out;
      serializeJson(resp, out);
      pChar->setValue(out.c_str()); // Trimitem răspunsul înapoi prin Bluetooth
      pChar->notify();
    }

    // === PASUL 3: Obține toate rețetele ===
    else if (action == "getData") {

      // Verificăm dacă ESP-ul este conectat la WiFi. Dacă nu, îl conectăm la rețeaua implicită.
      if (WiFi.status() != WL_CONNECTED) {
        WiFi.begin(DEFAULT_WIFI_SSID, DEFAULT_WIFI_PASS); // Conectare la rețeaua implicită
        delay(5000);// Așteptăm 5 secunde pentru conectare
      }

       // Cream un obiect pentru a face o cerere HTTP GET
      HTTPClient http;

       // Inițializăm conexiunea HTTP către URL-ul care returnează lista completă de mese
      http.begin("http://proiectia.bogdanflorea.ro/api/the-meal-db/recipes");
      
      // Executăm cererea GET și stocăm codul de răspuns
      int httpCode = http.GET();

      // Afișăm în consolă statusul HTTP (de exemplu, 200 dacă totul este OK)
      Serial.printf("[onWrite] HTTP GET status: %d\n", httpCode);

      // Verificăm dacă am primit un răspuns valid (200 înseamnă succes)
         if (httpCode == 200) {

           // Citim conținutul răspunsului sub formă de string (conținutul JSON)
        String payload = http.getString();

        // Creăm un document JSON mare pentru a stoca răspunsul
        StaticJsonDocument<8192> doc;

        // Transformăm textul JSON într-un obiect pe care îl putem accesa
        deserializeJson(doc, payload);


          // Extragem array-ul de mese din documentul JSON
        JsonArray meals = doc.as<JsonArray>();

        // Afișăm câte mese am primit
        Serial.printf("[onWrite] Retrieved %d meals\n", meals.size());

        // Parcurgem fiecare reteta din lista 
        for (JsonObject meal : meals) {
          DynamicJsonDocument item(512); // Cream un JSON mic cu datele necesare pentru fiecare reteta
          item["id"] = meal["idMeal"];// Extragem ID-ul mesei
          item["name"] = meal["strMeal"];// Extragem numele mesei
          item["image"] = meal["mealThumb"];// Extragem linkul imaginii
          item["teamId"] = storedTeamId;// Adăugăm teamId-ul pentru a marca cine a cerut datele

           // Convertim structura JSON într-un string
          String out;
          serializeJson(item, out);

          // Trimitem structura JSON prin Bluetooth
          pChar->setValue(out.c_str());
          pChar->notify();

          // Afișăm în consolă mesajul trimis
          Serial.println("[onWrite] Sent meal: " + out);
          delay(150);
        }
      }

      // Terminăm conexiunea HTTP, eliberând resursele
      http.end();
    }

    // === PASUL 4: Obține detalii pentru o reteta ===
    else if (action == "getDetails") {

      // Extrage ID-ul mesei cerute din mesajul JSON primit
      String id = doc["id"] | "";

      // Dacă ESP-ul nu este conectat la internet, ieșim din funcție
      if (WiFi.status() != WL_CONNECTED) return;

       // Construim URL-ul pentru a cere detalii despre masa cu ID-ul specificat
      String url = "http://proiectia.bogdanflorea.ro/api/the-meal-db/recipe?idMeal=" + id;
      Serial.println("[onWrite] Fetching: " + url); // Afișăm în consolă URL-ul

       // Creăm un client HTTP pentru a face cererea
      HTTPClient http;

      // Pregătim clientul HTTP să acceseze URL-ul respectiv
      http.begin(url);

       // Executăm cererea GET și salvăm codul de răspuns
      int httpCode = http.GET();
      Serial.printf("[onWrite] HTTP status: %d\n", httpCode);

      // Dacă răspunsul este OK (200), procesăm răspunsul
      if (httpCode == 200) {

        // Citim conținutul răspunsului sub formă de text
        String payload = http.getString();
        StaticJsonDocument<4096> doc; // Creăm un obiect JSON destul de mare pentru a stoca tot răspunsul
        deserializeJson(doc, payload);// Încercăm să convertim textul JSON într-o structură accesibilă

        // Extragem obiectul JSON care conține datele mesei
        JsonObject meal = doc.as<JsonObject>();

        // Luăm textul complet al descrierii din câmpul "strInstructions"
        String fullDesc = meal["strInstructions"] | "";
        String shortDesc = fullDesc.substring(0, 300);   // Luăm doar primele 300 de caractere din descriere pentru a nu fi prea lungă
        shortDesc += "..."; // Adăugăm puncte de suspensie la final

         // Creăm un obiect JSON pentru a trimite detaliile către aplicație
        DynamicJsonDocument details(1024);
        details["id"] = meal["idMeal"];// ID-ul mesei
        details["name"] = meal["strMeal"];// Numele mesei
        details["image"] = meal["mealThumb"];// Linkul imaginii
        details["description"] = shortDesc; // Descrierea scurtată
        details["teamId"] = storedTeamId; // Etichetă de echipă

           // Convertim JSON-ul într-un string pentru a-l trimite prin BLE
        String out;
        serializeJson(details, out);

        // Afișăm dimensiunea mesajului final
        Serial.printf("[onWrite] Payload size: %d bytes\n", out.length());

        // Trimitem mesajul prin Bluetooth
        pChar->setValue(out.c_str());
        pChar->notify();

         // Afișăm în consolă conținutul trimis
        Serial.println("[onWrite] Sent details: " + out);
      }

        // Închidem conexiunea HTTP pentru a elibera memoria
      http.end();
    }

    // Dacă aplicația trimite o acțiune necunoscută
    else {
      Serial.println("[onWrite] Unknown action: " + action);
    }
  }
};

// ================== CODUL DE INITIALIZARE (rulează o singură dată la pornirea plăcii) ==========================
void setup() {
  Serial.begin(115200);// Inițializează comunicația serială la 115200 bauds (pentru mesaje în consolă)
  Serial.println("[setup] Boot complete"); // Afișează mesaj că setup-ul a început

 // Setează modul WiFi pe STA (station) — adică modul client (nu acces point)
  WiFi.mode(WIFI_STA);     
  
  // Inițializează modulul Bluetooth și setează numele dispozitivului BLE
  BLEDevice::init("A51");     


  BLEServer* server = BLEDevice::createServer(); // Creează un server BLE care acceptă conexiuni de la aplicații
  BLEService* service = server->createService(SERVICE_UUID);   // Creează un serviciu BLE cu UUID-ul specificat 

  // Creează o caracteristică (canal de comunicare) pentru citire, scriere și notificare
  pCharacteristic = service->createCharacteristic(    // UUID-ul caracteristicii 
    CHARACTERISTIC_UUID,
    BLECharacteristic::PROPERTY_READ | // Permite aplicației să citească valoarea
    BLECharacteristic::PROPERTY_WRITE | // Permite aplicației să scrie o comandă
    BLECharacteristic::PROPERTY_NOTIFY  // Permite ESP-ului să trimită date fără cerere (notificare)
  );

  pCharacteristic->addDescriptor(new BLE2902());    // Adaugă un descriptor care permite notificările (necesar pentru multe aplicații)
  pCharacteristic->setCallbacks(new MyCallbacks()); // Leagă caracteristica de clasa care gestionează comenzile (MyCallbacks)
  service->start();     // Pornește serviciul BLE, făcându-l disponibil pentru conexiuni

  BLEAdvertising* adv = BLEDevice::getAdvertising();     // Creează obiectul de advertising (semnal pentru aplicații)
  adv->addServiceUUID(SERVICE_UUID);                    // Include UUID-ul serviciului în pachetul de advertising, astfel aplicația îl poate detecta
  adv->start();                                       // Pornește advertising-ul
  BLEDevice::startAdvertising();                      // Redundanță sigură — începe efectiv broadcasting-ul

  Serial.println("[setup] BLE advertising started"); // Confirmare în consolă că BLE este activ
}

// ================== LOOP (se execută la nesfârșit după setup) ========================
void loop() {
  delay(1000);// Nu face nimic, doar așteaptă — aplicația comunică prin BLE când are nevoie
}
