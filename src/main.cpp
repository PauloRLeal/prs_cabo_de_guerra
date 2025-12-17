#include <Wire.h>
#include <MPU6050.h>
#include <Arduino.h>

// =======================
// PINOS DOS MOTORES
// =======================
#define ENA 14
#define IN1 27
#define IN2 26
#define IN3 25
#define IN4 33
#define ENB 32

#define VELOCIDADE_BASE 200
#define VELOCIDADE_MAXIMA 255

// Ajuste proporcional
#define MARGEM_GIRO 100
#define GZ_MAX 500       // Valor máximo esperado para gyro (CALIBRAR)
#define AJUSTE_MAXIMO 120 // Quanto pode reduzir/aumentar nos motores (CALIBRAR)

// =======================
// MPU6050
// =======================
MPU6050 mpu(0x68);
int16_t ax, ay, az;
int16_t gx, gy, gz;
#define MPU_SDA 15
#define MPU_SCL 13

// =======================
// FUNÇÕES MOTOR
// =======================
void aplicarVelocidade(int velEsq, int velDir) {
  velEsq = constrain(velEsq, 0, VELOCIDADE_MAXIMA);
  velDir = constrain(velDir, 0, VELOCIDADE_MAXIMA);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, velEsq);
  analogWrite(ENB, velDir);
}

// =======================
// TAREFA MPU
// =======================
void taskMPU(void *pvParameters) {
  while (1) {
    mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);
    Serial.print(" GZ: "); Serial.println(gz);
    vTaskDelay(50 / portTICK_PERIOD_MS);
  }
}

// =======================
// TAREFA MOTOR
// =======================
void taskMotor(void *pvParameters) {
  while (1) {
    int velEsq = VELOCIDADE_BASE;
    int velDir = VELOCIDADE_BASE;

    // Dentro da margem → segue reto
    if (abs(gz) <= MARGEM_GIRO) {
      aplicarVelocidade(velEsq, velDir);
    } 
    else {
      // Calcula ajuste proporcional
      int ajuste = map(abs(gz), MARGEM_GIRO, GZ_MAX, 0, AJUSTE_MAXIMO);
      ajuste = constrain(ajuste, 0, AJUSTE_MAXIMO);

      if (gz > 0) {
        // Girando para a direita → corrige para direita
        velEsq = VELOCIDADE_BASE - ajuste;
        velDir = VELOCIDADE_BASE + ajuste;
      } else {
        // Girando para a esquerda → corrige para esquerda
        velEsq = VELOCIDADE_BASE + ajuste;
        velDir = VELOCIDADE_BASE - ajuste;
      }

      aplicarVelocidade(velEsq, velDir);
    }

    vTaskDelay(50 / portTICK_PERIOD_MS);
  }
}

// =======================
// SETUP
// =======================
void setup() {
  Serial.begin(115200);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  Wire.begin(MPU_SDA, MPU_SCL);
  mpu.initialize();

  if (!mpu.testConnection()) {
    Serial.println("ERRO MPU!");
    while (1);
  }

  // Cria tarefas
  xTaskCreate(taskMPU, "TaskMPU", 2048, NULL, 2, NULL);
  xTaskCreate(taskMotor, "TaskMotor", 2048, NULL, 1, NULL);
}

void loop() {
  // FreeRTOS cuida de tudo
}
