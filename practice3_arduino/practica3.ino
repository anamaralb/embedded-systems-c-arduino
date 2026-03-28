#include <LiquidCrystal.h>
#include "DHT.h"
#include <Thread.h>
#include <StaticThreadController.h>
#include <ThreadController.h>
#include <TimerOne.h>
#include <avr/wdt.h>

LiquidCrystal lcd_1(12, 9, 10, 5, 4, 3);
const int PIN_LED1 = A2;
const int PIN_LED2 = 11;
const int pinJoyX = A0;
const int pinJoyY = A1;
const int pinJoyButton = 6;
const int pinButton = 2;

const int pinTrig = 13;
const int pinEcho = 8;

ThreadController controller = ThreadController();
Thread myThread = Thread();

#define DHTPIN 7
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

byte euro[] = {

  B00000,

  B01111,

  B10000,

  B10000,

  B01100,

  B10000,

  B10000,

  B01111,

};


byte temp[] = {

  B01000,

  B10100,

  B01000,

  B00000,

  B00000,

  B00000,

  B00000,

  B00000,

};

volatile int var = 1;
volatile int admin_var = 1;
int counter = 0;
long distance = 0;

volatile bool adminMode = false;
volatile bool serviceMode = true;

String productsMenu[] = {
  "Cafe Solo",
  "Cafe Cortado",
  "Cafe Doble",
  "Cafe Premium",
  "Chocolate"
};

String arrayAdminMenu[] = {
  "Ver temperatura",
  "Ver distancia sensor",
  "Ver contador",
  "Modificar precios",
};

float pricesMenu[] = { 1, 1.10, 1.25, 1.50, 2.00 };

int opcion = 0;
int adminOpcion = 0;
int precio_nuevo = 0;
int drinkChange = 0;
unsigned long init_time = 0;

volatile unsigned long pressing_time = 0;

bool pulsado = false;

int currentProductIndex = 0;
bool updatingPrice = false;
float firstPrice = 0.0;

void button_pressed() {
  // Enable interruptions
  interrupts();

  // Enable the watchdog (8sec)
  wdt_enable(WDTO_8S);

  // If the button is not pressed
  if (digitalRead(pinButton) == HIGH) {
    wdt_disable();

    // Stops the timer
    Timer1.stop();

    // Depending on the time and where were you before entering the interruption does a thing or an other
    if (pressing_time >= 2 && pressing_time <= 3) {
      // Reset pressed_time
      pressing_time = 0;
      Serial.println("Botón pulsado entre 2 y 3 segundos");
      if (serviceMode == true) {
        lcd_1.clear();
        var = 1;
      }
    } else if (pressing_time >= 5) {
      // Reset pressed_time
      pressing_time = 0;
      Serial.println("Botón pulsado más de 5 segundos");
      if (adminMode == false) {
        serviceMode = false;
        adminMode = true;
        lcd_1.clear();
        admin_var = 1;

      } else if (adminMode == true) {
        analogWrite(PIN_LED2, 0);
        digitalWrite(PIN_LED1, LOW);
        adminMode = false;
        serviceMode = true;
        lcd_1.clear();
        var = 1;
      }
    }
    // Reset pressed_time
    pressing_time = 0;

  } else {
    // Enable interruptions
    interrupts();

    // Enable watchdog(8s)
    wdt_enable(WDTO_8S);

    // Start the timer
    Timer1.start();
  }
}

void timerCallback() {
  noInterrupts();
  pressing_time++;
}

void callback_thread1() {
  digitalWrite(pinTrig, HIGH);
  delayMicroseconds(10);
  digitalWrite(pinTrig, LOW);

  long tiempo = pulseIn(pinEcho, HIGH);
  distance = tiempo / 59;

  delay(100);
}

void setup() {

  Timer1.initialize(1000000);             // Initialize Timer1 with an interrupt every second (in microseconds)
  Timer1.attachInterrupt(timerCallback);  // Associate the callback function with Timer1

  myThread.enabled = true;
  myThread.setInterval(2000);
  myThread.onRun(callback_thread1);
  controller.add(&myThread);

  lcd_1.createChar(0, euro);
  lcd_1.createChar(1, temp);
  Serial.begin(9600);
  pinMode(pinTrig, OUTPUT);
  pinMode(pinEcho, INPUT);

  pinMode(pinButton, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(pinButton), button_pressed, CHANGE);

  dht.begin();

  lcd_1.begin(16, 2);  // Set up the number of columns and rows on the LCD.

  // Print a message to the LCD.
  lcd_1.print("CARGANDO ...");

  pinMode(PIN_LED1, OUTPUT);
  pinMode(pinJoyButton, INPUT_PULLUP);

  for (int i = 0; i < 3; i++) {
    digitalWrite(PIN_LED1, HIGH);
    delay(1000);
    digitalWrite(PIN_LED1, LOW);
    delay(1000);
  }

  lcd_1.clear();
  lcd_1.print("Servicio");
  delay(1000);
  wdt_enable(WDTO_8S);
}

void loop() {
  wdt_reset();

  controller.run();

  int Xvalue = 0;
  int Yvalue = 0;
  bool buttonValue = HIGH;

  Yvalue = analogRead(pinJoyY);
  delay(50);
  buttonValue = digitalRead(pinJoyButton);

  Xvalue = analogRead(pinJoyX);
  // delay(100);
  
  float hum = dht.readHumidity();
  float tempC = dht.readTemperature();

  if (adminMode == false) {
    switch (var) {
      case 1:
        {
          wdt_reset();
          if (distance < 20) {
            var = 2;

          } else {
            lcd_1.clear();
            lcd_1.print("ESPERANDO");
            lcd_1.setCursor(0, 2);
            lcd_1.print("CLIENTE");
          }
        }

        break;

      case 2:
        {
          wdt_reset();
          lcd_1.clear();
          lcd_1.print("TEMP: " + String(tempC) + " ");
          lcd_1.write(byte(1));
          lcd_1.print("C");
          lcd_1.setCursor(0, 2);
          lcd_1.print("HUMEDAD: " + String(hum) + " %");
          delay(5000);

          for (int i = 0; i < 5; i++) {
            lcd_1.clear();
            lcd_1.print(productsMenu[i]);
            lcd_1.setCursor(0, 2);
            lcd_1.print(pricesMenu[i]);
            lcd_1.write(byte(0));
            delay(2000);
          }
          opcion = 0;
          var = 3;
        }

        break;

      case 3:
        {
          wdt_reset();
          if (buttonValue == LOW) {
            lcd_1.clear();
            int preparationTime = random(4000, 8000);
            for (int i = 0; i <= 255; i++) {
              analogWrite(PIN_LED2, i);  // Increase brightness of LED2 gradually
              delay(preparationTime / 255);
            }

            analogWrite(PIN_LED2, 0);  // Turn off LED2 when preparation is finished
            lcd_1.clear();
            lcd_1.setCursor(0, 0);
            lcd_1.print("RETIRE BEBIDA");
            delay(3000);
            var = 1;
          }

          if (Yvalue > 1000) {
            if (opcion < 4) {
              opcion++;
              var = 4;

            } else {
              opcion = 4;
            }
            
          } else if (Yvalue < 300) {
            if (opcion > 0) {
              opcion--;
              var = 4;

            } else {
              opcion = 0;
            }

          } else if (opcion == 0) {
            var = 4;
          }
        }
        break;
      case 4:
        {
          wdt_reset();
          lcd_1.clear();
          lcd_1.print(productsMenu[opcion]);
          lcd_1.setCursor(0, 2);
          lcd_1.print(pricesMenu[opcion]);
          lcd_1.write(byte(0));
          delay(100);
          var = 3;
        }
        break;
    }

  } else {
    digitalWrite(PIN_LED1, HIGH);
    analogWrite(PIN_LED2, 255);

    switch (admin_var) {

      case 1:
        {
          wdt_reset();
          for (int i = 0; i < 4; i++) {
            lcd_1.clear();
            lcd_1.print(arrayAdminMenu[i]);
            delay(2000);
          }
          lcd_1.clear();
          adminOpcion = 0;
          admin_var = 3;
        }

        break;

      case 3:
        {
          wdt_reset();
          if (pulsado == true) {
            switch (adminOpcion) {

              case 0:
                {
                  lcd_1.clear();	
                  lcd_1.print("Temp: " + String(tempC) + " ");
                  lcd_1.write(byte(1));
                  lcd_1.print("C");
                  lcd_1.setCursor(0, 2);
                  lcd_1.print("Hum: " + String(hum) + " %");
                  if (Xvalue > 1000) {
                    pulsado = false;
                    admin_var = 4;
                  }
                }

                break;

              case 1:
                {
                  lcd_1.clear();
                  lcd_1.print("Distancia: " + String(distance) + " cm");
                  if (Xvalue > 1000) {
              	    pulsado = false;
                    admin_var = 4;
                  }
                }

                break;

              case 2:
                {
                  init_time = millis() / 1000;
                  lcd_1.clear();
                  lcd_1.print("Counter: ");
                  lcd_1.print(init_time);
                  lcd_1.print(" seg");
                  if (Xvalue > 1000) {
                    pulsado = false;
                    admin_var = 4;
                  }
                }

                break;

              case 3:
                {
                  if (!updatingPrice) {
                    if (Yvalue > 1000) {
                      if (currentProductIndex < 5){
                        currentProductIndex ++;
                      } else {
                        currentProductIndex = 5;
                      }
                      delay(100);
                    } else if (Yvalue < 300) {
                      if (currentProductIndex > 0){
                        currentProductIndex --;
                      } else {
                        currentProductIndex = 0;
                      }
                      delay(100);
                    }

                    firstPrice = pricesMenu[currentProductIndex];

                    if (digitalRead(pinJoyButton) == LOW) {
                      updatingPrice = true;
                    }

		                // Return to administration menu
                    if (Xvalue > 1000) {
                      pulsado = false;
                      admin_var = 4;
                    }

                  } else {
                    // Price modification
                    if (Yvalue > 1000) {
                      pricesMenu[currentProductIndex] += 0.05;
                      delay(100);
                    } else if (Yvalue < 300) {
                      pricesMenu[currentProductIndex] -= 0.05;
                      if (pricesMenu[currentProductIndex] < 0) {
                        pricesMenu[currentProductIndex] = 0;
                      }
                      delay(100);
                    }

                    if (digitalRead(pinJoyButton) == LOW) {
                      updatingPrice = false;
                    }

                    // Cancel modification
                    if (Xvalue < 300) {
                      pricesMenu[currentProductIndex] = firstPrice;
                      updatingPrice = false;
                    }
		              }

                  lcd_1.clear();
                  lcd_1.setCursor(0, 0);
                  lcd_1.print(productsMenu[currentProductIndex]);
                  lcd_1.setCursor(0, 1);
                  lcd_1.print("Precio: ");
                  lcd_1.print(pricesMenu[currentProductIndex], 2);
                  lcd_1.write(byte(0));
                }  
		 
		            break;

	          }
		      }

          if (pulsado == false) {
            if (Yvalue > 1000) {
              adminOpcion++;
              admin_var = 4;
              if (adminOpcion > 4) {
                adminOpcion = 3;
              }

            } else if (Yvalue < 300) {
              adminOpcion--;
              admin_var = 4;
              if (adminOpcion < 0) {
                adminOpcion = 0;
              }
            }

            if (digitalRead(pinJoyButton) == LOW) {
              pulsado = true;
            }
          }
        }
        break;

      case 4:
        {
          wdt_reset();
          lcd_1.clear();
          lcd_1.print(arrayAdminMenu[adminOpcion]);
          delay(100);
          admin_var = 3;
        }
        break;
    }
  }
}
