#include <LiquidCrystal.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

//  PINOS 
const int PINO_BOTAO_PE   = 24;  // push button do pé
const int PINO_BUZZER     = 22;  // buzzer (tiro de partida)
const int PINO_LED_PRONTO = 23;  // LED
const int PINO_KEYPAD     = A0;  // botões do shield (leitura analógica)

//  FAIXA DO BOTÃO SELECT 
const int SELECT_MIN = 600;
const int SELECT_MAX = 850;

//  CONFIGURAÇÕES DO TESTE 
const unsigned long FALSA_LARGADA_MS = 100;
const unsigned long ATRASO_MIN_MS    = 500;
const unsigned long ATRASO_MAX_MS    = 1000;
const unsigned long TIMEOUT_MS       = 5000;
const unsigned long DEBOUNCE_MS      = 15;

//  VARIÁVEIS DE CONTROLE 
unsigned long tempoEstimulo = 0;

//  TELAS 
void telaInicial() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Sistema pronto");
  lcd.setCursor(0, 1);
  lcd.print("Juiz: SELECT");
}

void telaAguardandoAtleta() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Aperte o");
  lcd.setCursor(0, 1);
  lcd.print("Botao");
}

void telaNaSuaMarca() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("NA SUA MARCA...");
}

void telaTimeout() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("TEMPO ESGOTADO");
  lcd.setCursor(0, 1);
  lcd.print("Sem reacao");
}

void telaResultado(unsigned long tempoMs, bool falsaLargada) {
  char buf[17];
  snprintf(buf, sizeof(buf), "Reacao: %lu ms", tempoMs);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(buf);
  lcd.setCursor(0, 1);
  lcd.print(falsaLargada ? "LARGADA FALSA!" : "VALIDO");
}

//  LEITURA DO SELECT 
bool selectPressionado() {
  int v = analogRead(PINO_KEYPAD);
  return (v >= SELECT_MIN && v <= SELECT_MAX);
}

// Debounce do SELECT: confirma, espera soltar e retorna true uma única vez
bool lerSelectComDebounce() {
  if (selectPressionado()) {
    delay(DEBOUNCE_MS);
    if (selectPressionado()) {
      while (selectPressionado()) { }  // espera soltar
      delay(DEBOUNCE_MS);
      return true;
    }
  }
  return false;
}

//  SETUP 
void setup() {
  Serial.begin(9600);

  // INPUT_PULLUP: pino fica HIGH com o botão solto e LOW quando pressionado
  pinMode(PINO_BOTAO_PE, INPUT_PULLUP);
  pinMode(PINO_BUZZER, OUTPUT);
  pinMode(PINO_LED_PRONTO, OUTPUT);

  // A0 é usado pelos botões do shield, então a semente vem do A1 (flutuando)
  randomSeed(analogRead(A1));

  lcd.begin(16, 2);
  telaInicial();

  Serial.println("Sistema pronto. Aperte SELECT para iniciar um teste.");
}

//  LOOP 
void loop() {
  if (lerSelectComDebounce()) {
    iniciarTeste();
  }
}

//  TESTE 
void iniciarTeste() {
  Serial.println("\n--- NOVO TESTE ---");
  Serial.println("Aguardando atleta apoiar o pe no botao...");
  digitalWrite(PINO_LED_PRONTO, HIGH);
  telaAguardandoAtleta();

  // Espera o pé apoiado (LOW) antes de começar
  while (digitalRead(PINO_BOTAO_PE) == HIGH) {
    // aguarda o atleta se posicionar
  }

  Serial.println("Pe apoiado. Na sua marca... pronto..");
  telaNaSuaMarca();

  // Delay aleatório antes do tiro, pra impedir antecipação
  unsigned long esperaAleatoria = random(ATRASO_MIN_MS, ATRASO_MAX_MS);
  delay(esperaAleatoria);

  //  ESTÍMULO SONORO (TIRO) 
  tone(PINO_BUZZER, 2000, 150);
  tempoEstimulo = millis();
  digitalWrite(PINO_LED_PRONTO, LOW);

  Serial.println("BANG! Cronometrando reacao...");

  unsigned long tempoLimite = millis() + TIMEOUT_MS;
  bool reagiu = false;

  // Monitora o botão até o pé sair (HIGH) ou até o timeout
  while (!reagiu && millis() < tempoLimite) {
    if (digitalRead(PINO_BOTAO_PE) == HIGH) {
      unsigned long tempoAgora = millis();
      reagiu = true;
      mostrarResultado(tempoAgora);
    }
  }

  if (!reagiu) {
    Serial.println("Tempo esgotado - nenhuma reacao detectada.");
    telaTimeout();
  }

  Serial.println("--- FIM DO TESTE ---");
}

void mostrarResultado(unsigned long tempoAgora) {
  unsigned long tempoReacaoMs = tempoAgora - tempoEstimulo;
  bool falsaLargada = (tempoReacaoMs < FALSA_LARGADA_MS);

  Serial.print("Tempo de reacao: ");
  Serial.print(tempoReacaoMs);
  Serial.print(" ms");
  Serial.println(falsaLargada ? "  -> LARGADA FALSA (reagiu em menos de 100ms)" : "  -> Valido");

  telaResultado(tempoReacaoMs, falsaLargada);
}

