/*
 * ATmega328P Arduino vs Bare-Metal Experiment
 *
 * Arduino implementation
 *
 * MCU:     ATmega328P
 * Clock:   16 MHz
 * Board:   Arduino UNO
 * UART:    9600 baud, 8-N-1
 *
 * Application:
 *   - LED toggles every 1 second
 *   - Button press increments event counter
 *   - Counter transmitted over UART
 *   - Button input uses internal pull-up
 *   - Software debounce
 */

const uint8_t LED_PIN = 13;
const uint8_t BUTTON_PIN = 2;

const unsigned long LED_INTERVAL = 1000;
const unsigned long DEBOUNCE_TIME = 50;

unsigned long previousMillis = 0;
unsigned long lastButtonChange = 0;

bool ledState = false;
bool lastButtonState = HIGH;
bool buttonState = HIGH;

uint32_t counter = 0;

void setup()
{
    pinMode(LED_PIN, OUTPUT);
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    digitalWrite(LED_PIN, LOW);

    Serial.begin(9600);

    Serial.println(F("ATmega328P Arduino implementation"));
    Serial.println(F("Experiment started"));
}

void loop()
{
    unsigned long currentMillis = millis();

    /*
     * 1-second task
     */
    if (currentMillis - previousMillis >= LED_INTERVAL)
    {
        previousMillis = currentMillis;

        ledState = !ledState;
        digitalWrite(LED_PIN, ledState);

        counter++;

        Serial.print(F("Counter: "));
        Serial.println(counter);
    }

    /*
     * Button handling
     *
     * Button is active LOW because INPUT_PULLUP
     * is being used.
     */
    bool reading = digitalRead(BUTTON_PIN);

    if (reading != lastButtonState)
    {
        lastButtonChange = currentMillis;
    }

    if ((currentMillis - lastButtonChange) >= DEBOUNCE_TIME)
    {
        if (reading != buttonState)
        {
            buttonState = reading;

            if (buttonState == LOW)
            {
                Serial.println(F("Button pressed"));
            }
        }
    }

    lastButtonState = reading;
}