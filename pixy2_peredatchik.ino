//
// begin license header
//
// This file is part of Pixy CMUcam5 or "Pixy" for short
//
// All Pixy source code is provided under the terms of the
// GNU General Public License v2 (http://www.gnu.org/licenses/gpl-2.0.html).
// Those wishing to use Pixy source code, software and/or
// technologies under different licensing terms should contact us at
// cmucam@cs.cmu.edu. Such licensing terms are available for
// all portions of the Pixy codebase presented here.
//
// end license header
//
// This sketch is a good place to start if you're just getting started with 
// Pixy and Arduino.  This program simply prints the detected object blocks 
// (including color codes) through the serial console.  It uses the Arduino's 
// ICSP SPI port.  For more information go here:
//
// https://docs.pixycam.com/wiki/doku.php?id=wiki:v2:hooking_up_pixy_to_a_microcontroller_-28like_an_arduino-29
//

// Uncomment one of these to enable another type of serial interface
#define I2C
//#define UART
//#define SPI_SS
   
#ifdef I2C

#include <Pixy2I2C.h>
Pixy2I2C pixy;

#else 
#ifdef UART

#include <Pixy2UART.h>
Pixy2UART pixy;

#else 
#ifdef SPI_SS

#include <Pixy2SPI_SS.h>
Pixy2SPI_SS pixy;

#else

#include <Pixy2.h>
Pixy2 pixy;

#endif
#endif
#endif
#include <nRF24L01.h>                 // Подключаем файл настроек из библиотеки RF24.
#include <RF24.h>                     // Подключаем библиотеку для работы с nRF24L01+.
RF24     radio(7, 10);                // Создаём объект radio для работы с библиотекой RF24, указывая номера выводов модуля (CE, SS).       

float      myData[8];
float    enemyData[7];
const uint64_t receiverPipe = 0xF0F0F0F0E2LL; // Адрес трубы 0 приемника
int ledPin = 6;   // Цифровой пин со светодиодом

void setup()
{
  pinMode(ledPin, OUTPUT);
  Serial.begin(115200);
  Serial.print("Starting...\n");
  
  pixy.init();
  radio.begin           ();                                  // Инициируем работу модуля nRF24L01+.
  radio.setChannel      (121);                                // Указываем канал передачи данных (от 0 до 125), 27 - значит передача данных осуществляется на частоте 2,427 ГГц.
  radio.setDataRate     (RF24_1MBPS);                        // Указываем скорость передачи данных (RF24_250KBPS, RF24_1MBPS, RF24_2MBPS), RF24_1MBPS - 1Мбит/сек.
  radio.setPALevel      (RF24_PA_MAX);// Указываем уровень усиления передатчика (RF24_PA_MIN=-18dBm, RF24_PA_LOW=-12dBm, RF24_PA_HIGH=-6dBm, RF24_PA_MAX=0dBm).
  radio.enableAckPayload();
  radio.openWritingPipe (receiverPipe);
  radio.stopListening(); // Переключаемся в режим передачи       
}

void loop()
{ 
  int i; 
  digitalWrite(ledPin, HIGH);
  // grab blocks!
  pixy.ccc.getBlocks();
  
  // If there are detect blocks, print them!
  if (pixy.ccc.numBlocks)
  {
    /*
    Serial.print("Detected ");
    Serial.print(pixy.ccc.numBlocks);
    Serial.println(" objects:");
    */
    for (int i = 0; i < pixy.ccc.numBlocks; i++)
    {
      // Краткий вывод только координат
      if (pixy.ccc.blocks[i].m_signature == 2)
      {
        /*
        Serial.print("  Object ");
        Serial.print(i);
        Serial.print(": X=");
        Serial.print(pixy.ccc.blocks[i].m_x);
        myData[4] = pixy.ccc.blocks[i].m_x;
        Serial.print(", Y=");
        Serial.println(pixy.ccc.blocks[i].m_y);
        myData[5] = pixy.ccc.blocks[i].m_y;
        Serial.print(", RED SIGNATURE = ");
        Serial.println(pixy.ccc.blocks[i].m_signature);
        myData[6] = pixy.ccc.blocks[i].m_signature;
        */
        int x_radio = pixy.ccc.blocks[i].m_x;
        x_radio = constrain(x_radio, 25, 255);
        Serial.print(x_radio);
        myData[4] = x_radio;
        Serial.print(",");
        int y_radio = pixy.ccc.blocks[i].m_y;
        y_radio = 170 - y_radio;
        y_radio = constrain(y_radio, 25, 255);
        Serial.print(y_radio);
        myData[5] = y_radio;
        Serial.println();
        //0-3 заняты, тут 4, 5
      }
    }
    Serial.println();
  }
  radio.write(&myData, sizeof(myData));           
    if( radio.isAckPayloadAvailable() ){          
        radio.read(&enemyData, sizeof(enemyData));
        //x=enemyData[0]; //не нужно ли поменять на [1]?
        //y=enemyData[1]; //[2]?
        //z=enemyData[2]; //[3]?
    }
}  
