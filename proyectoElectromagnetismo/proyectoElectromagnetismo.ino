#include <IRremote.hpp>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_PCD8544.h>

//Librerias usadas:
// Adafruit BusIO [by Adafruit]
// Adafruit GFX Library [by Adafruit]
// Adafruit PCD8544 Nokia 5110 LCD Library [by purchasing products from Adafruit!]
// IRremote [by Ken Shirriff http://www.righto.com]

Adafruit_PCD8544 display = Adafruit_PCD8544(11, 10, 9, 8, 7);

// Para un dipolo magnético (imán), el campo magnético decae con **1/r³**:
// B(r) = (μ₀/4π) × (2m/r³)

// Donde:
// - B(r) = campo magnético a distancia r
// - m = momento magnético (lo que queremos encontrar)
// - r = distancia (1, 2, 3, ... 8 cm)
// - μ₀/4π = constante = 1×10⁻⁷ T·m/A

// Función que recibe array de lecturas brutas y retorna momento magnético promedio
float obtenerMomentoMagnetico(int lecturas[8]) {
  const float MU0 = 4 * PI * 1e-7;  // Permeabilidad magnética del vacío
  
  float sumaMomentos = 0;
  int puntosValidos = 0;
  
  // Recorrer cada medición
  for (int i = 0; i < 8; i++) {
    float distanciaCm = i + 1;  // 1, 2, 3, 4, 5, 6, 7, 8 cm
    
    // Filtrar lecturas muy bajas (ruido)
    if (lecturas[i] > 10) {
      
      // Convertir lectura ADC (0-1023) a campo magnético en Tesla
      // Ajusta este mapeo según tu sensor específico
      float campoGauss = map(lecturas[i], 0, 1023, 0, 100);  // 0-100 Gauss
      float B = campoGauss / 10000.0;  // Convertir a Tesla
      
      // Convertir distancia a metros
      float r = distanciaCm / 100.0;
      
      // Calcular momento magnético: m = B × r³ × (2π/μ₀)
      float momento = B * pow(r, 3) * (2 * PI / MU0);
      
      sumaMomentos += momento;
      puntosValidos++;
    }
  }
  
  // Retornar promedio (o 0 si no hay datos válidos)
  return puntosValidos > 0 ? sumaMomentos / puntosValidos : 0;
}

// Función recibe momento magnético y distancia, retorna campo magnético
float calcularCampoMagnetico(float momentoMagnetico, float distanciaCm) {
  const float MU0 = 4 * PI * 1e-7;  // Permeabilidad magnética del vacío
  
  // Convertir distancia de cm a metros
  float r = distanciaCm / 100.0;
  
  // Fórmula del dipolo magnético: B = (μ₀/4π) × (2m/r³)
  float B = (MU0 / (4 * PI)) * (2 * momentoMagnetico / pow(r, 3));
  
  // Convertir de Tesla a Gauss
  float campoGauss = B * 10000.0;
  
  return campoGauss;  // Retorna en Gauss
}

// Función que recibe lectura bruta del sensor y distancia, retorna campo magnético
float lecturaACampoMagnetico(int lecturaBruta, float distanciaCm, float factorCalibracion = 1.0) {
  // Convertir con factor de calibración
  float campoGauss = (lecturaBruta * 100.0 / 1023.0) * factorCalibracion;
  
  return campoGauss;
}


void setup() {
  Serial.begin(9600);
  pinMode(A0, INPUT);
  // Inicializar pantalla
  pinMode(12, OUTPUT);
  digitalWrite(12, LOW);
  display.begin();
  display.setContrast(60);
  display.clearDisplay();
  display.setRotation(2);
  display.display();
  delay(1000);

  IrReceiver.begin(52, DISABLE_LED_FEEDBACK);
  
  Serial.println("Sistema listo");
}

void print(String in) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(BLACK);
  display.setCursor(10, 20);
  display.println(in);
  display.display();
}

void optionText(int pointOption, String text){
  int alturaY = (pointOption * 8) + (pointOption + 1) * (pointOption==0?2:3);
  display.setCursor(2, alturaY);
  display.println(text);
}

String processIRCommand() {
  String comando = "";
  if (IrReceiver.decode()) {
    // Filtrar señales inválidas
    if (IrReceiver.decodedIRData.command != 0x0 && 
        IrReceiver.decodedIRData.protocol != UNKNOWN && 
        IrReceiver.decodedIRData.numberOfBits > 20) {

      switch (IrReceiver.decodedIRData.command) {
        case 0x45:
          comando = "CH-";
          break;
        case 0x46:
          comando = "CH";
          break;
        case 0x47:
          comando = "CH+";
          break;
        case 0x44:
          comando = "<";
          break;
        case 0x40:
          comando = ">";
          break;
        case 0x43:
          comando = "play/pause";
          break;
        case 0x7:
          comando = "-";
          break;
        case 0x15:
          comando = "+";
          break;
        case 0x9:
          comando = "EQ";
          break;
        case 0x16:
          comando = "0";
          break;
        case 0x19:
          comando = "100+";
          break;
        case 0xD:
          comando = "200+";
          break;
        case 0xC:
          comando = "1";
          break;
        case 0x18:
          comando = "2";
          break;
        case 0x5E:
          comando = "3";
          break;
        case 0x8:
          comando = "4";
          break;
        case 0x1C:
          comando = "5";
          break;
        case 0x5A:
          comando = "6";
          break;
        case 0x42:
          comando = "7";
          break;
        case 0x52:
          comando = "8";
          break;
        case 0x4A:
          comando = "9";
          break;
        default:
          Serial.print("Comando desconocido: 0x");
          Serial.println(IrReceiver.decodedIRData.command, HEX);
          break;
      }
      
    }
    // IMPORTANTE: resume() debe estar DENTRO del if (IrReceiver.decode())
    IrReceiver.resume();  
  }
  return comando;
}

void dibujarPlanoConMarcas(int X, int Y) {
  int centroX = X;//42;
  int centroY = Y;//24;
  int longitudMarca = 1;
  int separacion = 10;  // Separación entre marcas
  
  // Dibujar ejes principales
  display.drawLine(centroX, 0, centroX, 47, BLACK);
  display.drawLine(0, centroY, 83, centroY, BLACK);
  
  // Marcas en el eje X
  for (int x = 0; x <= 83; x += separacion) {
    display.drawLine(x, centroY - longitudMarca, x, centroY + longitudMarca, BLACK);
  }
  
  // Marcas en el eje Y
  for (int y = 0; y <= 47; y += separacion) {
    display.drawLine(centroX - longitudMarca, y, centroX + longitudMarca, y, BLACK);
  }
  
  // Flechas
  display.drawLine(centroX, 0, centroX - 2, 3, BLACK);
  display.drawLine(centroX, 0, centroX + 2, 3, BLACK);
  display.drawLine(83, centroY, 80, centroY - 2, BLACK);
  display.drawLine(83, centroY, 80, centroY + 2, BLACK);
  
  display.display();
}

bool normalizeLoop = true;

//----------------------------------------------------------------------------------
bool useSelector = true;
int selectorMenu = 0;

bool cacheUseSelector = false;
int cacheSelector = -1;
void selector(){
  if (!useSelector) {
    if (cacheUseSelector == useSelector) return;
    cacheUseSelector = useSelector;
    for (int i=0; i<=4; i++) display.drawRect(0, (i * 11), 84, 12, WHITE); 
    display.display();
    return;
  }

  if (selectorMenu > 3) selectorMenu = 0;
  if (selectorMenu < 0) selectorMenu = 3;
  if (cacheSelector ==  selectorMenu) return;
  cacheSelector = selectorMenu;
  for (int i=0; i<=4; i++) display.drawRect(0, (i * 11), 84, 12, WHITE); 
  int altSelector = selectorMenu * 11; 
  //     .drawRect(x, y, ancho, alto, color);
  display.drawRect(0, altSelector, 84, 12, BLACK);

  display.display();
}

//----------------------------------------------------------------------------------

void selectManager(String comando){
  if (useSelector){
    if (comando == "+"){
      selectorMenu++;
    }else if (comando == "CH"){
      selectorMenu--;
    }
  }
}


///////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////// HEAD ////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////

//--------------------------------------------------------------------------------
//---------------------------- Variables ne navegacion ---------------------------
//--------------------------------------------------------------------------------

//------ SELECTOR MENU PRINCIPAL ----------------------------------------------------------------------------
bool UseMenuPrincipal = true;

//------ SELECTOR MENU Muestreo ----------------------------------------------------------------------------
bool UseMenuMuestreo = false;
int menuMuestreo_matiz[8] = {0, 0, 0, 0, 0, 0, 0, 0};

//------ MENU Comparacion ----------------------------------------------------------------------------
bool UseMenuComparacion = false;


//--------------------------------------------------------------------------------
//---------------------------- Variables ne navegacion ---------------------------
//--------------------------------------------------------------------------------

///////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////// HEAD ////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////




//------ MENU PRINCIPAL ----------------------------------------------------------------------------
bool cacheUseMenuPrincipal = false;
bool loopMenuPrincipal = false;

void menuPrincipalSelector(String comando){
  if(comando == ">" && selectorMenu == 0){
    UseMenuPrincipal = false;
    UseMenuMuestreo = true;
    return;
  }
  if(comando == ">" && selectorMenu == 1){
    UseMenuPrincipal = false;
    UseMenuComparacion = true;
    return;
  }
}

void menuPrincipal_Setup(String comando){
  normalizeLoop = true;
  useSelector = true;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(BLACK);
  optionText(0, "Muestreo");
  optionText(1, "Comparacion");
  optionText(2, "Lectura");
  optionText(3, "Formulario");
  display.display();
}

void menuPrincipal_Loop(String comando){
  if(!UseMenuPrincipal) return;
  menuPrincipalSelector(comando);
}

void menuPrincipal(String comando){
  if(loopMenuPrincipal) menuPrincipal_Loop(comando);
  if (cacheUseMenuPrincipal == UseMenuPrincipal) return;
  cacheUseMenuPrincipal = UseMenuPrincipal;
  if (!UseMenuPrincipal) {loopMenuPrincipal = false; return;}
  loopMenuPrincipal = true;
  menuPrincipal_Setup(comando);
}
//------ MENU PRINCIPAL ----------------------------------------------------------------------------


//------ MENU Muestreo ----------------------------------------------------------------------------
bool cacheUseMenuMuestreo = false;
bool loopMenuMuestreo = false;
// int menuMuestreo_matiz[8] = {0, 0, 0, 0, 0, 0, 0, 0}; => movido al head
void menuMuestreo_Setup(String comando){
  normalizeLoop = true;
  useSelector = false;
  display.clearDisplay();
  dibujarPlanoConMarcas(5, 42);
  display.display();
}

int menuMuestreo_selectX = 1;

int menuMuestreo_delay1 = 0;
bool menuMuestreo_modeRecord = false;
bool menuMuestreo_modeDrawLines = false;
void menuMuestreo_Loop(String comando){
  if(!UseMenuMuestreo) return;
  int valorSensor = analogRead(A0);  // 0-800
  int altura = map(valorSensor, 0, 800, 0, 48) - 10;

  if(comando == "CH-"){
    UseMenuMuestreo = false;
    UseMenuPrincipal = true;
    menuMuestreo_delay1=0;
    selectorMenu = 0;
  }
  
  if(comando == "<") menuMuestreo_selectX--;
  if(comando == "play/pause") menuMuestreo_selectX++;
  if(comando == ">") menuMuestreo_matiz[menuMuestreo_selectX - 1] = altura;
  if(comando == "CH+") menuMuestreo_modeRecord = !menuMuestreo_modeRecord;
  if(comando == "CH") menuMuestreo_modeDrawLines = !menuMuestreo_modeDrawLines;
  if(menuMuestreo_selectX > 8) menuMuestreo_selectX=1;
  if(menuMuestreo_selectX < 1) menuMuestreo_selectX=8;
  if(menuMuestreo_modeRecord) menuMuestreo_matiz[menuMuestreo_selectX - 1] = altura;

  if (menuMuestreo_delay1 == 2){
    menuMuestreo_delay1 = 0;
    //display.fillRect(x, y, ancho, alto, color);
    display.fillRect(7, 0, 80, 42, WHITE);
    
    int desplazamientoX = menuMuestreo_selectX * 10;
    display.drawLine(desplazamientoX, 0, desplazamientoX, 40, BLACK);
    
        
    for (int x = 0; x < 8; x++) {
      int alturaPunto = menuMuestreo_matiz[x];
      int x1 =  (x + 1) * 10;
      int y1 = alturaPunto;
      display.fillCircle(x1, y1, 2, BLACK);
      if ( x > 0 && menuMuestreo_modeDrawLines) {
        int alturaPunto_A = menuMuestreo_matiz[x-1];
        int x1_A =  x * 10;
        int y1_A = alturaPunto_A;
        display.drawLine(x1_A, y1_A, x1, y1, BLACK);
      }    
    }

    // Texto inticador de valor
    display.fillRect(54, 4, 30, 8, WHITE);
    display.setCursor(55, 5);
    display.print(valorSensor);
        
    // Linea indicadora de altura
    display.fillRect(0, 0, 4, 48, WHITE);
    display.drawLine(0, altura, 3, altura, BLACK);    
    
    display.display();
  }else{
    menuMuestreo_delay1++;
  }
}

void menuMuestreo(String comando){
  if(loopMenuMuestreo) menuMuestreo_Loop(comando);
  if (cacheUseMenuMuestreo == UseMenuMuestreo) return;
  cacheUseMenuMuestreo = UseMenuMuestreo;
  if (!UseMenuMuestreo) {loopMenuMuestreo=false; return;}
  menuMuestreo_Setup(comando);
  loopMenuMuestreo = true;
}
//------ MENU Muestreo ----------------------------------------------------------------------------


//------ MENU Comparacion ----------------------------------------------------------------------------

// obtenerMomentoMagnetico(int lecturas[8])
// calcularCampoMagnetico(float momentoMagnetico, float distanciaCm)
// lecturaACampoMagnetico(int lecturaBruta, float distanciaCm, float factorCalibracion = 1.0)
// int altura = map(valorSensor, 0, 800, 0, 48) - 10;

bool cacheMenuComparacion = false;
bool loopMenuComparacion = false;
int MenuComparacion_ajuste = 1;
int MenuComparacion_ajuste_cache = -1;

int MenuComparacion_ajusteLectura = 1;
int MenuComparacion_ajusteLectura_cache = -1;

int MenuComparacion_ajusteModoView = 1;
int MenuComparacion_ajusteModoView_cache = -1;

void MenuComparacion_modulo(){
  display.clearDisplay();
  dibujarPlanoConMarcas(5, 42);

  float MomentoMagnetico = obtenerMomentoMagnetico(menuMuestreo_matiz);

  int cachedY = 0;
  int cachedX = 0;
  for (int x = 0; x < 8; x++) {
    int x1 =  (x + 1) * 10;
    int y1 = round(calcularCampoMagnetico(MomentoMagnetico, x) / MenuComparacion_ajuste);
    display.drawPixel(x1, y1, BLACK);
    if ( x > 0 && (MenuComparacion_ajusteModoView==2 || MenuComparacion_ajusteModoView==1)) display.drawLine(cachedX, cachedY, x1, y1, BLACK);
    cachedX = x1;
    cachedY = y1;
  }

  cachedY = 0;
  cachedX = 0;
  for (int x = 0; x < 8; x++) {
    int x1 = (x + 1) * 10;
    int y1 = lecturaACampoMagnetico((menuMuestreo_matiz[x] * MenuComparacion_ajusteLectura), x);
    display.fillCircle(x1, y1, 2, BLACK);
    if ( x > 0 && (MenuComparacion_ajusteModoView==3 || MenuComparacion_ajusteModoView==1)) display.drawLine(cachedX, cachedY, x1, y1, BLACK);
    cachedX = x1;
    cachedY = y1;
  }

  display.display();
}

void menuComparacion_Setup(String comando){
  normalizeLoop = true;
  useSelector = false;
  MenuComparacion_modulo();
}

void menuComparacion_Loop(String comando){
  if(!UseMenuComparacion) return;
  if(comando == "CH-"){
    UseMenuComparacion = false;
    UseMenuPrincipal = true;
    selectorMenu = 1;
  }

  if(comando == "-") MenuComparacion_ajuste++;
  if(comando == "+") MenuComparacion_ajuste--;
  if(MenuComparacion_ajuste < 1 ) MenuComparacion_ajuste=1;
  if(MenuComparacion_ajuste_cache !=MenuComparacion_ajuste ) { MenuComparacion_ajuste_cache = MenuComparacion_ajuste; MenuComparacion_modulo(); }

  if(comando == ">") MenuComparacion_ajusteLectura++;
  if(comando == "<") MenuComparacion_ajusteLectura--;
  if(MenuComparacion_ajusteLectura < 1 ) MenuComparacion_ajusteLectura=1;
  if(MenuComparacion_ajusteLectura_cache !=MenuComparacion_ajusteLectura ) { MenuComparacion_ajusteLectura_cache = MenuComparacion_ajusteLectura; MenuComparacion_modulo(); }

  if(comando == "EQ") MenuComparacion_ajusteModoView++;
  if(MenuComparacion_ajusteModoView >3 ) MenuComparacion_ajusteModoView=1;
  if(MenuComparacion_ajusteModoView_cache !=MenuComparacion_ajusteModoView ) { MenuComparacion_ajusteModoView_cache = MenuComparacion_ajusteModoView; MenuComparacion_modulo(); }

}

void menuComparacion(String comando){
  if(loopMenuComparacion) menuComparacion_Loop(comando);
  if (cacheMenuComparacion == UseMenuComparacion) return;
  cacheMenuComparacion = UseMenuComparacion;
  if (!UseMenuComparacion) {loopMenuComparacion = false; return;}
  loopMenuComparacion = true;
  menuComparacion_Setup(comando);
}

//------ MENU Comparacion ----------------------------------------------------------------------------



void loop() {
  String comando = processIRCommand();
  if(UseMenuPrincipal) menuPrincipal(comando);
  if(UseMenuMuestreo) menuMuestreo(comando);
  if(UseMenuComparacion) menuComparacion(comando);
  if (comando != "") selectManager(comando);
  if (normalizeLoop) delay(100); // Pequeño delay para estabilidad
  selector();
}