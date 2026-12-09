//Cambio Pequeño XD

#include <RadioLib.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Pines bus SPI LilyGO T3-S3
#define LORA_SCK  5
#define LORA_MISO 3
#define LORA_MOSI 6

// Pines de control SX1262
#define LORA_CS   7
#define LORA_DIO1 33
#define LORA_RST  8
#define LORA_BUSY 34

SX1262 radio = new Module(LORA_CS, LORA_DIO1, LORA_RST, LORA_BUSY);

// Configuración OLED
#define ANCHO 128
#define ALTO 64
#define OLED_SDA 18
#define OLED_SCL 17

//Variables para calcular mensajes recibidos y perdidos
int NUM_Mensajes = 0;
int numMensajesPerdidosTotales = 0;

//Control de Secuencia
bool primerMensajeRecibido = true;
int ultimoNumeroSecuencia = 0;

//Nodo que permitimos entrar
const String NODO_PERMITIDO = "Nodo07";

Adafruit_SSD1306 pantalla(ANCHO, ALTO, &Wire, -1);

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Inicialización de la pantalla
  Wire.begin(OLED_SDA, OLED_SCL);
  pantalla.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  pantalla.clearDisplay();
  pantalla.setTextSize(1);
  pantalla.setTextColor(SSD1306_WHITE);
  pantalla.display();

  //Inicializar bus SPI primero
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);

  //Inicializar radio LoRa después de SPI
  int estado = radio.begin(868.0);
  if (estado == RADIOLIB_ERR_NONE) {
    int estadoSF = radio.setSpreadingFactor(12);
    radio.setTCXO(1.6);            
    radio.setDio2AsRfSwitch(true);
  

  if (estadoSF == RADIOLIB_ERR_NONE){
    Serial.println("Spreading Factor configurando correctamente");
  } else {
    Serial.println("Error al configurar Spreading Factor");
  } 
  
  }else {
  Serial.println("error al iniciar LoRa");
  }
 }

void loop() {
  String mensaje;
  int estado = radio.receive(mensaje);


  if (estado == RADIOLIB_ERR_NONE) {
    //Establecemos que nuestro separador es punto y coma
    char sep = ';';
    
    int index = mensaje.indexOf(sep);

    //Le metemos el index para que no tenga errores
    if(index != -1){
    String emisor = mensaje.substring(0, index);
    String datos = mensaje.substring(index + 1);
   
      //Revisamos si el mensaje proviene del LoRa que queremos.
      if (emisor == NODO_PERMITIDO){ 
        int numSecuencia = datos.toInt();

        //Numero de menasjes recibidos va aumentando cada vez que recibimos uno.
        NUM_Mensajes++;
        String Recibido = "Recibidos:" + String(NUM_Mensajes);
      
        if (primerMensajeRecibido){
          ultimoNumeroSecuencia = numSecuencia;
          primerMensajeRecibido = false;
        } else {
          int secuenciaEsperada = ultimoNumeroSecuencia + 1;
          if (numSecuencia > secuenciaEsperada){
            int perdidosEnSalto = numSecuencia - secuenciaEsperada;
            numMensajesPerdidosTotales += perdidosEnSalto;
          }
          ultimoNumeroSecuencia = numSecuencia;
        }

        String Perdidos = "Perdidos: " + String(numMensajesPerdidosTotales);
        //Ponemos el mensaje por pantalla.
        pantalla.clearDisplay();
        pantalla.setCursor(0, 0);
        pantalla.println(emisor);
        pantalla.println(datos);
        pantalla.println(Recibido);
         pantalla.println(Perdidos);
        pantalla.display();

        //Delay de toda la vida.
        delay(2000);
      
      }
    }
  }
}