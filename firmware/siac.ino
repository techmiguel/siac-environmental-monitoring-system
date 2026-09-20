/*  SOFTWARE:SISTEMA DE INFORMACION AMBIENTAL AL CIUDADANO
 *  Trabajo de Diploma para optar por el título de
 *    == Ingeniero en Automática ==
 *  
 *  Por: Miguel Angel Gonzalez Muñoz
 *  Tutor: Dr. C. Alejandro José Cabrera Sarmiento
 *  
 *  Facultad de Ingeniería Automática y Biomédica
 *  CUJAE 2022
 *  
 *  v1.0
 */

// Comment for non-debug
#define DEBUG

#ifdef DEBUG
#include <SoftwareSerial.h>
#endif

// LIBRERIAS
#include <Keypad.h>
#include <String.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h> 
#include <DHT.h>
#include <Adafruit_I2CDevice.h>
#include "RTClib.h"
#include <WiFiEsp.h>
#include <PubSubClient.h>
#include <EEPROM.h>

#define READ_FROM_EEPROM_FLAG_VAL_DEFAULT 0
#define TOP_TEMP_VAL_DEFAULT              30
#define TOP_HUM_VAL_DEFAULT               80
#define TOP_RAIN_VAL_DEFAULT              10
#define TOP_LIGHT_VAL_DEFAULT             1000
#define TIEMPO_MUESTREO_VAL_DEFAULT       2
#define TIEMPO_ENVIO_VAL_DEFAULT          2

#define eeAddress  0               // index EEPROM
#define READ_FROM_EEPROM_FLAG_ADDR  eeAddress+0
#define TOP_TEMP_ADDR               eeAddress+1
#define TOP_HUM_ADDR                eeAddress+2
#define TOP_LIGHT_ADDR              eeAddress+3
#define TOP_RAIN_ADDR               eeAddress+4
#define TIEMPO_MUESTREO_ADDR        eeAddress+5
#define TIEMPO_ENVIO_ADDR           eeAddress+6
	
#define LDR_1000 1000
#define LDR_100  100
#define LDR_10   10
#define LDR_1    1

#define MQTT_PORT 1883 // puerto mqtt

#define MAX_DISTANCE 55 //sensor de nivel max distance [mm]

#define WIFI_AP "AP_NAME"     // sustituye por el nombre de tu punto de acceso
#define WIFI_PASSWORD "AP_PASSWORD" // sustituye por la contraseña de tu punto de acceso

// VARIABLES DE INSTANCIAS
// KEYPAD
const byte ROWS = 4; //four rows
const byte COLS = 4; //four columns
//symbols keypad
char hexaKeys[ROWS][COLS] = { //can be changed as your keypad be ;)
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}};
byte rowPins[ROWS] = {13, 12, 11, 10}; //connect to the row pinouts of the keypad
byte colPins[COLS] = {9, 8, 7, 6};      //connect to the column pinouts of the keypad

//Wifi init status
int status = WL_IDLE_STATUS;

// DHT
byte customChar[] = { //simbolo *C
  B10011,
  B00100,
  B00100,
  B00100,
  B00100,
  B00100,
  B00100,
  B00011
};

byte customCharMM[] = { //simbolo mm
  B00000,
  B11011,
  B10101,
  B10001,
  B00000,
  B11011,
  B10101,
  B10001
};

// HC-SR04
const int Trigger = 2;   //Pin digital 2 para el Trigger del sensor
const int Echo = 3;   //Pin digital 3  para el Echo del sensor

// LDR
const int LDRPin = A0;   // Pin del LDR
const int Vs = 1024;     // alimentacion 5V al sensor LDR
const int R1 = 10;       // resistencia a GND en la configuracion

// INSTANCIAS
//crear objeto teclado
Keypad keypad = Keypad( makeKeymap(hexaKeys), rowPins, colPins, ROWS, COLS); 
//Crear el objeto lcd  dirección  0x27 y 16 columnas x 2 filas
LiquidCrystal_I2C lcd(0x27,16,2);  
//Crear DHT11
#define DHTPIN 5
DHT dht(DHTPIN, DHT11);
// Crear objeto RTC
RTC_DS1307 rtc;
//Inicializamos el objeto de cliente esp
WiFiEspClient espClient;

// PINES DE LEDS AVISO DE VARIABLE
const int ledAvisoTemp = 53;   // Pin digital 53 para temp
const int ledAvisoHum = 52;   // Pin digital 52 para hum
const int ledAvisoRain = 51;   // Pin digital 51 para lluvia
const int ledAvisoLight = 50;   // Pin digital 53 para luz
//PINES DE LEDS DE ESTADO DE CONEXION
const int ledAvisoWifi = 44;   // Pin digital 44 para WiFi
const int ledAvisoClient = 45;   // Pin digital 45 para Client

// VARIABLES DE PROGRAMA
int topTemp, 
    topHum,    
    topLight,
    topRain,  
    temp,
    hum,
    light,
    rain,
    rtcDay,
    rtcMonth,
    rtcYear,
    rtcMinuto,
    rtcHora,
    tiempoEnvio,
    tiempoMuestreo;

unsigned long 
    lastSend = 0, //Contador para el envio de datos
    lastRead = 0; //Contador para muestreo de datos

char key;    // var for getKey
bool isAM_PM; // var for AM/PM timming
String clientId = "ESP8266Client1"; //needed to indetify ID of client in MQTT
char server[50] = "192.168.XX.XX"; //Nombre o IP del servidor mosquitto, 
					    //Cambia XX.XX por los valores de tu servidor
		
//FUNCIONES
void callback (char* , byte* , unsigned int );
int getValue(void);
int getPrecipitacion(void);
void updateLCD (void);
void keypadEvent(KeypadEvent key);
void sendDataTopic(int val, char* theTopic);
int getLight(void);
void InitWiFi(void);
void readSensors(void);
void compare(void);
void readKeypad(char );
bool dispositivoConectado (void);
void publicarDatos(void);

//needed to be declared after callback function
PubSubClient client(server, MQTT_PORT, callback, espClient);
  // establecido servidor
  // puerto MQTT
  // funcion callback
  // cliente esp

void setup(){
  //SERIAL PARA DEBUG
  #ifdef DEBUG  
  Serial.begin(9600);
  Serial.println("Iniciando...");
  #endif
   
  //configurando LED
  pinMode(ledAvisoTemp, OUTPUT);    //pin como salida
  pinMode(ledAvisoHum, OUTPUT);    //pin como salida
  pinMode(ledAvisoLight, OUTPUT);    //pin como salida
  pinMode(ledAvisoRain, OUTPUT);    //pin como salida
  pinMode(ledAvisoWifi, OUTPUT);    //pin como salida
  pinMode(ledAvisoClient, OUTPUT);    //pin como salida  
  digitalWrite(ledAvisoTemp, HIGH); //Inicializamos el pin con 1, desactivado
  digitalWrite(ledAvisoHum, HIGH); //Inicializamos el pin con 1, desactivado
  digitalWrite(ledAvisoLight, HIGH); //Inicializamos el pin con 1, desactivado
  digitalWrite(ledAvisoRain, HIGH); //Inicializamos el pin con 1, desactivado
  digitalWrite(ledAvisoWifi, HIGH); //Inicializamos el pin con 1, desactivado
  digitalWrite(ledAvisoClient, HIGH); //Inicializamos el pin con 1, desactivado
  #ifdef DEBUG
  Serial.println("Configurando LEDS...");
  #endif
 
  
  // Iniciando DHT11
  dht.begin();
  #ifdef DEBUG
  Serial.println("Iniciando DHT...");
  #endif
  // Iniciando DHT11
  rtc.begin();
  #ifdef DEBUG
  Serial.println("Iniciando RTC...");
  #endif

  // Sensor ultrasonico
  pinMode(Trigger, OUTPUT); //pin como salida
  pinMode(Echo, INPUT);  //pin como entrada
  digitalWrite(Trigger, LOW);//Inicializamos el pin con 0
  #ifdef DEBUG
  Serial.println("Iniciando HC-SR04...");
  #endif
  
  lcd.init();
  lcd.backlight();
  #ifdef DEBUG
  Serial.println("Iniciando LCD...");
  #endif
  
  //Iniciamos la conexión a la red WiFi
  lcd.print("  ..starting..");
  InitWiFi(); //takes some time, no need for delay
  lcd.clear();
  
  bool eeReadFlag = EEPROM.read(eeAddress); // 1: usa los valores de fabrica
                                            // 0: lee datos de la eeprom
  #ifdef DEBUG
  Serial.print("eeReadFlag =");
  Serial.println(eeReadFlag);
  #endif
  
  if (eeReadFlag){
    lcd.print("Default settings");
    delay(1000); // 1 segundo de visualizacion en LCD
    lcd.clear(); // pantalla LCD borrada.
    
    EEPROM.update(TOP_TEMP_ADDR, TOP_TEMP_VAL_DEFAULT) ;
    EEPROM.update(TOP_HUM_ADDR, TOP_HUM_VAL_DEFAULT) ;
    EEPROM.update(TOP_LIGHT_ADDR, TOP_LIGHT_VAL_DEFAULT) ;
    EEPROM.update(TOP_RAIN_ADDR, TOP_RAIN_VAL_DEFAULT) ;
    EEPROM.update(TIEMPO_MUESTREO_ADDR, TIEMPO_MUESTREO_VAL_DEFAULT) ;
    EEPROM.update(TIEMPO_ENVIO_ADDR, TIEMPO_ENVIO_VAL_DEFAULT) ;

    #ifdef DEBUG
    Serial.println("Cargando configuracion por defecto...");
    Serial.print("TopTemp. Val: ");
    Serial.print(TOP_TEMP_VAL_DEFAULT);
    Serial.print("Dir: ");
    Serial.println(TOP_TEMP_ADDR);
    
    Serial.print("TopHum.  Val: ");
    Serial.print(TOP_HUM_VAL_DEFAULT);
    Serial.print("Dir: ");
    Serial.println(TOP_HUM_ADDR);
    
    Serial.print("TopLight.  Val: ");
    Serial.print(TOP_LIGHT_VAL_DEFAULT);
    Serial.print("Dir: ");
    Serial.println(TOP_LIGHT_ADDR);
    
    Serial.print("TopRain.  Val: ");
    Serial.print(TOP_RAIN_VAL_DEFAULT);
    Serial.print("Dir: ");
    Serial.println(TOP_RAIN_ADDR);   
    
    Serial.print("TopRain.  Val: ");
    Serial.print(TOP_RAIN_VAL_DEFAULT);
    Serial.print("Dir: ");
    Serial.println(TOP_RAIN_ADDR);

    Serial.print("TiempoMuestreo.  Val: ");
    Serial.print(TIEMPO_MUESTREO_VAL_DEFAULT);
    Serial.print("Dir: ");
    Serial.println(TIEMPO_MUESTREO_ADDR); 
    
    Serial.print("TiempoEnvio.  Val: ");
    Serial.print(TIEMPO_ENVIO_VAL_DEFAULT);
    Serial.print("Dir: ");
    Serial.println(TIEMPO_ENVIO_ADDR);                             
    #endif
  }
  else {

    lcd.print("Custom settings");
    delay(1000); // 1 segundo de visualizacion en LCD
    
    topTemp = EEPROM.read(TOP_TEMP_ADDR);
    topHum = EEPROM.read(TOP_HUM_ADDR);
    topLight = EEPROM.read(TOP_LIGHT_ADDR);
    topRain = EEPROM.read(TOP_RAIN_ADDR);
    tiempoMuestreo = EEPROM.read(TIEMPO_MUESTREO_ADDR);
    tiempoEnvio = EEPROM.read(TIEMPO_ENVIO_ADDR);

    #ifdef DEBUG
    Serial.println("Cargando configuracion por detectada...");
    Serial.print("TopTemp. Val: ");
    Serial.print(topTemp);
    Serial.print("  Dir: ");
    Serial.println(TOP_TEMP_ADDR);
    
    Serial.print("TopHum.  Val: ");
    Serial.print(topHum);
    Serial.print("  Dir: ");
    Serial.println(TOP_HUM_ADDR);
    
    Serial.print("TopLight.  Val: ");
    Serial.print(topLight);
    Serial.print("  Dir: ");
    Serial.println(TOP_LIGHT_ADDR);
    
    Serial.print("TopRain.  Val: ");
    Serial.print(topRain);
    Serial.print("  Dir: ");
    Serial.println(TOP_RAIN_ADDR);   

    Serial.print("TiempoMuestreo.  Val: ");
    Serial.print(tiempoMuestreo);
    Serial.print("  Dir: ");
    Serial.println(TIEMPO_MUESTREO_ADDR); 
    
    Serial.print("TiempoEnvio.  Val: ");
    Serial.print(tiempoEnvio);
    Serial.print("  Dir: ");
    Serial.println(TIEMPO_ENVIO_ADDR);        
    #endif
  }

  lcd.clear();

  
}
  
void loop(){
    

   if(millis() - lastRead >  tiempoMuestreo*1000) {
      readSensors();        // toma lectura de los sensores
      updateLCD();          // actualiza los valores leidos en la lcd 
      lastRead = millis();
  }

  compare();
  
  key = keypad.getKey();
  if (key) readKeypad(key);
  
    if(millis() - lastSend > tiempoEnvio*1000 ){
      if (dispositivoConectado()){
        #ifdef DEBUG
        Serial.println("Cliente conectado");
        Serial.println("");
        #endif
        publicarDatos();
      }
      lastSend = millis();
 }
       if (client.connected()) client.subscribe("conf/+");
       
       client.loop();     // ask for some MQTT message arrived
      
}//end loop

    
void readSensors(void){
  // DHT11
   hum = dht.readHumidity();
   temp = dht.readTemperature();
   // HCSR04
   rain = getPrecipitacion();
   //LDR
   light = getLight();
   // RTC
   DateTime now = rtc.now();
   rtcDay = now.day();
   rtcMonth = now.month();
   rtcYear = now.year()-2000; //get last numbers xx22
   rtcHora = now.hour();
   rtcMinuto = now.minute();
   
   #ifdef DEBUG
   Serial.println("====Lectura de sensores.=====");
   Serial.print("Temp: ");
   Serial.println(temp);
   Serial.print("Hum: ");
   Serial.println(hum);
   Serial.print("Light: ");
   Serial.println(light);
   Serial.print("Rain: ");
   Serial.println(rain);
   Serial.print("Fecha: ");
   Serial.print(rtcHora);
   Serial.print(':');                 
   Serial.print(rtcMinuto);
   Serial.print(  isAM_PM ? "PM  " : "AM  ");  
   Serial.print(rtcDay);               
   Serial.print('/');               
   Serial.print(rtcMonth);              
   Serial.print('/');               
   Serial.println(rtcYear);
   #endif
   return;
}

int getValue(void){

  lcd.setCursor(0,1);  
  int value = NULL;
  String myString = "";
  char va='0';
  
  while((va)!= '*')
    {  
       va = keypad.getKey(); 
       if (va)
       {
        if(va != 'A' && va != 'B' && va != 'C'&& va != 'D' && va!= '#')
        {
          #ifdef DEBUG
          Serial.println("");
          Serial.print("getValue():");
          #endif
          myString+=va;
          lcd.print (va);
          #ifdef DEBUG
          Serial.print(va);
          #endif
        }
        else if (va == '#'){
          myString=="";
          lcd.setCursor(0,1);
            for (int i=0;i<16;i++)
            {
              lcd.setCursor(i,1);
              lcd.print(" ");
            }
            myString = "";
            #ifdef DEBUG
            Serial.println("BORRANDO...");
            #endif
          lcd.setCursor(0,1);  
        }
        
       }
    };
    value = myString.toInt();
    return value;        
}

int getPrecipitacion (void){
    long t = NULL; //timepo que demora en llegar el eco
    long d = NULL; //distancia en centimetros
    digitalWrite(Trigger, HIGH);
    delay(1);          //pulso de 10us
    digitalWrite(Trigger, LOW);
    t = pulseIn(Echo, HIGH); //ancho del pulso
    d = abs( MAX_DISTANCE - ((t / 58) * 10)) ; // conversion a mm
    return d;
}

int getLight(void){
  int Vin = NULL;
  int R_LDR = NULL;
  int L = NULL;
  Vin = analogRead(LDRPin);     
  R_LDR = (int) (R1* (((Vs-Vin)/Vin))); //calcular R por divisor resistivo
  if (R_LDR <= LDR_1)                   L = 1000;               
  if (R_LDR<=LDR_10 && R_LDR > LDR_1)   L = 100;
  if (R_LDR<=LDR_100 && R_LDR > LDR_10) L = 10;
  if (R_LDR > LDR_100)                  L = 1;
  return L;
}

bool dispositivoConectado (void){
    int statusWiFi; 
    if (WiFi.status()== WL_CONNECTED)
      statusWiFi = 1;                 // 1 conectado
    else
      statusWiFi = 0;                 //0 desconectado
    #ifdef DEBUG
    Serial.println("");
    Serial.print("WiFi: ");
    Serial.println(statusWiFi ? "conectada" : "desconectada");
    #endif
    
    int statusClient = client.connected(); //1 conectado; 0 desconectado

    #ifdef DEBUG
    Serial.println("");
    Serial.print("Cliente MQTT: ");
    Serial.println(statusClient ? "conectado" : "desconectado");
    #endif
    
    if(!statusWiFi) {
      WiFi.begin(WIFI_AP, WIFI_PASSWORD); //conectarse a WiFi
    #ifdef DEBUG
    Serial.println("Reconectando a WiFi...");
    #endif
    }
    else
      if (!statusClient){
        client.connect(clientId.c_str()); //conectarse a client
    #ifdef DEBUG
    Serial.println("Reconectando a broker...");
    #endif
      }

    digitalWrite (ledAvisoWifi, !statusWiFi);          //     1: conectado    : LOW : encendido
                                                       //     0: desconecatado : HIGH: apagado
    digitalWrite (ledAvisoClient,!statusClient);       //     1: conectado     : LOW : encendido
                                                       //     0: desconecatado : HIGH: apagado
    return (statusWiFi && statusClient);  
}
    
    
void publicarDatos(void){   
  sendDataTopic(temp,       "dat/temp");
  sendDataTopic(hum,        "dat/hum");
  sendDataTopic(rain,       "dat/rain");
  sendDataTopic(light,      "dat/light");
  sendDataTopic(rtcHora,    "dat/time/hour");
  sendDataTopic(rtcMinuto,  "dat/time/min");
  sendDataTopic(rtcDay,     "dat/time/day");
  sendDataTopic(rtcMonth,   "dat/time/month");
  sendDataTopic(rtcYear,    "dat/time/year");
}

void compare (void){
  if (temp > topTemp) digitalWrite(ledAvisoTemp, LOW); 
    else digitalWrite(ledAvisoTemp, HIGH);
  if (hum > topHum) digitalWrite(ledAvisoHum, LOW); 
    else digitalWrite(ledAvisoHum, HIGH);
  if (light > topLight) digitalWrite(ledAvisoLight, LOW); 
    else digitalWrite(ledAvisoLight, HIGH);
  if (rain > topRain) digitalWrite(ledAvisoRain, LOW); 
    else digitalWrite(ledAvisoRain, HIGH);
  return;
}

void readKeypad (char theKey){
  
   switch (theKey){
    
        case 0: break;

        case 'A': 
                lcd.home();
                lcd.clear();
                lcd.print("Temp Max: ");
                lcd.setCursor(0,1);
                topTemp = getValue();
                EEPROM.put(TOP_TEMP_ADDR,topTemp); //actualiza el valor de topTemp en EEPROM
                EEPROM.write(READ_FROM_EEPROM_FLAG_ADDR,READ_FROM_EEPROM_FLAG_VAL_DEFAULT);   // actualiza la bandera de lectura en EEPROM al inicializar el programa
                #ifdef DEBUG
                Serial.println("");
                Serial.println("Nueva configuración guardada.");
                Serial.print("TopTemp:");
                Serial.print(topTemp);
                Serial.print("  | Almacenada en:");
                Serial.println(TOP_TEMP_ADDR);
                #endif
                lcd.clear();
                break;
        case 'B': 
                lcd.home();
                lcd.clear();
                lcd.print("Hum. Max: ");
                topHum = getValue();
                EEPROM.put(TOP_HUM_ADDR,topHum); //actualiza el valor de topHum en EEPROM
                EEPROM.write(READ_FROM_EEPROM_FLAG_ADDR,READ_FROM_EEPROM_FLAG_VAL_DEFAULT);   // actualiza la bandera de lectura en EEPROM al inicializar el programa
                #ifdef DEBUG
                Serial.println("");
                Serial.println("Nueva configuración guardada.");
                Serial.print("TopHum:");
                Serial.print(topHum);
                Serial.print("  | Almacenada en:");
                Serial.println(TOP_HUM_ADDR);
                #endif
                lcd.clear();
                break;
        case 'D': 
                lcd.home();
                lcd.clear();
                lcd.print("Light Max: ");
                topLight = getValue();
                EEPROM.put(TOP_LIGHT_ADDR,topLight); //actualiza el valor de topLight en EEPROM  
                EEPROM.write(READ_FROM_EEPROM_FLAG_ADDR,READ_FROM_EEPROM_FLAG_VAL_DEFAULT);   // actualiza la bandera de lectura en EEPROM al inicializar el programa
                #ifdef DEBUG
                Serial.println("");
                Serial.println("Nueva configuración guardada.");
                Serial.print("TopLight:");
                Serial.print(topLight);
                Serial.print("  | Almacenada en:");
                Serial.println(TOP_LIGHT_ADDR);
                #endif
                lcd.clear();              
                break; 
        case 'C': 
                lcd.home();
                lcd.clear();
                lcd.print("Rain Max: ");
                topRain = getValue();
                EEPROM.put(TOP_RAIN_ADDR,topRain); //actualiza el valor de topRain en EEPROM  
                EEPROM.write(READ_FROM_EEPROM_FLAG_ADDR,READ_FROM_EEPROM_FLAG_VAL_DEFAULT);   // actualiza la bandera de lectura en EEPROM al inicializar el programa
                #ifdef DEBUG
                Serial.println("");
                Serial.println("Nueva configuración guardada.");
                Serial.print("TopRain:");
                Serial.print(topRain);
                Serial.print("  | Almacenada en:");
                Serial.println(TOP_RAIN_ADDR);
                #endif
                lcd.clear();
                break; 
        case '*': 
                lcd.home();
                lcd.clear();
                lcd.print("Muestreo(s): ");
                tiempoMuestreo = getValue();
                EEPROM.put(TIEMPO_MUESTREO_ADDR,tiempoMuestreo); //actualiza el valor de tiempo muestreo en EEPROM  
                EEPROM.write(READ_FROM_EEPROM_FLAG_ADDR,READ_FROM_EEPROM_FLAG_VAL_DEFAULT);   // actualiza la bandera de lectura en EEPROM al inicializar el programa
                #ifdef DEBUG
                Serial.println("");
                Serial.println("Nueva configuración guardada.");
                Serial.print("TiempoMuestreo:");
                Serial.print(tiempoMuestreo);
                Serial.print("  | Almacenada en:");
                Serial.println(TIEMPO_MUESTREO_ADDR);
                #endif
                lcd.clear();
                break; 
        case '#': 
                lcd.home();
                lcd.clear();
                lcd.print("Envio(s): ");
                tiempoEnvio = getValue();
                EEPROM.put(TIEMPO_ENVIO_ADDR,tiempoEnvio); //actualiza el valor de tiempo muestreo en EEPROM  
                EEPROM.write(READ_FROM_EEPROM_FLAG_ADDR,READ_FROM_EEPROM_FLAG_VAL_DEFAULT);   // actualiza la bandera de lectura en EEPROM al inicializar el programa
                #ifdef DEBUG
                Serial.println("Nueva configuración guardada.");
                Serial.print("TiempoEnvio:");
                Serial.print(tiempoMuestreo);
                Serial.print("  | Almacenada en:");
                Serial.println(TIEMPO_MUESTREO_ADDR);
                #endif
                lcd.clear();
                break;                
        default: break;
      }
    
}

void updateLCD (void)
{
  unsigned short c = 0;
  unsigned short f = 0;
  // FILA SUPERIOR:
  //temperatura
  lcd.setCursor(c,f);            // posicion 0
  lcd.print(temp);                  // imprime temperatura
  lcd.createChar(0, customChar); 
  c=2;                          //
  lcd.setCursor(2,0);           // posicion 2 
  lcd.write(0);                 // imprime caracter especial *C
  
  // humedad
  c=4;                          // posicion 4
  lcd.setCursor(c,f);            
  lcd.print(hum);                  // imprime humedad 
  lcd.print("%");                // %

  // nivel de lluvia
  c=8;                            //posicion 8 
  lcd.setCursor(c,f);
  if (rain > MAX_DISTANCE)
    lcd.print(MAX_DISTANCE);     // 55mm in this case
  else
    lcd.print(rain);             // impirme lluvia caida
  lcd.createChar(1, customCharMM);
  c=10;                           // posicion10
  lcd.setCursor(c,f);             // impirmir caracter especial mm
  lcd.write(1);

  //iluminancia
  c=12;                           //posicion 12
  lcd.setCursor(c,f);
  
  switch (light){
    case LDR_1: 
      lcd.print("  ");
      lcd.setCursor(c+2,f);
      lcd.print(LDR_1);
      break;
    case LDR_10:
      lcd.print(" ");
      lcd.setCursor(c+1,f);
      lcd.print(LDR_10);
      break;
    case LDR_100:
      lcd.setCursor(c,f);
      lcd.print(LDR_100);
      break;
    case LDR_1000:
      lcd.setCursor(c,f);
      lcd.print("1K ");
      break;
    default:
      break;
}
  lcd.print("L");
  
  //FILA INFERIOR
  c=0; f =1;
  //hora
  lcd.setCursor(c,f);             // posicion 0
  
  if (rtcHora>12){                // ejemplo 14 -> 14-12: 2 PM
    rtcHora = rtcHora - 12;
    isAM_PM = 1;    // 1:pm
  }
  else isAM_PM = 0; //0: am
    if (rtcHora<=9){
     lcd.print(0);    // garantizar la ubicacion
  }    
   lcd.print(rtcHora);
  
  //:
  c=2;                            //posicion2
  lcd.setCursor(c,f); 
  lcd.print(':');                 // imprimir :
  
  //minuto
  c=3;                            //posicion3
  lcd.setCursor(c,f);
  if (rtcMinuto<10)lcd.print(0);
  lcd.print(rtcMinuto);              // imprimir minuto

  // AM/PM
  c=5;                            //posicion5
  lcd.print(  isAM_PM ? "PM" : "AM"); 

  //dia
  c=8;                            //posicion8
  lcd.setCursor(c,f);
  if (rtcDay<10)lcd.print(0);  
  lcd.print(rtcDay);               //imprimir dia
  
  // '/'
  c=10;
  lcd.setCursor(c,f);
  lcd.print('/');               //imprimir /
  
  //mes
  c=11;                         // posicion 11
  lcd.setCursor(c,f);
  if (rtcMonth<10)lcd.print(0);  
  lcd.print(rtcMonth);              //imprimir mes
  
  // '/'
  c=13;                         //posicion13
  lcd.setCursor(c,f);
  lcd.print('/');               //imprimir /

  //año
  c=14;                         //posicion14
  lcd.setCursor(c,f);
  lcd.print(rtcYear);              //imprimir año
  
   return;
  }

  void sendDataTopic(int val, char* theTopic)
{
    String payload = String(val);
    // Send payload
    char attributes[100];
    payload.toCharArray( attributes, 100 );
    client.publish( theTopic, attributes );
    #ifdef DEBUG
    Serial.print("Tema:");
    Serial.print(theTopic);
    Serial.print("    Mensaje:");    
    Serial.println( attributes );
    #endif
}

//Inicializamos la conexión a la red wifi
void InitWiFi()
{
    //Inicializamos el puerto serial
    Serial2.begin(9600); // ESP conectado a UART2
    //Iniciamos la conexión wifi
    WiFi.init(&Serial2);
    status = WiFi.begin(WIFI_AP, WIFI_PASSWORD);
    #ifdef DEBUG
    if (WiFi.status() == WL_NO_SHIELD) {
        Serial.println("El modulo WiFi no esta presente...");    
    }
    #endif
    if(status == WL_CONNECTED) digitalWrite (ledAvisoWifi, LOW); //conectado a wifi
}

void callback (char* topic, byte* payload, unsigned int length){
  String myString="";
  
  #ifdef DEBUG
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  #endif
  
  for (int i = 0; i < length; ++i) {
    myString+=(char)payload[i];
  }
  if (String(topic).equals("conf/tiempoEnvio")) {
    tiempoEnvio=myString.toInt();
    EEPROM.put(TIEMPO_ENVIO_ADDR,tiempoEnvio); //actualiza el valor de tiempo envio en EEPROM  
    EEPROM.write(READ_FROM_EEPROM_FLAG_ADDR,READ_FROM_EEPROM_FLAG_VAL_DEFAULT);   // actualiza la bandera de lectura en EEPROM al inicializar el programa
    #ifdef DEBUG
    Serial.print("Seteado desde broker nuevo intervalo de envio: ");
    Serial.print(tiempoEnvio);
    #endif
  }
   if (String(topic).equals("conf/tiempoMuestreo")) {
    tiempoMuestreo=myString.toInt();
    EEPROM.put(TIEMPO_MUESTREO_ADDR,tiempoMuestreo); //actualiza el valor de tiempo muestreo en EEPROM  
    EEPROM.write(READ_FROM_EEPROM_FLAG_ADDR,READ_FROM_EEPROM_FLAG_VAL_DEFAULT);   // actualiza la bandera de lectura en EEPROM al inicializar el programa
    #ifdef DEBUG
    Serial.print("Seteado desde broker nuevo intervalo de muestreo: ");
    Serial.print(tiempoMuestreo);
    #endif
  }  
  #ifdef DEBUG
  Serial.println();
  #endif
}


