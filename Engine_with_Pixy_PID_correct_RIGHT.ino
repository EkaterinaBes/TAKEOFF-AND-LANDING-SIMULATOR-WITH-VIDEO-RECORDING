#define LEFT_TURN_FACTOR 1.0      // коэффициент для левого поворота
#define RIGHT_TURN_BOOST 1.4       // усиление для правого поворота (подберите экспериментально)
#define RIGHT_REDUCE_FACTOR 0.6    // насколько замедлять правый мотор при правом повороте

// На чужом устройстве
/* ОПРЕДЕЛЕНИЕ ПОЛОЖЕНИЯ МОДУЛЯ */     //
#include <Wire.h>                      //
#include <Servo.h>
Servo left;
Servo right; 
#include <iarduino_Position_BMX055.h>  // Подключаем библиотеку iarduino_Position_BMX055 для работы с Trema-модулем IMU 9 DOF.
iarduino_Position_BMX055 sensor(BMX);  // Создаём объект sensor указывая что требуется работать со всеми датчиками модуля.
                                       // Если указать параметр BMA - то объект будет работать только с акселерометром.
                                       // Если указать параметр BMG - то объект будет работать только с гироскопом.
                                       // Если указать параметр BMM - то объект будет работать только с магнитометром.
                                      // Если указать параметр BMX - то объект будет работать со всеми датчиками сразу.

int lefteng = 3;
int righteng = 5; 
int medeng = 6; 
int height;
//int aziflag;
//int azi;
int power = 155;
int diff = 0;
int mm;
//int leftheight;
//int rightheight;
//int x0;

int echoPin = 9; //Пины пока неизвестны
int trigPin = 8;//Пины пока 
int duration, cm; 
#include <nRF24L01.h>                 // Подключаем файл настроек из библиотеки RF24.
#include <RF24.h>                     // Подключаем библиотеку для работы с nRF24L01+.
RF24     radio(7, 10);                // Создаём объект radio для работы с библиотекой RF24, указывая номера выводов модуля (CE, SS).       
float receptionData[7];
float receivingData[8];
// Адреса для разных передатчиков (отличаются последним байтом)
const uint64_t pipes[2] = { 
  0xAABBCCDD11LL,  // для наземной части 1
  0xF0F0F0F0E2LL,  // для наземной части 2
};

void setup()
{
  pinMode(trigPin, OUTPUT); // назначаем trigPin, как выход
  pinMode(echoPin, INPUT);                    
  right.attach(A0);  
  left.attach(A2);
  Serial.begin(115200);
  Serial.print("Starting...\n");
  while(!Serial){}                  // Ждём готовность Serial к передаче данных в монитор последовательного порта.
   
   sensor.begin();                   // Инициируем работу с датчиками объекта sensor.
      delay(3000);// Выполняем калибровку гироскопа после установки нового диапазона измерений или частоты обновления данных.
   //   sensor.setFastOffset(BMA);        // Выполняем калибровку магнитометра после установки нового диапазона измерений или частоты обновления данных. Функция вызывается в цикле в течении указанного времени модуль должен вращаться.
  
  radio.begin           ();                                  // Инициируем работу модуля nRF24L01+.
  radio.setChannel      (121);                                // Указываем канал передачи данных (от 0 до 125), 27 - значит передача данных осуществляется на частоте 2,427 ГГц.
  radio.setDataRate     (RF24_1MBPS);                        // Указываем скорость передачи данных (RF24_250KBPS, RF24_1MBPS, RF24_2MBPS), RF24_1MBPS - 1Мбит/сек.
  radio.setPALevel      (RF24_PA_MAX);// Указываем уровень усиления передатчика (RF24_PA_MIN=-18dBm, RF24_PA_LOW=-12dBm, RF24_PA_HIGH=-6dBm, RF24_PA_MAX=0dBm).
  radio.enableAckPayload();
  radio.openReadingPipe (0, pipes[0]);
  radio.openReadingPipe (1, pipes[1]);
  radio.startListening  ();
  radio.writeAckPayload (1, &receptionData, sizeof(receptionData) );       
}

// ручной режим
// автоматический режим
// меняем авто.режим: тангаж и вираж зависят от координат, а не 
// от заданной высоты

void loop()
{ 
  uint8_t pipeNum;
  if(radio.available(&pipeNum)){                                     // Если в буфере приёма имеются принятые данные от передатчика, то ...
     //Serial.println("Data received!"); /**/
     radio.read(&receivingData, sizeof(receivingData));
     // ================== ПИД-РЕГУЛЯТОР ДЛЯ ВЫСОТЫ =====================
     float KoP = receivingData[6]; // Предположим, индекс 6
     float KoI = receivingData[7];
     float KoD = 0.0;
      //Serial.print("KoI=");
    //Serial.println(receivingData[7]);
     sensor.read();
     int flag = receivingData[0];
     //long timer1; //только что закомментировала
     /*Serial.print("Flag");Serial.println(flag);
     Serial.println(receivingData[1]);
     Serial.println(receivingData[2]);
     Serial.println(receivingData[3]);
     
     if (pipeNum == 0) {
      // Данные от наземной части 1
      Serial.println("От наземной 1:");
    } else if (pipeNum == 1) {
      // Данные от наземной части 2  
      Serial.println("От наземной 2:");
    }
    */
   // ... (весь предыдущий код до вычисления deviation остается без изменений)
if (flag == 0){
    long timer;
    long timer2;
    right.write(0);  
    left.write(180);

    // Получаем координаты
    int x = receivingData[4];
    int y = receivingData[5];
    /*Serial.print("Y=");
    Serial.println(y);
     Serial.print("X=");
    Serial.println(x);
    */
    // Задаем целевые значения
    int x_target = 165;
    int y_target = 65;

    height = receivingData[1];
    /*leftheight = 0.9 * y;
    rightheight = 1.1 * y;
    aziflag = receivingData[2];
    azi = receivingData[3];
    */
    // ИЗМЕРЕНИЕ ВЫСОТЫ
    digitalWrite(trigPin, LOW); 
    delayMicroseconds(2); 
    digitalWrite(trigPin, HIGH); 
    delayMicroseconds(10); 
    digitalWrite(trigPin, LOW); 
    duration = pulseIn(echoPin, HIGH);
    cm = duration / 58;
    
    // Переменные для ПИД (статические, чтобы сохранять значения между вызовами)
    static float integral = 0;
    static float prevError = 0;
    static unsigned long lastPIDTime = 0;
    
    // Базовая мощность от Y (плавная кривая)
    int basePowerFromY = map(y, 25, 255, 100, 220);
    basePowerFromY = constrain(basePowerFromY, 80, 230);
    
    // Расчет ошибки высоты
    float heightError = cm - y; // Положительная ошибка = слишком высоко
    //Serial.print("heightError = ");
    //Serial.println(heightError);
    // dt для ПИД (в секундах)
    unsigned long now = millis();
    float dt = (now - lastPIDTime) / 1000.0;
     if (dt > 0.1) dt = 0.01; // Защита от слишком больших dt при первом запуске
    if (dt < 0.001) dt = 0.01; // Защита от слишком маленьких dt
    
    // ПИД-регулятор
    //int P = heightError;
    
    // Интегральная составляющая с ограничением (anti-windup)
    integral += heightError * dt;
    integral = constrain(integral, -50, 50);
    //float I = integral;
    
    // Дифференциальная составляющая
    float derivative = (heightError - prevError) / dt;
    prevError = heightError;
    
    // Выход ПИД-регулятора
    float pidOutput = KoP * heightError + KoI * integral + KoD * derivative;
    
    // Целевая мощность = базовая от Y + коррекция ПИД
    int targetPower = basePowerFromY + pidOutput;
    targetPower = constrain(targetPower, 80, 255);
    
    // Запоминаем время для следующего шага
    lastPIDTime = now;
    // ПЛАВНОЕ ИЗМЕНЕНИЕ мощности (чтобы избежать рывков)
    static int currentPower = 100;
    static unsigned long lastPowerUpdate = 0;
    
    // Плавно двигаемся к целевой мощности (не более 3 за 50мс)
    if (now - lastPowerUpdate > 50) {
        if (currentPower < targetPower) {
            currentPower = min(currentPower + 3, targetPower);
        } else if (currentPower > targetPower) {
            currentPower = max(currentPower - 3, targetPower);
        }
        lastPowerUpdate = now;
    }
     // Используем currentPower как эффективную мощность
    int effectivePower = currentPower;
    
    // Сглаживание X для устранения шумов
    static int filteredX = x_target;
    filteredX = filteredX * 0.7 + x * 0.3;
    int deviation = filteredX - x_target;

// Добавим отладку для понимания

//Serial.print("X=");
Serial.print(x);
Serial.print(",");
Serial.print(y);
Serial.print(",");
/*Serial.print(x_target);
Serial.print(", dev=");
Serial.println(deviation);
*/
// Параметры управления поворотом
int deadZone = 20;
bool hoverMode = (abs(x - x_target) <= 15 && abs(y - y_target) <= 15);

if (hoverMode) {
    analogWrite(lefteng, effectivePower);
    analogWrite(righteng, effectivePower);
    Serial.print(effectivePower);
    Serial.print(",");
    Serial.print(effectivePower);
    //Serial.println("РЕЖИМ ЗАВИСАНИЯ");
}
else {
    // Нормализация отклонения
    float deviationNormalized = 0;
    if (abs(deviation) > deadZone) {
        int maxDeviation = 90;
        deviationNormalized = (float)min(abs(deviation), maxDeviation) / maxDeviation;
        deviationNormalized = deviationNormalized * deviationNormalized;
    }
    
    int maxTurnEffect = effectivePower * 0.4;
    int turnStrength = deviationNormalized * maxTurnEffect;
    

     if (deviation < -deadZone) {
    // Поворот НАЛЕВО (провод не мешает)
    int leftPower = effectivePower - turnStrength;
    int rightPower = effectivePower + turnStrength;
    
    leftPower = constrain(leftPower, 0, 255);
    rightPower = constrain(rightPower, 0, 255);
    
    analogWrite(lefteng, leftPower);
    analogWrite(righteng, rightPower);
    Serial.print(leftPower);
    Serial.print(",");
    Serial.print(rightPower);
}
else if (deviation > deadZone) {
    // Поворот НАПРАВО (провод мешает - АСИММЕТРИЯ)
    // Левый ускоряем БОЛЬШЕ, правый замедляем МЕНЬШЕ
    float leftBoost = 1.4;   // левый ускоряется на 40% сильнее
    float rightReduce = 0.6; // правый замедляется только на 60% от стандартного
    
    int leftPower = effectivePower + turnStrength * leftBoost;
    int rightPower = effectivePower - turnStrength * rightReduce;
    
    leftPower = constrain(leftPower, 0, 255);
    rightPower = constrain(rightPower, 0, 255);
    
    analogWrite(lefteng, leftPower);
    analogWrite(righteng, rightPower);
    Serial.print(leftPower);
    Serial.print(",");
    Serial.print(rightPower);
}
else {
        analogWrite(lefteng, effectivePower);
        analogWrite(righteng, effectivePower);
        Serial.print(effectivePower);
        Serial.print(",");
        Serial.print(effectivePower);
        //Serial.println("ПРЯМО");
    }
}

  // Управление средним мотором
    int powermed = map(effectivePower, 0, 255, 1, 180);
    analogWrite(medeng, powermed);
    Serial.print(",");
    Serial.println(powermed);
    // Обновляем глобальную переменную power для совместимости
    power = effectivePower;
    /*
    // Расширенная отладка с ПИД-параметрами
    Serial.print("Y=");
    Serial.print(y); /*
    Serial.print(" baseY=");
    Serial.print(basePowerFromY);
    Serial.print(" err=");
    Serial.print(heightError);
    Serial.print(" P=");
    Serial.print(P);
    Serial.print(" I=");
    Serial.print(I);
    Serial.print(" pidOut=");
    Serial.print(pidOutput); */
    //Serial.print(" power=");
    //Serial.println(effectivePower);
 /*   Serial.print(" X=");
    Serial.print(x);
    Serial.print(" dev=");
    Serial.println(deviation);
    */
}
    
     else{
        int turn = receivingData[1];
        right.write(0+turn);  
        left.write(180-turn);
        int power = receivingData[2];
        int diff = receivingData[3];
        int powermed = map(power,0,255,1,180);
        
        float realdiff = (100 - float(abs(diff)))/100;
        if (diff < 0){
            int realpower = round(realdiff*power);
            analogWrite(righteng, realpower);
            analogWrite(lefteng, power);
            int plus = round(float(powermed)*(float(abs(diff)) / 120));    
            analogWrite(medeng,round(powermed+plus));
             }
         else if (diff > 0){
            int realpower = round(realdiff*power);
            analogWrite(lefteng, realpower);
            analogWrite(righteng, power);  
            int plus = round(float(powermed)*(float(abs(diff)) / 120));    
            analogWrite(medeng,round(powermed+plus));
              }
         else{
            analogWrite(righteng, power);
            analogWrite(lefteng, power);
            analogWrite(medeng,powermed);
          }
          
           digitalWrite(trigPin, LOW); 
         delayMicroseconds(2); 
         digitalWrite(trigPin, HIGH); 
         delayMicroseconds(10); 
         digitalWrite(trigPin, LOW); 
         duration = pulseIn(echoPin, HIGH);
         cm = duration / 58;
         
      }
     receptionData[0] = cm;
     float z_IMU = sensor.axisZ;
     float x_IMU = sensor.axisX;
     float y_IMU = sensor.axisY;
     receptionData[1] = z_IMU;
     receptionData[2] = x_IMU;
     receptionData[3] = y_IMU;
     
     //Serial.print("X = ");Serial.println(x);
     //Serial.print("Y = ");Serial.println(y);
     radio.writeAckPayload (1, &receptionData, sizeof(receptionData));
  }
}  
