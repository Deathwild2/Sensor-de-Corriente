  /*
 * PROTECCIÓN PARA RELÉ CON 2N2222
 * Lógica: HIGH = ENCENDIDO, LOW = APAGADO (Protección)
 */

// --- AJUSTES ---
const int PIN_SALIDA_ARDUINO = 7; 

// Umbral: Calcula esto según tu sensor
// Ejemplo: 3A con sensor de 5A (185mV/A) -> ~111 pasos de diferencia desde 512
// Umbral Superior: 512 + 111 = 623
// Umbral Inferior: 512 - 111 = 401
volatile int umbralSuperior = 588; 
volatile int umbralInferior = 436;

volatile bool proteccionActivada = false;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_SALIDA_ARDUINO, OUTPUT);
  
  // --- INICIO: ENCENDEMOS EL SISTEMA ---
  // Como tu lógica es "1 para encender", aquí ponemos HIGH.
  digitalWrite(PIN_SALIDA_ARDUINO, HIGH); 

  // --- CONFIGURACIÓN DE INTERRUPCIONES (ADC Free Running) ---
  cli(); 
  ADMUX = B01000000;      // AVCC y Pin A0
  ADCSRA = B10101101;     // Habilitar ADC, Auto Trigger, Interrupción, Prescaler 32
  ADCSRB = 0;             // Modo Free Running
  bitSet(ADCSRA, ADSC);   // Iniciar conversión
  sei();
  
  Serial.println("SISTEMA ENCENDIDO Y VIGILANDO...");
}

void loop() {
  if (proteccionActivada) {
    // Si entramos aquí, la interrupción ya apagó el pin 7.
    // Solo mostramos el mensaje.
    Serial.println("!!! CORTE DE EMERGENCIA !!!");
    Serial.println("Reinicia el Arduino para volver a encender.");
    delay(2000); 
    while(1); // Bloqueo total
  }
}

// --- INTERRUPCIÓN DE ALTA VELOCIDAD ---
ISR(ADC_vect) {
  int low  = ADCL;
  int high = ADCH;
  int lectura = (high << 8) | low;

  if (lectura > umbralSuperior || lectura < umbralInferior) {
    
    // --- CORRECCIÓN CRÍTICA PARA TU 2N2222 ---
    // Necesitamos un "0" (LOW) para apagar el transistor.
    // Usamos lógica binaria para poner el bit 7 a 0.
    
    PORTD &= ~(1 << 7); // Esto pone el PIN 7 en LOW en nanosegundos
    
    // Desactivamos el ADC para detener las mediciones
    bitClear(ADCSRA, ADEN);                                                          
    proteccionActivada = true;
  }
}
