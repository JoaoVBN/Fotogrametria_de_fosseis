#include <AccelStepper.h>
#include <Encoder.h>

Encoder encoder(2, 3);

// Pinos do A4988
const int dirPin = 8;
const int stepPin = 9;
const int enablePin = 10;

// Pinos de microstep
const int pinms1 = 7;
const int pinms2 = 6;
const int pinms3 = 5;

// Fator de conversão: 1 contagem do encoder = 2 micropassos de 1/16
const float microPassosPorContagem = 2.0;

AccelStepper motor(AccelStepper::DRIVER, stepPin, dirPin);

// Estrutura para armazenar o histórico (máximo de 50 medições)
const int MAX_HISTORICO = 50;
float historicoMicropassosReais[MAX_HISTORICO];
int totalMedicoes = 0;

bool aguardandoComando = true;
long passosComandados = 0;
int direcao = 1;

// Controle de tempo ajustado para 100 ms (0,1 segundo)
unsigned long tempoAnteriorSerial = 0;
const unsigned long intervaloSerial = 100; // 100 ms

unsigned long tempoAnteriorVelocidade = 0;
long posicaoAnteriorEncoder = 0;
float velocidadeCalculada = 0;

void setup() {
  pinMode(pinms1, OUTPUT);
  pinMode(pinms2, OUTPUT);
  pinMode(pinms3, OUTPUT);
  pinMode(enablePin, OUTPUT);

  // Configura 1/16 de passo
  digitalWrite(pinms1, HIGH);
  digitalWrite(pinms2, HIGH);
  digitalWrite(pinms3, HIGH);

  // Driver desligado inicialmente
  digitalWrite(enablePin, HIGH);

  // Aumentado para 115200 baud para suportar a transmissão a cada 100ms sem travar o motor
  Serial.begin(115200);

  motor.setMaxSpeed(400);
  motor.setAcceleration(200);

  encoder.write(0);

  Serial.println("=== SISTEMA PRONTO (MODO MICROPASSOS REAIS) ===");
  Serial.println("Digite os comandos no formato: micropassos,direcao");
  Serial.println("Exemplo: 3200,1");
  Serial.println("Digite 'q' para encerrar e ver a lista completa.");
  Serial.println("---------------------------------------------");
}

void loop() {
  // Mantém o motor rodando se houver passos pendentes
  motor.run();

  // Se o motor estiver em movimento, processa velocidade e posição a cada 100ms
  if (!aguardandoComando) {
    unsigned long tempoAtual = millis();

    // Atualiza o cálculo de velocidade alinhado com a amostragem de 100ms
    unsigned long deltaTempo = tempoAtual - tempoAnteriorVelocidade;
    if (deltaTempo >= intervaloSerial) {
      long posicaoAtualEncoder = encoder.read();
      long deltaPosicao = posicaoAtualEncoder - posicaoAnteriorEncoder;

      // Velocidade convertida diretamente para micropassos por segundo
      velocidadeCalculada = ((float)deltaPosicao / (float)deltaTempo) * 1000.0 * microPassosPorContagem;

      posicaoAnteriorEncoder = posicaoAtualEncoder;
      tempoAnteriorVelocidade = tempoAtual;

      // Imprime na Serial
      float posicaoMicropassos = abs(posicaoAtualEncoder) * microPassosPorContagem;

      Serial.print("Velocidade (micropassos/s): ");
      Serial.print(velocidadeCalculada);
      Serial.print(" | Posicao (1/16 micropassos): ");
      Serial.println(posicaoMicropassos);
    }
  }

  // Se estamos aguardando um novo comando via Serial
  if (aguardandoComando) {
    if (Serial.available()) {
      String entrada = Serial.readStringUntil('\n');
      entrada.trim();

      // Verifica se o usuário quis sair
      if (entrada.equalsIgnoreCase("q")) {
        encerrarEImprimirLista();
        while (true); // Trava o programa aqui para finalizar
      }

      int sep = entrada.indexOf(',');

      if (sep == -1) {
        Serial.println("Formato invalido! Use: micropassos,direcao (ex: 3200,1) ou 'q' para sair.");
        return;
      }

      passosComandados = entrada.substring(0, sep).toInt();
      direcao = entrada.substring(sep + 1).toInt();

      long movimento = (direcao == 1) ? passosComandados : -passosComandados;

      encoder.write(0);
      posicaoAnteriorEncoder = 0;
      tempoAnteriorVelocidade = millis();

      // Liga o driver do motor
      digitalWrite(enablePin, LOW);

      motor.move(movimento);
      aguardandoComando = false; // Muda o estado para executando o movimento
      
      Serial.println("Movendo...");
      
      // Reseta o temporizador da serial
      tempoAnteriorSerial = millis();
    }
  } 
  // Se o motor terminou o movimento atual
  else {
    if (motor.distanceToGo() == 0) {
      long encoderFinal = abs(encoder.read());

      // Converte as contagens brutas do encoder diretamente para micropassos reais
      float microPassosReais = encoderFinal * microPassosPorContagem;

      // Salva no histórico se houver espaço
      if (totalMedicoes < MAX_HISTORICO) {
        historicoMicropassosReais[totalMedicoes] = microPassosReais;
        totalMedicoes++;
      } else {
        Serial.println("Aviso: Limite do historico atingido!");
      }

      Serial.println("Digite o proximo (ou 'q' para encerrar):");

      // Desliga o driver para economizar energia entre os testes
      digitalWrite(enablePin, HIGH);

      aguardandoComando = true; // Libera para receber o próximo comando
    }
  }
}

void encerrarEImprimirLista() {
  // Garante que o motor pare e o driver desligue
  motor.stop();
  digitalWrite(enablePin, HIGH);

  Serial.println("\n");
  Serial.println("=============================================");
  Serial.println("           FIM DO PROGRAMA - RELATORIO         ");
  Serial.println("=============================================");
  
  if (totalMedicoes == 0) {
    Serial.println("Nenhum dado foi registrado.");
  } else {
    Serial.print("Total de medicoes realizadas: ");
    Serial.println(totalMedicoes);
    Serial.println("Lista de micropassos reais calculados pelo encoder:");
    
    for (int i = 0; i < totalMedicoes; i++) {
      Serial.print("  [");
      Serial.print(i + 1);
      Serial.print("] -> ");
      Serial.print(historicoMicropassosReais[i]);
      Serial.println(" micropassos");
    }
  }
  
  Serial.println("=============================================");
  Serial.println("Programa encerrado. Reinicie o Arduino para novo ciclo.");
}