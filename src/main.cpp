// Bibliotecas necessárias para WiFi, servidor web, mDNS e gerenciamento de WiFi
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <WiFiManager.h>

// Definições para o sistema de arquivos e saída de debug
#define FILESYSTEM SPIFFS
#define FORMAT_FILESYSTEM false
#define DBG_OUTPUT_PORT Serial

// Inclusão condicional das bibliotecas do sistema de arquivos
#if FILESYSTEM == FFat
#include <FFat.h>
#endif
#if FILESYSTEM == SPIFFS
#include <SPIFFS.h>
#endif

// Variáveis globais: nome do host, servidor web, arquivo para upload, estado do LED e temporizador
const char* host = "jaPode";
WebServer server(80);
File fsUploadFile;

bool ledState = false;
bool ledBlink=false;
unsigned long tmp=0;
int com=false;

// Função para formatar o tamanho dos bytes em unidades legíveis (B, KB, MB, GB)
String formatBytes(size_t bytes) {
  if (bytes < 1024) {
    return String(bytes) + "B";
  } else if (bytes < (1024 * 1024)) {
    return String(bytes / 1024.0) + "KB";
  } else if (bytes < (1024 * 1024 * 1024)) {
    return String(bytes / 1024.0 / 1024.0) + "MB";
  } else {
    return String(bytes / 1024.0 / 1024.0 / 1024.0) + "GB";
  }
}

// Função para determinar o tipo de conteúdo MIME baseado na extensão do arquivo
String getContentType(String filename) {
  if (server.hasArg("download")) {
    return "application/octet-stream";
  } else if (filename.endsWith(".htm")) {
    return "text/html";
  } else if (filename.endsWith(".html")) {
    return "text/html";
  } else if (filename.endsWith(".css")) {
    return "text/css";
  } else if (filename.endsWith(".js")) {
    return "application/javascript";
  } else if (filename.endsWith(".png")) {
    return "image/png";
  } else if (filename.endsWith(".gif")) {
    return "image/gif";
  } else if (filename.endsWith(".jpg")) {
    return "image/jpeg";
  } else if (filename.endsWith(".ico")) {
    return "image/x-icon";
  } else if (filename.endsWith(".xml")) {
    return "text/xml";
  } else if (filename.endsWith(".pdf")) {
    return "application/x-pdf";
  } else if (filename.endsWith(".zip")) {
    return "application/x-zip";
  } else if (filename.endsWith(".gz")) {
    return "application/x-gzip";
  }
  return "text/plain";
}

// Função para verificar se um arquivo existe no sistema de arquivos
bool exists(String path){
  bool yes = false;
  File file = FILESYSTEM.open(path, "r");
  if(!file.isDirectory()){
    yes = true;
  }
  file.close();
  return yes;
}

// Função para lidar com a leitura de arquivos do sistema de arquivos e enviá-los via servidor
bool handleFileRead(String path) {
  DBG_OUTPUT_PORT.println("handleFileRead: " + path); // Log do caminho do arquivo
  if (path.endsWith("/")) { // Se o caminho termina com /, adiciona index.html
    path += "index.html";
  }
  String contentType = getContentType(path); // Obtém o tipo de conteúdo
  if (exists(path)) { // Se o arquivo existe
    File file = FILESYSTEM.open(path, "r"); // Abre o arquivo
    server.streamFile(file, contentType); // Envia o arquivo via stream
    file.close(); // Fecha o arquivo
    return true;
  }
  return false; // Arquivo não encontrado
}

// Função de configuração inicial, executada uma vez no início
void setup(void) {
  DBG_OUTPUT_PORT.begin(115200); // Inicia a comunicação serial
  DBG_OUTPUT_PORT.print("\n");
  DBG_OUTPUT_PORT.setDebugOutput(true); // Habilita saída de debug
  if (FORMAT_FILESYSTEM) FILESYSTEM.format(); // Formata o sistema de arquivos se necessário
  FILESYSTEM.begin(); // Inicia o sistema de arquivos
  { // Bloco para listar arquivos no sistema de arquivos
      File root = FILESYSTEM.open("/");
      File file = root.openNextFile();
      while(file){
          String fileName = file.name();
          size_t fileSize = file.size();
          DBG_OUTPUT_PORT.printf("FS File: %s, size: %s\n", fileName.c_str(), formatBytes(fileSize).c_str());
          file = root.openNextFile();
      }
      DBG_OUTPUT_PORT.printf("\n");
  }

  // Inicialização do WiFi
    WiFi.mode(WIFI_STA); // Define o modo WiFi como estação
    WiFiManager wm;
    wm.autoConnect("Ryan Web Server", "1221 best turma"); // Conecta automaticamente ao WiFi usando WiFiManager
  
  DBG_OUTPUT_PORT.println("");
  DBG_OUTPUT_PORT.print("Connected! IP address: ");
  DBG_OUTPUT_PORT.println(WiFi.localIP()); // Imprime o IP local

  MDNS.begin(host); // Inicia mDNS para acessar via nome
  DBG_OUTPUT_PORT.print("Open http://");
  DBG_OUTPUT_PORT.print(host);
  DBG_OUTPUT_PORT.println(".local"); // Imprime a URL mDNS

  pinMode(2, OUTPUT);
  pinMode(17, INPUT_PULLUP); // Define o pino 2 como saída para o LED

  // Inicialização do servidor

server.on("/", HTTP_POST, []() { // Manipula requisições POST na raiz para controlar o LED
  if(server.hasArg("state")){ // Se há argumento 'state'
    String state = server.arg("state");
    if(com){
      if(state == "on"){ // Liga o LED
        digitalWrite(2, HIGH);
        ledBlink = false;
      }
      else if(state == "off"){ // Desliga o LED
        digitalWrite(2, LOW);
        ledBlink=false;
      }
      else if(state == "toggle"){ // Inverte o estado do LED
        digitalWrite(2, !digitalRead(2));
        ledBlink=false;
      }
      else if(state == "blink") ledBlink = !ledBlink; // Ativa/desativa o piscar
    }

  }

  server.send(200, "text/plain", "OK"); // Responde OK
});
  
server.on("/state", HTTP_GET, []() { // Manipula GET em /state para obter o estado do LED
    String status;

    if (ledBlink) status = "blink";
    else if (digitalRead(2) == HIGH) status = "on";
    else status = "off";

    server.send(200, "text/plain", status); // Envia o status
});

server.on("/switch-state", HTTP_GET, []() { // Manipula GET em /state para obter o estado do LED
    String status;

    if (!digitalRead(17)){
      status = "on";
      com=true;
    } 
    else {
      status = "off";
      com=false;
    }
    server.send(200, "text/plain", status); // Envia o status
});

  // Chamado quando a URL não é definida aqui, usa para carregar conteúdo do FILESYSTEM
  server.onNotFound([]() {
    if (!handleFileRead(server.uri())) {
      server.send(404, "text/plain", "FileNotFound");
    }
  });
  server.begin(); // Inicia o servidor
  DBG_OUTPUT_PORT.println("HTTP server started");

}

void loop(void) { // Função loop, executada repetidamente
    if(ledBlink) { // Se o piscar estiver ativado
    if(millis() - tmp >= 500){ // A cada 500ms
      digitalWrite(2, !digitalRead(2)); // Inverte o estado do LED
      tmp = millis(); // Atualiza o temporizador
    }
  }
  server.handleClient(); // Processa requisições do cliente
  delay(2); // Pequeno delay para permitir troca de tarefas
}